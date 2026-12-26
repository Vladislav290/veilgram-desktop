/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#include "fa/veil/veil_crypt.h"

#include "api/api_common.h"
#include "apiwrap.h"
#include "base/unixtime.h"
#include "core/application.h"
#include "data/data_channel.h"
#include "data/data_chat.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "data/data_user.h"
#include "fa_lang_auto.h"
#include "history/history.h"
#include "history/history_item.h"
#include "history/history_item_components.h"
#include "history/view/history_view_element.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "storage/storage_account.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/fields/input_field.h"
#include "ui/widgets/labels.h"
#include "window/window_controller.h"
#include "window/window_session_controller.h"
#include "styles/style_boxes.h"
#include "styles/style_layers.h"
#include "styles/style_widgets.h"

#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>

extern "C" {
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/rand.h>
#include <openssl/sha.h>
} // extern "C"

namespace Veil::Crypt {
namespace {

constexpr auto kPref = "veil-encrypted-chats";
constexpr auto kPrefix = "\xF0\x9F\x94\x90veil1:"; // U+1F510.
constexpr auto kKeySize = 32;
constexpr auto kSaltSize = 16;
constexpr auto kNonceSize = 12;
constexpr auto kTagSize = 16;

// 4096 characters of a message hold 3 KB, the rest is for the envelope.
constexpr auto kPartLimit = 2800;
constexpr auto kPhraseMin = 8;

struct Chat {
	QByteArray key;
	TimeId since = 0;
};
using Chats = base::flat_map<PeerId, Chat>;

base::flat_map<not_null<Main::Session*>, Chats> Loaded;
bool SendingSealed = false;

[[nodiscard]] Chats &ChatsFor(not_null<Main::Session*> session) {
	const auto i = Loaded.find(session);
	if (i != end(Loaded)) {
		return i->second;
	}
	session->lifetime().add([=] { Loaded.remove(session); });

	auto chats = Chats();
	const auto saved = QJsonDocument::fromJson(
		session->local().readPref<QByteArray>(kPref)).object();
	for (auto j = saved.constBegin(); j != saved.constEnd(); ++j) {
		const auto fields = j.value().toObject();
		const auto key = QByteArray::fromBase64(
			fields.value(u"key"_q).toString().toLatin1());
		const auto id = PeerId(PeerIdHelper(BareId(j.key().toULongLong())));
		if (key.size() == kKeySize && id) {
			chats.emplace(id, Chat{
				.key = key,
				.since = TimeId(fields.value(u"since"_q).toInt()),
			});
		}
	}
	return Loaded.emplace(session, std::move(chats)).first->second;
}

void Save(not_null<Main::Session*> session) {
	auto saved = QJsonObject();
	for (const auto &[id, chat] : ChatsFor(session)) {
		saved.insert(QString::number(id.value), QJsonObject{
			{ u"key"_q, QString::fromLatin1(chat.key.toBase64()) },
			{ u"since"_q, int(chat.since) },
		});
	}
	session->local().writePref<QByteArray>(
		kPref,
		QJsonDocument(saved).toJson(QJsonDocument::Compact));
}

[[nodiscard]] const Chat *Find(not_null<PeerData*> peer) {
	const auto &chats = ChatsFor(&peer->session());
	const auto i = chats.find(peer->id);
	return (i != end(chats)) ? &i->second : nullptr;
}

// Both sides have to come to the same bytes.
[[nodiscard]] QByteArray ChatSalt(not_null<PeerData*> peer) {
	auto ids = QStringList();
	if (const auto user = peer->asUser()) {
		auto first = peerToUser(user->id).bare;
		auto second = peer->session().userId().bare;
		if (first > second) {
			std::swap(first, second);
		}
		ids = { u"u"_q, QString::number(first), QString::number(second) };
	} else if (const auto channel = peer->asChannel()) {
		ids = { u"c"_q, QString::number(peerToChannel(channel->id).bare) };
	} else {
		ids = { u"g"_q, QString::number(peerToChat(peer->id).bare) };
	}
	return "veilgram-chat-v1:" + ids.join(':').toLatin1();
}

[[nodiscard]] QByteArray Pack(
		not_null<Main::Session*> session,
		const TextWithTags &text) {
	auto tags = QJsonArray();
	for (const auto &tag : text.tags) {
		tags.push_back(QJsonArray{ tag.offset, tag.length, tag.id });
	}
	return QJsonDocument(QJsonObject{
		{ u"s"_q, QString::number(session->userId().bare) },
		{ u"t"_q, text.text },
		{ u"g"_q, tags },
	}).toJson(QJsonDocument::Compact);
}

[[nodiscard]] std::vector<TextWithTags> Split(const TextWithTags &text) {
	auto result = std::vector<TextWithTags>();
	auto from = 0;
	const auto size = int(text.text.size());
	while (from < size) {
		auto till = from;
		auto bytes = 0;
		auto space = 0;
		while (till < size) {
			const auto pair = text.text[till].isHighSurrogate()
				&& (till + 1 < size);
			const auto step = pair ? 2 : 1;
			// Escaping in JSON can double some of the characters.
			const auto code = text.text[till].unicode();
			bytes += pair ? 4 : (code < 0x20) ? 6 : (code < 0x80)
				? ((code == '"' || code == '\\') ? 2 : 1)
				: (code < 0x800) ? 2 : 3;
			if (bytes > kPartLimit) {
				break;
			}
			till += step;
			if (text.text[till - 1].isSpace()) {
				space = till;
			}
		}
		if (till < size && space > from) {
			till = space;
		}
		auto part = TextWithTags{ text.text.mid(from, till - from) };
		for (const auto &tag : text.tags) {
			const auto left = std::max(tag.offset, from);
			const auto right = std::min(tag.offset + tag.length, till);
			if (left < right) {
				part.tags.push_back({ left - from, right - left, tag.id });
			}
		}
		if (!part.text.trimmed().isEmpty()) {
			result.push_back(std::move(part));
		}
		from = till;
	}
	return result;
}

// Messages which are already loaded were shown with the old key.
void RefreshLoaded(not_null<PeerData*> peer) {
	const auto history = peer->owner().historyLoaded(peer);
	if (!history) {
		return;
	}
	auto items = std::vector<not_null<HistoryItem*>>();
	for (const auto &block : history->blocks) {
		for (const auto &view : block->messages) {
			items.push_back(view->data());
		}
	}
	for (const auto &item : items) {
		item->veilRefreshText();
	}
}

void Toast(const QString &text) {
	if (const auto window = ::Core::App().activeWindow()) {
		window->showToast(text);
	}
}

} // namespace

namespace Core {
namespace {

struct CipherDeleter {
	void operator()(EVP_CIPHER_CTX *context) const {
		EVP_CIPHER_CTX_free(context);
	}
};
using Cipher = std::unique_ptr<EVP_CIPHER_CTX, CipherDeleter>;

[[nodiscard]] uchar *Bytes(QByteArray &data) {
	return reinterpret_cast<uchar*>(data.data());
}

[[nodiscard]] const uchar *Bytes(const QByteArray &data) {
	return reinterpret_cast<const uchar*>(data.constData());
}

[[nodiscard]] QByteArray Hmac(const QByteArray &key, const QByteArray &data) {
	auto result = QByteArray(SHA256_DIGEST_LENGTH, 0);
	auto size = 0U;
	return HMAC(
		EVP_sha256(),
		key.constData(),
		int(key.size()),
		Bytes(data),
		std::size_t(data.size()),
		Bytes(result),
		&size) ? result : QByteArray();
}

} // namespace

QByteArray DeriveKey(const QString &phrase, const QByteArray &salt) {
	// The same phrase can be typed in different Unicode forms.
	auto text = phrase.simplified().normalized(
		QString::NormalizationForm_KC).toUtf8();
	auto result = QByteArray(kKeySize, 0);
	const auto good = EVP_PBE_scrypt(
		text.constData(),
		std::size_t(text.size()),
		Bytes(salt),
		std::size_t(salt.size()),
		1 << 16, // N
		8, // r
		1, // p
		std::size_t(128) * 1024 * 1024,
		Bytes(result),
		std::size_t(result.size()));
	OPENSSL_cleanse(text.data(), std::size_t(text.size()));
	return good ? result : QByteArray();
}

QString Seal(const QByteArray &key, const QByteArray &data) {
	auto salt = QByteArray(kSaltSize, 0);
	if (key.size() != kKeySize || RAND_bytes(Bytes(salt), kSaltSize) != 1) {
		return QString();
	}
	const auto messageKey = Hmac(key, "key" + salt);
	const auto nonce = Hmac(key, "nonce" + salt).left(kNonceSize);
	auto sealed = QByteArray(data.size(), 0);
	auto tag = QByteArray(kTagSize, 0);
	auto size = 0;
	auto tail = 0;
	const auto context = Cipher(EVP_CIPHER_CTX_new());
	const auto raw = context.get();
	if (!raw
		|| messageKey.isEmpty()
		|| nonce.size() != kNonceSize
		|| EVP_EncryptInit_ex(
			raw,
			EVP_aes_256_gcm(),
			nullptr,
			Bytes(messageKey),
			Bytes(nonce)) != 1
		|| EVP_EncryptUpdate(
			raw,
			nullptr,
			&size,
			Bytes(salt),
			kSaltSize) != 1
		|| EVP_EncryptUpdate(
			raw,
			Bytes(sealed),
			&size,
			Bytes(data),
			int(data.size())) != 1
		|| EVP_EncryptFinal_ex(raw, Bytes(sealed) + size, &tail) != 1
		|| EVP_CIPHER_CTX_ctrl(
			raw,
			EVP_CTRL_GCM_GET_TAG,
			kTagSize,
			tag.data()) != 1) {
		return QString();
	}
	return QString::fromUtf8(kPrefix) + QString::fromLatin1(
		(salt + sealed + tag).toBase64(QByteArray::OmitTrailingEquals));
}

std::optional<QByteArray> Unseal(const QByteArray &key, const QString &text) {
	if (!IsSealed(text) || key.size() != kKeySize) {
		return std::nullopt;
	}
	const auto prefix = QString::fromUtf8(kPrefix);
	const auto decoded = QByteArray::fromBase64Encoding(
		text.mid(prefix.size()).trimmed().toLatin1(),
		QByteArray::Base64Encoding
			| QByteArray::OmitTrailingEquals
			| QByteArray::AbortOnBase64DecodingErrors);
	if (!decoded || (*decoded).size() < kSaltSize + kTagSize) {
		return std::nullopt;
	}
	const auto &all = *decoded;
	const auto salt = all.left(kSaltSize);
	const auto sealed = all.mid(
		kSaltSize,
		all.size() - kSaltSize - kTagSize);
	auto tag = all.right(kTagSize);
	const auto messageKey = Hmac(key, "key" + salt);
	const auto nonce = Hmac(key, "nonce" + salt).left(kNonceSize);
	auto result = QByteArray(sealed.size(), 0);
	auto size = 0;
	auto tail = 0;
	const auto context = Cipher(EVP_CIPHER_CTX_new());
	const auto raw = context.get();
	if (!raw
		|| messageKey.isEmpty()
		|| nonce.size() != kNonceSize
		|| EVP_DecryptInit_ex(
			raw,
			EVP_aes_256_gcm(),
			nullptr,
			Bytes(messageKey),
			Bytes(nonce)) != 1
		|| EVP_DecryptUpdate(
			raw,
			nullptr,
			&size,
			Bytes(salt),
			kSaltSize) != 1
		|| EVP_DecryptUpdate(
			raw,
			Bytes(result),
			&size,
			Bytes(sealed),
			int(sealed.size())) != 1
		|| EVP_CIPHER_CTX_ctrl(
			raw,
			EVP_CTRL_GCM_SET_TAG,
			kTagSize,
			tag.data()) != 1
		|| EVP_DecryptFinal_ex(raw, Bytes(result) + size, &tail) != 1) {
		return std::nullopt;
	}
	return result;
}

bool SelfTest() {
	const auto key = DeriveKey(u"  correct   horse "_q, "veilgram-chat-v1:u:1:2");
	const auto same = DeriveKey(u"correct horse"_q, "veilgram-chat-v1:u:1:2");
	const auto other = DeriveKey(u"correct horse"_q, "veilgram-chat-v1:u:1:3");
	const auto data = QByteArray("{\"t\":\"\xD0\xBF\xD1\x80\"}");
	const auto sealed = Seal(key, data);
	auto broken = sealed;
	broken[broken.size() - 5] = (broken[broken.size() - 5] == 'A') ? 'B' : 'A';
	return (key.size() == kKeySize)
		&& (key == same)
		&& (key != other)
		&& (sealed != Seal(key, data))
		&& (Unseal(key, sealed) == data)
		&& !Unseal(other, sealed)
		&& !Unseal(key, broken)
		&& !Unseal(key, u"hello"_q);
}

} // namespace Core

bool Enabled(not_null<PeerData*> peer) {
	return Find(peer) != nullptr;
}

bool HasAny() {
	for (const auto &[session, chats] : Loaded) {
		if (!chats.empty()) {
			return true;
		}
	}
	return false;
}

void SetPhrase(not_null<PeerData*> peer, const QString &phrase) {
	auto &chats = ChatsFor(&peer->session());
	if (phrase.isEmpty()) {
		chats.remove(peer->id);
	} else {
		const auto key = Core::DeriveKey(phrase, ChatSalt(peer));
		if (key.isEmpty()) {
			Toast(fatr::veil_crypt_failed(fatr::now));
			return;
		}
		chats[peer->id] = Chat{ .key = key, .since = base::unixtime::now() };
	}
	Save(&peer->session());
	RefreshLoaded(peer);
}

QString Fingerprint(not_null<PeerData*> peer) {
	const auto chat = Find(peer);
	if (!chat) {
		return QString();
	}
	const auto hash = Core::Hmac(chat->key, "fingerprint").toHex().toUpper();
	auto parts = QStringList();
	for (auto i = 0; i != 4; ++i) {
		parts.push_back(QString::fromLatin1(hash.mid(i * 4, 4)));
	}
	return parts.join(' ');
}

QString RandomPhrase() {
	// 32 letters without the ones that are easy to mix up, 5 bits each.
	static constexpr auto kLetters = "abcdefghijkmnpqrstuvwxyz23456789";
	auto random = QByteArray(24, 0);
	if (RAND_bytes(reinterpret_cast<uchar*>(random.data()), 24) != 1) {
		return QString();
	}
	auto result = QString();
	for (auto i = 0; i != int(random.size()); ++i) {
		if (i && !(i % 4)) {
			result += '-';
		}
		result += QChar(kLetters[uchar(random[i]) & 31]);
	}
	return result;
}

bool IsSealed(const QString &text) {
	return text.startsWith(QString::fromUtf8(kPrefix));
}

bool SendSealed(Api::MessageToSend &message) {
	const auto peer = message.action.history->peer;
	const auto chat = Find(peer);
	if (!chat || SendingSealed || IsSealed(message.textWithTags.text)) {
		return false;
	}
	const auto session = &peer->session();
	auto sealed = std::vector<QString>();
	for (const auto &part : Split(message.textWithTags)) {
		sealed.push_back(Core::Seal(chat->key, Pack(session, part)));
		if (sealed.back().isEmpty()) {
			Toast(fatr::veil_crypt_failed(fatr::now));
			return true;
		}
	}
	SendingSealed = true;
	const auto guard = gsl::finally([] { SendingSealed = false; });
	for (const auto &text : sealed) {
		auto copy = Api::MessageToSend(message.action);
		// The quoted words would be sent as they are.
		copy.action.replyTo.quote = TextWithEntities();
		copy.action.replyTo.quoteOffset = 0;
		copy.action.replyTo.richQuote = nullptr;
		copy.textWithTags = TextWithTags{ text };
		copy.webPage.removed = true;
		session->api().sendMessage(std::move(copy));
		message.action.replyTo.messageId = FullMsgId();
	}
	return true;
}

TextWithEntities SealEdit(
		not_null<HistoryItem*> item,
		const TextWithEntities &text) {
	const auto peer = item->history()->peer;
	const auto chat = Find(peer);
	if (!chat || text.text.isEmpty() || IsSealed(text.text)) {
		return text;
	}
	// Too long a text is refused by the server, it is not cut or sent open.
	return { Core::Seal(chat->key, Pack(&peer->session(), {
		text.text,
		TextUtilities::ConvertEntitiesToTextTags(text.entities),
	})) };
}

TextWithEntities Open(not_null<HistoryItem*> item, TextWithEntities text) {
	const auto chat = text.text.isEmpty()
		? nullptr
		: Find(item->history()->peer);
	if (!chat) {
		return text;
	} else if (!IsSealed(text.text)) {
		// Somebody without the key, or Telegram itself, could write here.
		const auto mark = QString::fromUtf8("\xF0\x9F\x94\x93 "); // U+1F513.
		if (!item->out()
			&& item->date() >= chat->since
			&& !text.text.startsWith(mark)) {
			for (auto &entity : text.entities) {
				entity.shiftRight(int(mark.size()));
			}
			text.text = mark + text.text;
		}
		return text;
	}
	const auto data = Core::Unseal(chat->key, text.text);
	if (!data) {
		return text;
	}
	const auto fields = QJsonDocument::fromJson(*data).object();
	auto result = TextWithTags{ fields.value(u"t"_q).toString() };
	const auto size = int(result.text.size());
	for (const auto &entry : fields.value(u"g"_q).toArray()) {
		const auto tag = entry.toArray();
		const auto offset = tag.at(0).toInt();
		const auto length = tag.at(1).toInt();
		if (offset >= 0 && length > 0 && offset <= size - length) {
			result.tags.push_back({ offset, length, tag.at(2).toString() });
		}
	}
	auto opened = TextWithEntities{
		result.text,
		TextUtilities::ConvertTextTagsToEntities(result.tags),
	};
	TextUtilities::ParseEntities(
		opened,
		TextParseLinks | TextParseMentions | TextParseHashtags);

	// The same phrase in a group: one member could resend another's text.
	const auto author = fields.value(u"s"_q).toString();
	const auto from = item->from()->asUser();
	if (from
		&& !item->Has<HistoryMessageForwarded>()
		&& author != QString::number(peerToUser(from->id).bare)) {
		opened.append(u"\n\n"_q).append(
			fatr::veil_crypt_other_author(fatr::now));
	}
	return opened;
}

bool RefusesMedia(not_null<PeerData*> peer) {
	if (!Enabled(peer)) {
		return false;
	}
	Toast(fatr::veil_crypt_media(fatr::now));
	return true;
}

void ShowBox(
		not_null<Window::SessionController*> controller,
		not_null<PeerData*> peer) {
	controller->show(Box([=](not_null<Ui::GenericBox*> box) {
		const auto enabled = Enabled(peer);
		box->setTitle(fatr::veil_crypt());
		box->addRow(object_ptr<Ui::FlatLabel>(
			box,
			enabled
				? fatr::veil_crypt_on(fatr::now).arg(Fingerprint(peer))
				: fatr::veil_crypt_about(fatr::now),
			st::boxLabel));
		const auto field = box->addRow(object_ptr<Ui::InputField>(
			box,
			st::defaultInputField,
			enabled ? fatr::veil_crypt_new_phrase() : fatr::veil_crypt_phrase()));
		box->setFocusCallback([=] { field->setFocusFast(); });

		const auto save = [=] {
			const auto phrase = field->getLastText().simplified();
			if (phrase.size() < kPhraseMin) {
				field->showError();
				controller->showToast(fatr::veil_crypt_short(fatr::now));
				return;
			}
			SetPhrase(peer, phrase);
			if (Enabled(peer)) {
				controller->showToast(fatr::veil_crypt_done(fatr::now).arg(
					Fingerprint(peer)));
			}
			box->closeBox();
		};
		field->submits() | rpl::on_next(save, field->lifetime());
		box->addButton(tr::lng_box_ok(), save);
		box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
		if (enabled) {
			box->addLeftButton(fatr::veil_crypt_off(), [=] {
				SetPhrase(peer, QString());
				controller->showToast(fatr::veil_crypt_off_done(fatr::now));
				box->closeBox();
			}, st::attentionBoxButton);
		} else {
			box->addLeftButton(fatr::veil_crypt_random(), [=] {
				field->setText(RandomPhrase());
				field->selectAll();
			});
		}
	}));
}

} // namespace Veil::Crypt