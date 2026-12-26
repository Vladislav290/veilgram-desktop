/*
This file is part of Veilgram,
an unofficial fork of FAgram Desktop.

For license and copyright information please follow this link:
https://github.com/fagramdesktop/fadesktop/blob/dev/LEGAL
*/
#include "fa/veil/veil_shield.h"

#include "apiwrap.h"
#include "core/application.h"
#include "data/data_channel.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "data/data_types.h"
#include "data/data_user.h"
#include "fa/settings/fa_settings.h"
#include "fa_lang_auto.h"
#include "main/main_session.h"
#include "mtproto/sender.h"
#include "window/window_controller.h"

#include <QtCore/QFile>

#include <cstring>

namespace Veil::Shield {
namespace {

using Key = Api::UserPrivacy::Key;
using Option = Api::UserPrivacy::Option;
using Rule = Api::UserPrivacy::Rule;

constexpr auto kEraseBatch = 100;
constexpr auto kImageLimit = qint64(64 * 1024 * 1024);

[[nodiscard]] int Strictness(Option option) {
	switch (option) {
	case Option::Everyone: return 0;
	case Option::Contacts: return 1;
	case Option::CloseFriends: return 2;
	case Option::Nobody: return 3;
	}
	return 0;
}

[[nodiscard]] bool IsOpen(const Rule &rule, Target target) {
	return (Strictness(rule.option) < Strictness(target.option))
		|| rule.always.premiums
		|| rule.always.miniapps;
}

// Deletes the messages of the user in one group, from new to old.
class Eraser final {
public:
	Eraser(not_null<ChannelData*> group, Fn<void(int)> done)
	: _group(group)
	, _api(&group->session().mtp())
	, _done(std::move(done)) {
		request();
	}

private:
	void request() {
		using Flag = MTPmessages_Search::Flag;
		_api.request(MTPmessages_Search(
			MTP_flags(Flag::f_from_id),
			_group->input(),
			MTP_string(),
			_group->session().user()->input(),
			MTP_inputPeerEmpty(),
			MTPVector<MTPReaction>(),
			MTPint(), // top_msg_id
			MTP_inputMessagesFilterEmpty(),
			MTP_int(0), // min_date
			MTP_int(0), // max_date
			MTP_int(_offsetId),
			MTP_int(0), // add_offset
			MTP_int(kEraseBatch),
			MTP_int(0), // max_id
			MTP_int(0), // min_id
			MTP_long(0) // hash
		)).done([=](const MTPmessages_Messages &result) {
			erase(result);
		}).fail([=] {
			finish();
		}).send();
	}

	void erase(const MTPmessages_Messages &result) {
		auto ids = QVector<MTPint>();
		result.match([](const MTPDmessages_messagesNotModified &) {
		}, [&](const auto &data) {
			for (const auto &message : data.vmessages().v) {
				if (const auto id = IdFromMessage(message)) {
					ids.push_back(MTP_int(id));
					// Service messages may stay, so the next page is older.
					if (!_offsetId || id < _offsetId) {
						_offsetId = id;
					}
				}
			}
		});
		if (ids.isEmpty()) {
			finish();
			return;
		}
		_api.request(MTPchannels_DeleteMessages(
			_group->inputChannel(),
			MTP_vector<MTPint>(ids)
		)).done([=](const MTPmessages_AffectedMessages &result) {
			_group->session().api().applyAffectedMessages(_group, result);
			_group->owner().processMessagesDeleted(_group->id, ids);
			_count += int(ids.size());
			request();
		}).fail([=] {
			finish();
		}).send();
	}

	void finish() {
		if (const auto done = base::take(_done)) {
			done(_count);
		}
	}

	const not_null<ChannelData*> _group;
	MTP::Sender _api;
	Fn<void(int)> _done;
	MsgId _offsetId = 0;
	int _count = 0;

};

// Pictures.

[[nodiscard]] bool StartsWith(
		const uchar *data,
		qint64 size,
		const char *prefix,
		qint64 length) {
	return (size >= length)
		&& !std::memcmp(data, prefix, std::size_t(length));
}

// Without this tag photos from a phone would be shown lying on their side.
[[nodiscard]] int ReadOrientation(const uchar *data, qint64 size) {
	const auto little = StartsWith(data, size, "II", 2);
	if (size < 14 || (!little && !StartsWith(data, size, "MM", 2))) {
		return 1;
	}
	const auto read16 = [&](qint64 at) {
		return little
			? (int(data[at]) | (int(data[at + 1]) << 8))
			: ((int(data[at]) << 8) | int(data[at + 1]));
	};
	const auto read32 = [&](qint64 at) {
		return little
			? (qint64(read16(at)) | (qint64(read16(at + 2)) << 16))
			: ((qint64(read16(at)) << 16) | qint64(read16(at + 2)));
	};
	const auto directory = read32(4);
	if (directory < 8 || directory + 2 > size) {
		return 1;
	}
	const auto count = read16(directory);
	for (auto i = 0; i != count; ++i) {
		const auto at = directory + 2 + i * 12;
		if (at + 12 > size) {
			break;
		} else if (read16(at) == 0x0112) {
			const auto value = read16(at + 8);
			return (value >= 1 && value <= 8) ? value : 1;
		}
	}
	return 1;
}

[[nodiscard]] QByteArray OrientationSegment(int orientation) {
	static constexpr uchar kTemplate[] = {
		0xFF, 0xE1, 0x00, 0x22,
		'E', 'x', 'i', 'f', 0, 0,
		'I', 'I', 0x2A, 0, 8, 0, 0, 0,
		1, 0,
		0x12, 0x01, 3, 0, 1, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0,
	};
	constexpr auto kValueOffset = 28;
	auto result = QByteArray(
		reinterpret_cast<const char*>(kTemplate),
		sizeof(kTemplate));
	result[kValueOffset] = char(orientation);
	return result;
}

[[nodiscard]] bool KeepJpegSegment(
		int marker,
		const uchar *data,
		qint64 size) {
	if (marker == 0xE0) {
		return StartsWith(data, size, "JFIF\0", 5);
	} else if (marker == 0xE2) {
		return StartsWith(data, size, "ICC_PROFILE\0", 12);
	} else if (marker == 0xEE) {
		return StartsWith(data, size, "Adobe", 5);
	}
	return (marker < 0xE0 || marker > 0xEF) && (marker != 0xFE);
}

[[nodiscard]] QByteArray CleanJpeg(const QByteArray &image) {
	const auto data = reinterpret_cast<const uchar*>(image.constData());
	const auto size = qint64(image.size());
	const auto part = [&](qint64 from, qint64 till) {
		return image.mid(from, till - from);
	};
	auto orientation = 1;
	auto body = QByteArray();
	body.reserve(image.size());
	auto at = qint64(2);
	while (true) {
		if (at + 2 > size || data[at] != 0xFF) {
			return QByteArray();
		}
		const auto marker = int(data[at + 1]);
		if (marker == 0xFF) {
			++at;
			continue;
		} else if (marker == 0xD9) {
			// Phones put more pictures and data after the end of the image.
			body.append("\xFF\xD9", 2);
			break;
		} else if (marker == 0x01 || (marker >= 0xD0 && marker <= 0xD7)) {
			at += 2;
			continue;
		} else if (at + 4 > size) {
			return QByteArray();
		}
		const auto length = (qint64(data[at + 2]) << 8) | data[at + 3];
		const auto till = at + 2 + length;
		if (length < 2 || till > size) {
			return QByteArray();
		}
		const auto inner = data + at + 4;
		const auto innerSize = length - 2;
		if (marker == 0xE1 && StartsWith(inner, innerSize, "Exif\0\0", 6)) {
			orientation = ReadOrientation(inner + 6, innerSize - 6);
		} else if (KeepJpegSegment(marker, inner, innerSize)) {
			body.append(part(at, till));
		}
		at = till;
		if (marker != 0xDA) {
			continue;
		}
		const auto from = at;
		while (at + 1 < size) {
			const auto next = data[at + 1];
			if (data[at] == 0xFF
				&& next != 0
				&& (next < 0xD0 || next > 0xD7)) {
				break;
			}
			++at;
		}
		if (at + 1 >= size) {
			body.append(part(from, size));
			break;
		}
		body.append(part(from, at));
	}
	return QByteArray("\xFF\xD8", 2)
		+ (orientation != 1 ? OrientationSegment(orientation) : QByteArray())
		+ body;
}

[[nodiscard]] QByteArray CleanPng(const QByteArray &image) {
	const auto data = reinterpret_cast<const uchar*>(image.constData());
	const auto size = qint64(image.size());
	auto result = image.left(8);
	result.reserve(image.size());
	auto at = qint64(8);
	while (at + 12 <= size) {
		const auto length = (qint64(data[at]) << 24)
			| (qint64(data[at + 1]) << 16)
			| (qint64(data[at + 2]) << 8)
			| qint64(data[at + 3]);
		const auto till = at + 12 + length;
		if (till > size) {
			return QByteArray();
		}
		const auto type = image.mid(at + 4, 4);
		if (type != "eXIf"
			&& type != "tEXt"
			&& type != "zTXt"
			&& type != "iTXt"
			&& type != "tIME") {
			result.append(image.mid(at, till - at));
		}
		at = till;
		if (type == "IEND") {
			return result;
		}
	}
	return QByteArray();
}

} // namespace

const std::vector<Target> &Targets() {
	static const auto result = std::vector<Target>{
		{ Key::PhoneNumber, Option::Nobody },
		{ Key::AddedByPhone, Option::Contacts },
		{ Key::Forwards, Option::Nobody },
		{ Key::ProfilePhoto, Option::Contacts },
		{ Key::About, Option::Contacts },
		{ Key::Birthday, Option::Contacts },
		{ Key::LastSeen, Option::Contacts },
		{ Key::Invites, Option::Contacts },
		{ Key::Calls, Option::Contacts },
		{ Key::CallsPeer2Peer, Option::Nobody },
		{ Key::SavedMusic, Option::Contacts },
	};
	return result;
}

rpl::producer<bool> OpenValue(
		not_null<Main::Session*> session,
		Target target) {
	auto &privacy = session->api().userPrivacy();
	privacy.reload(target.key);
	return privacy.value(target.key) | rpl::map([=](const Rule &rule) {
		return IsOpen(rule, target);
	});
}

void Close(not_null<Main::Session*> session, Target target) {
	auto &privacy = session->api().userPrivacy();
	privacy.reload(target.key);
	privacy.value(
		target.key
	) | rpl::take(1) | rpl::on_next([=](Rule rule) {
		if (!IsOpen(rule, target)) {
			return;
		}
		if (Strictness(rule.option) < Strictness(target.option)) {
			rule.option = target.option;
		}
		rule.always.premiums = false;
		rule.always.miniapps = false;
		session->api().userPrivacy().save(target.key, rule);
	}, session->lifetime());
}

std::vector<not_null<ChannelData*>> PublicGroups(
		not_null<Main::Session*> session) {
	auto result = std::vector<not_null<ChannelData*>>();
	session->data().enumerateGroups([&](not_null<PeerData*> peer) {
		const auto channel = peer->asChannel();
		if (channel && channel->amIn() && channel->hasUsername()) {
			result.push_back(channel);
		}
	});
	ranges::sort(result, [](
			not_null<ChannelData*> a,
			not_null<ChannelData*> b) {
		return a->name().compare(b->name(), Qt::CaseInsensitive) < 0;
	});
	return result;
}

void EraseOwnMessages(not_null<ChannelData*> group, Fn<void(int)> done) {
	group->session().lifetime().make_state<Eraser>(group, std::move(done));
}

bool RefusesPhone() {
	if (!FASettings::FASettings::getInstance().blockPhoneSharing()) {
		return false;
	}
	if (const auto window = Core::App().activeWindow()) {
		window->showToast(fatr::veil_phone_refused(fatr::now));
	}
	return true;
}

QByteArray WithoutMetadata(const QByteArray &image) {
	const auto result = image.startsWith("\xFF\xD8\xFF")
		? CleanJpeg(image)
		: image.startsWith("\x89PNG\r\n\x1A\n")
		? CleanPng(image)
		: QByteArray();
	return (result == image) ? QByteArray() : result;
}

QByteArray WithoutMetadata(const QString &path, const QByteArray &content) {
	if (!content.isEmpty() || path.isEmpty()) {
		return WithoutMetadata(content);
	}
	auto file = QFile(path);
	return (file.size() <= kImageLimit && file.open(QIODevice::ReadOnly))
		? WithoutMetadata(file.readAll())
		: QByteArray();
}

} // namespace Veil::Shield
