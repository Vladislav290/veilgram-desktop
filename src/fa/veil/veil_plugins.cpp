/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#include "fa/veil/veil_plugins.h"

#include "api/api_common.h"
#include "api/api_editing.h"
#include "apiwrap.h"
#include "base/call_delayed.h"
#include "base/unixtime.h"
#include "base/weak_ptr.h"
#include "core/application.h"
#include "data/data_channel.h"
#include "data/data_chat.h"
#include "data/data_histories.h"
#include "data/data_msg_id.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "data/data_user.h"
#include "dialogs/dialogs_key.h"
#include "fa/settings/fa_settings.h"
#include "fa/ui/md3/fa_cards.h"
#include "fa/veil/veil_bundled.h"
#include "fa/veil/veil_tor.h"
#include "fa_lang_auto.h"
#include "history/history.h"
#include "history/history_item.h"
#include "lang/lang_instance.h"
#include "lang/lang_keys.h"
#include "main/main_account.h"
#include "main/main_domain.h"
#include "main/main_session.h"
#include "settings.h"
#include "storage/localimageloader.h"
#include "storage/storage_media_prepare.h"
#include "ui/boxes/confirm_box.h"
#include "ui/boxes/single_choice_box.h"
#include "ui/chat/attach/attach_prepare.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/fields/input_field.h"
#include "ui/widgets/labels.h"
#include "ui/widgets/menu/menu_add_action_callback.h"
#include "ui/widgets/popup_menu.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_controller.h"
#include "window/window_session_controller.h"
#include "styles/style_boxes.h"
#include "styles/style_chat.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"
#include "styles/style_widgets.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QProcess>
#include <QtCore/QProcessEnvironment>
#include <QtCore/QRegularExpression>
#include <QtCore/QSaveFile>
#include <QtGui/QClipboard>
#include <QtGui/QGuiApplication>

#include <deque>

namespace Veil::Plugins {
namespace {

constexpr auto kFileLimit = 4 * 1024 * 1024;
constexpr auto kCallTimeLimit = crl::time(1500);
constexpr auto kFirstCallTimeLimit = crl::time(8000);
constexpr auto kSendsLimit = 20;
constexpr auto kSendsPeriod = crl::time(60 * 1000);
constexpr auto kRestartsLimit = 5;
constexpr auto kStopTimeout = 1000;

bool SendingFromPlugin = false;

[[nodiscard]] Main::Session *CurrentSession() {
	auto &domain = Core::App().domain();
	return domain.started() ? domain.active().maybeSession() : nullptr;
}

[[nodiscard]] Window::SessionController *CurrentController() {
	const auto window = Core::App().activeWindow();
	return window ? window->sessionController() : nullptr;
}

void ShowText(const QString &text) {
	if (const auto window = Core::App().activeWindow()) {
		window->showToast(text);
	}
}

[[nodiscard]] QByteArray ReadFile(const QString &path) {
	auto file = QFile(path);
	return (file.size() <= kFileLimit && file.open(QIODevice::ReadOnly))
		? file.readAll()
		: QByteArray();
}

// Only constants: nothing is executed before the user turns a plugin on.
[[nodiscard]] Info ParseHeader(const QString &id, const QByteArray &code) {
	static const auto field = QRegularExpression(
		u"^__(\\w+)__\\s*=\\s*(.+)$"_q,
		QRegularExpression::MultilineOption);
	static const auto string = QRegularExpression(
		u"(?:\"((?:[^\"\\\\\\n]|\\\\.)*)\"|'((?:[^'\\\\\\n]|\\\\.)*)')"_q);
	static const auto android = QRegularExpression(
		u"^(?:from|import)\\s+((?:com|android|androidx|dalvik|de|elyx)\\.[\\w.]+"
		"|org\\.telegram\\.(?!messenger\\b|tgnet\\b)[\\w.]+"
		"|java\\.(?!util\\b)[\\w.]+|hook_utils|extera_utils\\S*)"_q,
		QRegularExpression::MultilineOption);

	const auto text = QString::fromUtf8(code).replace(u"\r\n"_q, u"\n"_q);
	auto result = Info{ .id = id, .name = id };
	for (const auto &match : field.globalMatch(text)) {
		const auto key = match.captured(1);
		auto values = QStringList();
		for (const auto &value : string.globalMatch(match.captured(2))) {
			auto one = value.captured(1) + value.captured(2);
			values.push_back(one.replace(u"\\n"_q, u"\n"_q
				).replace(u"\\\""_q, u"\""_q
				).replace(u"\\'"_q, u"'"_q));
		}
		if (key == u"requirements"_q) {
			result.requirements = values;
			continue;
		} else if (values.isEmpty()) {
			continue;
		}
		const auto &value = values.front();
		if (key == u"id"_q) {
			result.id = value;
		} else if (key == u"name"_q) {
			result.name = value;
		} else if (key == u"version"_q) {
			result.version = value;
		} else if (key == u"author"_q) {
			result.author = value;
		} else if (key == u"description"_q) {
			result.about = values.join(QString());
		}
	}
	if (const auto match = android.match(text); match.hasMatch()) {
		result.androidOnly = match.captured(1);
	}
	return result;
}

[[nodiscard]] bool GoodId(const QString &id) {
	static const auto expression = QRegularExpression(
		u"^[A-Za-z][\\w-]{1,31}$"_q);
	return expression.match(id).hasMatch();
}

// Ids of chats are the ones from Android: negative for groups and channels.
[[nodiscard]] int64 DialogId(not_null<PeerData*> peer) {
	if (const auto user = peer->asUser()) {
		return int64(peerToUser(user->id).bare);
	} else if (const auto channel = peer->asChannel()) {
		return -int64(peerToChannel(channel->id).bare);
	}
	return -int64(peerToChat(peer->id).bare);
}

[[nodiscard]] PeerData *PeerFromDialogId(int64 id) {
	const auto session = CurrentSession();
	if (!session || !id) {
		return nullptr;
	} else if (id > 0) {
		return session->data().userLoaded(UserId(BareId(id)));
	} else if (const auto channel = session->data().channelLoaded(
			ChannelId(BareId(-id)))) {
		return channel;
	}
	return session->data().chatLoaded(ChatId(BareId(-id)));
}

[[nodiscard]] QString PeerKind(not_null<PeerData*> peer) {
	if (const auto user = peer->asUser()) {
		return user->isBot() ? u"bot"_q : u"user"_q;
	} else if (peer->isChat()) {
		return u"chat"_q;
	}
	return peer->isMegagroup() ? u"megagroup"_q : u"channel"_q;
}

[[nodiscard]] QJsonValue PeerToJson(PeerData *peer) {
	if (!peer) {
		return QJsonValue();
	}
	const auto user = peer->asUser();
	return QJsonObject{
		{ u"id"_q, qint64(DialogId(peer)) },
		{ u"kind"_q, PeerKind(peer) },
		{ u"title"_q, peer->name() },
		{ u"username"_q, peer->username() },
		{ u"first_name"_q, user ? user->firstName : QString() },
		{ u"last_name"_q, user ? user->lastName : QString() },
		{ u"bot"_q, user && user->isBot() },
		{ u"self"_q, peer->isSelf() },
		{ u"premium"_q, user && user->isPremium() },
	};
}

struct EntityName {
	const char *name = nullptr;
	EntityType type = EntityType::Invalid;
};
constexpr EntityName kEntityNames[] = {
	{ "bold", EntityType::Bold },
	{ "italic", EntityType::Italic },
	{ "underline", EntityType::Underline },
	{ "strike", EntityType::StrikeOut },
	{ "spoiler", EntityType::Spoiler },
	{ "code", EntityType::Code },
	{ "pre", EntityType::Pre },
	{ "blockquote", EntityType::Blockquote },
	{ "text_link", EntityType::CustomUrl },
	{ "custom_emoji", EntityType::CustomEmoji },
};

[[nodiscard]] QJsonArray EntitiesToJson(const EntitiesInText &entities) {
	auto result = QJsonArray();
	for (const auto &entity : entities) {
		for (const auto &[name, type] : kEntityNames) {
			if (type == entity.type()) {
				result.push_back(QJsonObject{
					{ u"type"_q, QString::fromLatin1(name) },
					{ u"offset"_q, entity.offset() },
					{ u"length"_q, entity.length() },
					{ u"url"_q, entity.data() },
				});
			}
		}
	}
	return result;
}

[[nodiscard]] TextWithEntities TextFromJson(const QJsonObject &data) {
	auto result = TextWithEntities{ data.value(u"text"_q).toString() };
	const auto size = int(result.text.size());
	for (const auto &value : data.value(u"entities"_q).toArray()) {
		const auto fields = value.toObject();
		const auto name = fields.value(u"type"_q).toString();
		for (const auto &[known, type] : kEntityNames) {
			if (name == QLatin1String(known)) {
				const auto entity = EntityInText(
					type,
					fields.value(u"offset"_q).toInt(),
					fields.value(u"length"_q).toInt(),
					fields.value(u"url"_q).toString());
				if (entity.validForText(size)) {
					result.entities.push_back(entity);
				}
			}
		}
	}
	return result;
}

[[nodiscard]] TextWithTags WithTags(const TextWithEntities &text) {
	return {
		text.text,
		TextUtilities::ConvertEntitiesToTextTags(text.entities),
	};
}

[[nodiscard]] QJsonObject ItemToJson(not_null<HistoryItem*> item) {
	const auto peer = item->history()->peer;
	const auto from = item->from();
	return {
		{ u"id"_q, qint64(item->id.bare) },
		{ u"dialog_id"_q, qint64(DialogId(peer)) },
		{ u"dialog_kind"_q, PeerKind(peer) },
		{ u"sender_id"_q, qint64(DialogId(from)) },
		{ u"sender_kind"_q, PeerKind(from) },
		{ u"text"_q, item->originalText().text },
		{ u"entities"_q, EntitiesToJson(item->originalText().entities) },
		{ u"date"_q, int(item->date()) },
		{ u"reply_to"_q, qint64(item->replyToId().bare) },
		{ u"out"_q, item->out() },
		{ u"media"_q, item->media() != nullptr },
	};
}

struct MenuItem {
	QString id;
	QString type;
	QString text;
};

struct Plugin {
	Info info;
	QString path;
	QJsonObject settings;
	bool send = false;
	std::vector<std::pair<QString, bool>> hooks;
	std::vector<MenuItem> menu;
	bool running = false;
};

struct Page {
	QString id;
	QJsonArray path;
	QJsonArray rows;
};

class Host final : public base::has_weak_ptr {
public:
	Host();
	~Host();

	void reload();
	void setEnabled(const QString &id, bool enabled);
	[[nodiscard]] std::vector<Info> list() const;
	[[nodiscard]] rpl::producer<> changes() const {
		return _changes.events();
	}
	[[nodiscard]] rpl::producer<Page> pages() const {
		return _pages.events();
	}

	[[nodiscard]] bool filterOutgoing(Api::MessageToSend &message);
	[[nodiscard]] bool cancels(const QString &request);
	void enumerateMenu(
		const QString &type,
		Fn<void(const QString &text, Fn<void(QJsonObject)> click)> callback);

	void post(const QJsonObject &message);

private:
	[[nodiscard]] Plugin *find(const QString &id);
	[[nodiscard]] bool listens(const QString &name) const;
	[[nodiscard]] QJsonObject call(const QString &kind, QJsonObject args);

	void ensureProcess();
	void stopProcess();
	void crashed();
	void load(Plugin &plugin);
	void readLines();
	void received(const QJsonObject &message);
	void requested(const QJsonObject &message);
	[[nodiscard]] QJsonValue answer(const QString &op, const QJsonObject &args);
	void run(const QString &op, const QJsonObject &args);
	void send(const QJsonObject &args);
	void sendFile(const QJsonObject &args);
	void edit(const QJsonObject &args);
	void remove(const QJsonObject &args);
	void showBox(const QJsonObject &args);
	void failed(const QString &id, const QString &error);
	void save(const Plugin &plugin) const;
	void watch(Main::Session *session);
	[[nodiscard]] bool tooManySends();

	std::vector<Plugin> _plugins;
	std::unique_ptr<QProcess> _process;
	QByteArray _buffer;
	base::flat_map<int, QJsonObject> _answers;
	base::flat_map<int, base::weak_qptr<Ui::GenericBox>> _boxes;
	std::deque<crl::time> _sends;
	QString _busy;
	int _calls = 0;
	int _restarts = 0;
	bool _ready = false;
	bool _reading = false;
	rpl::event_stream<> _changes;
	rpl::event_stream<Page> _pages;
	rpl::lifetime _sessionLifetime;
	rpl::lifetime _lifetime;

};

std::unique_ptr<Host> Instance;

[[nodiscard]] QString DataFolder() {
	return Folder() + u"data/"_q;
}

[[nodiscard]] QStringList EnabledIds() {
	return FASettings::FASettings::getInstance().enabledPlugins().split(
		',',
		Qt::SkipEmptyParts);
}

void SaveEnabled(const QString &id, bool enabled) {
	auto list = EnabledIds();
	list.removeAll(id);
	if (enabled) {
		list.push_back(id);
	}
	FASettings::FASettings::getInstance().setEnabledPlugins(list.join(','));
}

// Remembers which packages are already in the .libs folder.
[[nodiscard]] QString InstalledMark(const Info &info) {
	return Folder() + u".libs/"_q + info.id + u".installed"_q;
}

[[nodiscard]] bool NeedsPackages(const Info &info) {
	return !info.requirements.isEmpty()
		&& (ReadFile(InstalledMark(info)) != info.requirements.join(' ').toUtf8());
}

Host::Host() {
	if (!QDir(Folder()).exists() && QDir().mkpath(Folder())) {
		for (const auto &bundled : kBundled) {
			auto file = QFile(Folder() + QString::fromUtf8(bundled.name));
			if (file.open(QIODevice::WriteOnly)) {
				file.write(bundled.code);
			}
		}
	}
	reload();

	Core::App().domain().activeSessionValue(
	) | rpl::on_next([=](Main::Session *session) {
		watch(session);
	}, _lifetime);

	// The proxy of the plugins is set when their process starts.
	Tor::StatusValue(
	) | rpl::map([](const Tor::Status &) {
		return Tor::ProxyUrl();
	}) | rpl::distinct_until_changed(
	) | rpl::skip(1) | rpl::on_next([=] {
		if (_process) {
			reload();
		}
	}, _lifetime);
}

Host::~Host() {
	stopProcess();
}

void Host::reload() {
	stopProcess();
	_plugins.clear();
	_restarts = 0;
	const auto enabled = EnabledIds();
	const auto files = QDir(Folder()).entryInfoList(
		{ u"*.plugin"_q },
		QDir::Files,
		QDir::Name);
	for (const auto &file : files) {
		const auto path = file.absoluteFilePath();
		const auto code = ReadFile(path);
		auto info = ParseHeader(file.completeBaseName(), code);
		if (!GoodId(info.id) || code.isEmpty() || find(info.id)) {
			LOG(("Plugin Error: Skipping '%1'.").arg(file.fileName()));
			continue;
		}
		info.enabled = enabled.contains(info.id);
		const auto data = DataFolder() + info.id + u".json"_q;
		_plugins.push_back({
			.info = std::move(info),
			.path = path,
			.settings = QJsonDocument::fromJson(ReadFile(data)).object(),
		});
	}
	for (auto &plugin : _plugins) {
		if (plugin.info.enabled) {
			load(plugin);
		}
	}
	_changes.fire({});
}

Plugin *Host::find(const QString &id) {
	const auto i = ranges::find(
		_plugins,
		id,
		[](const Plugin &plugin) { return plugin.info.id; });
	return (i != end(_plugins)) ? &*i : nullptr;
}

std::vector<Info> Host::list() const {
	return _plugins | ranges::views::transform(
		&Plugin::info
	) | ranges::to_vector;
}

void Host::ensureProcess() {
	if (_process) {
		return;
	}
	const auto folder = cExeDir() + u"modules/python/"_q;
	const auto program = folder + u"python.exe"_q;
	if (!QFile::exists(program)) {
		return;
	}
	auto environment = QProcessEnvironment::systemEnvironment();
	if (const auto proxy = Tor::ProxyUrl(); !proxy.isEmpty()) {
		for (const auto &name : { u"HTTP_PROXY"_q, u"HTTPS_PROXY"_q, u"ALL_PROXY"_q }) {
			environment.insert(name, proxy);
		}
		environment.remove(u"NO_PROXY"_q);
	}
	const auto options = QJsonDocument(QJsonObject{
		{ u"folder"_q, QDir::toNativeSeparators(QDir(Folder()).absolutePath()) },
		{ u"language"_q, Lang::GetInstance().id().section('-', 0, 0) },
	}).toJson(QJsonDocument::Compact);

	_process = std::make_unique<QProcess>();
	_buffer.clear();
	_ready = false;
	const auto raw = _process.get();
	raw->setProcessEnvironment(environment);
	raw->setWorkingDirectory(folder);
	raw->setProcessChannelMode(QProcess::SeparateChannels);
	QObject::connect(raw, &QProcess::readyReadStandardOutput, raw, [=] {
		readLines();
	});
	QObject::connect(raw, &QProcess::readyReadStandardError, raw, [=] {
		LOG(("Plugins: %1").arg(
			QString::fromUtf8(raw->readAllStandardError()).trimmed()));
	});
	QObject::connect(raw, &QProcess::finished, raw, [=] {
		crl::on_main(this, [=] {
			if (_process.get() == raw) {
				crashed();
			}
		});
	});
	raw->start(program, {
		u"-X"_q,
		u"utf8"_q,
		QDir::toNativeSeparators(folder + u"host/main.py"_q),
		QString::fromUtf8(options),
	});
}

void Host::stopProcess() {
	for (auto &plugin : _plugins) {
		plugin.running = false;
		plugin.send = false;
		plugin.hooks.clear();
		plugin.menu.clear();
	}
	_answers.clear();
	const auto process = base::take(_process);
	if (!process) {
		return;
	}
	process->disconnect();
	if (process->state() == QProcess::Running) {
		process->write("{\"t\":\"quit\"}\n");
		process->closeWriteChannel();
		if (!process->waitForFinished(kStopTimeout)) {
			process->kill();
			process->waitForFinished(kStopTimeout);
		}
	} else {
		process->kill();
		process->waitForFinished(kStopTimeout);
	}
}

// The process has closed or a plugin did not answer in time.
void Host::crashed() {
	const auto guilty = base::take(_busy);
	if (const auto process = base::take(_process)) {
		process->disconnect();
		process->kill();
		process->waitForFinished(kStopTimeout);
	}
	stopProcess();
	if (const auto plugin = find(guilty)) {
		plugin->info.enabled = false;
		failed(guilty, fatr::veil_plugin_hung(fatr::now));
	}
	if (++_restarts <= kRestartsLimit) {
		for (auto &plugin : _plugins) {
			if (plugin.info.enabled) {
				load(plugin);
			}
		}
	}
	_changes.fire({});
}

void Host::load(Plugin &plugin) {
	ensureProcess();
	if (!_process) {
		plugin.info.error = u"modules/python not found"_q;
		return;
	}
	plugin.info.error = QString();
	if (NeedsPackages(plugin.info)) {
		post({
			{ u"t"_q, u"install"_q },
			{ u"id"_q, plugin.info.id },
			{ u"packages"_q, QJsonArray::fromStringList(
				plugin.info.requirements) },
		});
		return;
	}
	post({
		{ u"t"_q, u"load"_q },
		{ u"id"_q, plugin.info.id },
		{ u"path"_q, QDir::toNativeSeparators(plugin.path) },
		{ u"settings"_q, plugin.settings },
	});
}

void Host::setEnabled(const QString &id, bool enabled) {
	const auto plugin = find(id);
	if (!plugin) {
		return;
	}
	SaveEnabled(id, enabled);
	plugin->info.enabled = enabled;
	if (enabled) {
		load(*plugin);
	} else {
		plugin->running = plugin->send = false;
		plugin->info.hasSettings = false;
		plugin->hooks.clear();
		plugin->menu.clear();
		if (ranges::none_of(_plugins, [](const Plugin &entry) {
			return entry.info.enabled;
		})) {
			stopProcess();
		} else if (_process) {
			post({ { u"t"_q, u"unload"_q }, { u"id"_q, id } });
		}
	}
	_changes.fire({});
}

void Host::post(const QJsonObject &message) {
	if (_process) {
		_process->write(
			QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n');
	}
}

QJsonObject Host::call(const QString &kind, QJsonObject args) {
	const auto number = ++_calls;
	post({
		{ u"t"_q, u"call"_q },
		{ u"n"_q, number },
		{ u"k"_q, kind },
		{ u"a"_q, std::move(args) },
	});
	// The first answer has to wait until Python itself starts.
	const auto till = crl::now()
		+ (_ready ? kCallTimeLimit : kFirstCallTimeLimit);
	while (_process && !_answers.contains(number)) {
		const auto left = till - crl::now();
		if (left <= 0 || _process->state() == QProcess::NotRunning) {
			crashed();
			return {};
		}
		_process->waitForReadyRead(int(left));
		readLines();
	}
	const auto i = _answers.find(number);
	if (i == end(_answers)) {
		return {};
	}
	const auto result = i->second;
	_answers.erase(i);
	return result;
}

void Host::readLines() {
	if (!_process || _reading) {
		return;
	}
	_reading = true;
	const auto guard = gsl::finally([&] { _reading = false; });
	_buffer += _process->readAllStandardOutput();
	while (true) {
		const auto till = _buffer.indexOf('\n');
		if (till < 0) {
			break;
		}
		const auto line = _buffer.left(till);
		_buffer.remove(0, till + 1);
		received(QJsonDocument::fromJson(line).object());
	}
}

void Host::received(const QJsonObject &message) {
	const auto type = message.value(u"t"_q).toString();
	const auto id = message.value(u"id"_q).toString();
	if (type == u"ret"_q) {
		_busy = QString();
		_answers.emplace(
			message.value(u"n"_q).toInt(),
			message.value(u"r"_q).toObject());
	} else if (type == u"busy"_q) {
		_busy = id;
	} else if (type == u"do"_q) {
		requested(message);
	} else if (type == u"log"_q) {
		LOG(("Plugin %1: %2").arg(id, message.value(u"text"_q).toString()));
	} else {
		// Not right now: this can be in the middle of sending a message.
		crl::on_main(this, [=] {
			const auto plugin = find(id);
			if (type == u"ready"_q) {
				_ready = true;
			} else if (type == u"loaded"_q && plugin) {
				plugin->running = true;
				plugin->info.hasSettings = message.value(
					u"settings"_q).toBool();
				_changes.fire({});
			} else if (type == u"error"_q) {
				failed(id, message.value(u"text"_q).toString().trimmed());
			} else if (type == u"page"_q) {
				_pages.fire({
					.id = id,
					.path = message.value(u"path"_q).toArray(),
					.rows = message.value(u"rows"_q).toArray(),
				});
			} else if (type == u"installed"_q && plugin) {
				const auto error = message.value(u"error"_q).toString();
				if (!error.isEmpty()) {
					failed(id, error);
					return;
				}
				auto file = QFile(InstalledMark(plugin->info));
				if (file.open(QIODevice::WriteOnly)) {
					file.write(plugin->info.requirements.join(' ').toUtf8());
					file.close();
				}
				if (plugin->info.enabled && !NeedsPackages(plugin->info)) {
					load(*plugin);
				}
			}
		});
	}
}

void Host::requested(const QJsonObject &message) {
	const auto op = message.value(u"op"_q).toString();
	const auto args = message.value(u"a"_q).toObject();
	const auto number = message.value(u"n"_q);
	if (number.isUndefined()) {
		if (op == u"hooks"_q) {
			// At once: the next message may already need them.
			run(op, args);
		} else {
			crl::on_main(this, [=] { run(op, args); });
		}
		return;
	}
	post({
		{ u"t"_q, u"done"_q },
		{ u"n"_q, number },
		{ u"r"_q, answer(op, args) },
	});
}

QJsonValue Host::answer(const QString &op, const QJsonObject &args) {
	if (op == u"me"_q) {
		const auto session = CurrentSession();
		return PeerToJson(session ? session->user().get() : nullptr);
	} else if (op == u"user"_q || op == u"chat"_q) {
		return PeerToJson(PeerFromDialogId(
			int64(args.value(u"id"_q).toInteger())));
	} else if (op == u"current"_q) {
		const auto controller = CurrentController();
		return PeerToJson(controller
			? controller->activeChatCurrent().peer()
			: nullptr);
	}
	return QJsonObject{ { u"error"_q, u"unknown request"_q } };
}

void Host::run(const QString &op, const QJsonObject &args) {
	const auto text = args.value(u"text"_q).toString();
	const auto plugin = find(args.value(u"id"_q).toString());
	if (op == u"hooks"_q && plugin) {
		plugin->send = args.value(u"send"_q).toBool();
		plugin->hooks.clear();
		for (const auto &value : args.value(u"names"_q).toArray()) {
			const auto pair = value.toArray();
			plugin->hooks.emplace_back(
				pair.at(0).toString(),
				pair.at(1).toBool());
		}
		plugin->menu.clear();
		for (const auto &value : args.value(u"menu"_q).toArray()) {
			const auto fields = value.toObject();
			plugin->menu.push_back({
				.id = fields.value(u"id"_q).toString(),
				.type = fields.value(u"type"_q).toString(),
				.text = fields.value(u"text"_q).toString(),
			});
		}
	} else if (op == u"settings"_q && plugin) {
		plugin->settings = args.value(u"values"_q).toObject();
		save(*plugin);
		if (args.value(u"reload"_q).toBool()) {
			post({ { u"t"_q, u"settings"_q }, { u"id"_q, plugin->info.id } });
		}
	} else if (op == u"toast"_q) {
		ShowText(text);
	} else if (op == u"copy"_q) {
		QGuiApplication::clipboard()->setText(text);
	} else if (op == u"send"_q) {
		send(args);
	} else if (op == u"send_file"_q) {
		sendFile(args);
	} else if (op == u"edit"_q) {
		edit(args);
	} else if (op == u"delete"_q) {
		remove(args);
	} else if (op == u"box"_q) {
		showBox(args);
	} else if (op == u"box_close"_q) {
		const auto i = _boxes.find(args.value(u"box"_q).toInt());
		if (i != end(_boxes)) {
			if (const auto strong = i->second.get()) {
				strong->closeBox();
			}
		}
	}
}

bool Host::tooManySends() {
	const auto now = crl::now();
	while (!_sends.empty() && _sends.front() + kSendsPeriod <= now) {
		_sends.pop_front();
	}
	if (int(_sends.size()) >= kSendsLimit) {
		ShowText(fatr::veil_plugin_flood(fatr::now));
		return true;
	}
	_sends.push_back(now);
	return false;
}

void Host::send(const QJsonObject &args) {
	const auto peer = PeerFromDialogId(
		int64(args.value(u"dialog_id"_q).toInteger()));
	if (!peer || tooManySends()) {
		return;
	}
	auto message = Api::MessageToSend(
		Api::SendAction(peer->owner().history(peer)));
	message.action.clearDraft = false;
	message.action.options.silent = args.value(u"silent"_q).toBool();
	message.action.options.scheduled = TimeId(
		args.value(u"schedule"_q).toInt());
	if (const auto to = args.value(u"reply_to"_q).toInteger()) {
		message.action.replyTo.messageId = FullMsgId(peer->id, MsgId(to));
	}
	message.textWithTags = WithTags(TextFromJson(args));
	if (message.textWithTags.text.trimmed().isEmpty()) {
		return;
	}
	SendingFromPlugin = true;
	const auto guard = gsl::finally([] { SendingFromPlugin = false; });
	peer->session().api().sendMessage(std::move(message));
}

void Host::sendFile(const QJsonObject &args) {
	const auto peer = PeerFromDialogId(
		int64(args.value(u"dialog_id"_q).toInteger()));
	if (!peer || tooManySends()) {
		return;
	}
	auto list = Storage::PrepareMediaList(
		QStringList{ args.value(u"path"_q).toString() },
		st::sendMediaPreviewSize,
		peer->session().premium());
	if (list.error != Ui::PreparedList::Error::None || list.files.empty()) {
		return;
	}
	list.files.front().caption = WithTags(TextFromJson(args));
	auto action = Api::SendAction(peer->owner().history(peer));
	action.clearDraft = false;
	if (const auto to = args.value(u"reply_to"_q).toInteger()) {
		action.replyTo.messageId = FullMsgId(peer->id, MsgId(to));
	}
	peer->session().api().sendFiles(
		std::move(list),
		(args.value(u"kind"_q).toString() == u"photo"_q)
			? SendMediaType::Photo
			: SendMediaType::File,
		nullptr,
		action);
}

void Host::edit(const QJsonObject &args) {
	const auto peer = PeerFromDialogId(
		int64(args.value(u"dialog_id"_q).toInteger()));
	const auto item = peer
		? peer->owner().message(
			peer->id,
			MsgId(args.value(u"message_id"_q).toInteger()))
		: nullptr;
	if (!item || !item->allowsEdit(base::unixtime::now())) {
		return;
	}
	Api::EditTextMessage(
		item,
		TextFromJson(args),
		Data::WebPageDraft(),
		Api::SendOptions(),
		[](mtpRequestId) {},
		[](const QString &error, mtpRequestId) { ShowText(error); },
		false);
}

void Host::remove(const QJsonObject &args) {
	const auto peer = PeerFromDialogId(
		int64(args.value(u"dialog_id"_q).toInteger()));
	if (!peer) {
		return;
	}
	auto ids = MessageIdsList();
	auto revoke = args.value(u"everyone"_q).toBool();
	for (const auto &value : args.value(u"ids"_q).toArray()) {
		const auto item = peer->owner().message(
			peer->id,
			MsgId(value.toInteger()));
		if (item && item->out() && item->canDelete()) {
			revoke = revoke
				&& item->canDeleteForEveryone(base::unixtime::now());
			ids.push_back(item->fullId());
		}
	}
	if (!ids.empty()) {
		peer->owner().histories().deleteMessages(ids, revoke);
	}
}

void Host::showBox(const QJsonObject &args) {
	const auto window = Core::App().activeWindow();
	if (!window) {
		return;
	}
	const auto id = args.value(u"box"_q).toInt();
	const auto event = crl::guard(this, [=](const QString &kind, int which) {
		post({
			{ u"t"_q, u"box"_q },
			{ u"box"_q, id },
			{ u"kind"_q, kind },
			{ u"which"_q, which },
		});
	});
	window->show(Box([=](not_null<Ui::GenericBox*> box) {
		_boxes[id] = base::make_weak(box.get());
		const auto title = args.value(u"title"_q).toString();
		if (!title.isEmpty()) {
			box->setTitle(rpl::single(title));
		}
		const auto message = args.value(u"message"_q).toString();
		if (!message.isEmpty()) {
			box->addRow(object_ptr<Ui::FlatLabel>(
				box,
				message,
				st::boxLabel));
		}
		const auto items = args.value(u"items"_q).toArray();
		if (!items.isEmpty()) {
			const auto card = ::FA::Ui::CreateCardContainer(
				box->verticalLayout());
			for (auto i = 0; i != int(items.size()); ++i) {
				if (i) {
					::FA::Ui::AddCardDivider(card);
				}
				::FA::Ui::AddCardButton(
					card,
					rpl::single(items.at(i).toString()),
					[=] { event(u"item"_q, i); });
			}
		}
		const auto buttons = args.value(u"buttons"_q).toArray();
		for (const auto &value : buttons) {
			const auto fields = value.toObject();
			const auto which = fields.value(u"id"_q).toInt();
			box->addButton(
				rpl::single(fields.value(u"text"_q).toString()),
				[=] { event(u"button"_q, which); },
				fields.value(u"red"_q).toBool()
					? st::attentionBoxButton
					: st::defaultBoxButton);
		}
		if (buttons.isEmpty() && !args.value(u"loading"_q).toBool()) {
			box->addButton(tr::lng_close(), [=] { box->closeBox(); });
		}
		box->boxClosing() | rpl::on_next([=] {
			event(u"closed"_q, 0);
		}, box->lifetime());
	}));
}

void Host::failed(const QString &id, const QString &error) {
	LOG(("Plugin %1 Error: %2").arg(id, error));
	const auto plugin = find(id);
	if (!plugin) {
		return;
	}
	const auto first = plugin->info.error.isEmpty();
	plugin->info.error = error.section('\n', -1);
	if (first) {
		ShowText(plugin->info.name + u": "_q + plugin->info.error);
	}
	_changes.fire({});
}

void Host::save(const Plugin &plugin) const {
	QDir().mkpath(DataFolder());
	auto file = QSaveFile(DataFolder() + plugin.info.id + u".json"_q);
	if (file.open(QIODevice::WriteOnly)) {
		file.write(QJsonDocument(plugin.settings).toJson());
		file.commit();
	}
}

bool Host::listens(const QString &name) const {
	return ranges::any_of(_plugins, [&](const Plugin &plugin) {
		return ranges::any_of(plugin.hooks, [&](const auto &hook) {
			return hook.second
				? name.contains(hook.first)
				: (name == hook.first);
		});
	});
}

void Host::watch(Main::Session *session) {
	_sessionLifetime.destroy();
	if (!session) {
		return;
	}
	session->data().newItemAdded(
	) | rpl::on_next([=](not_null<HistoryItem*> item) {
		if (item->isService()
			|| (!listens(u"TL_updateNewMessage"_q)
				&& !listens(u"TL_updateNewChannelMessage"_q)
				&& !listens(u"TL_updates"_q))) {
			return;
		}
		// Not right now: the message is still being added to the chat.
		const auto itemId = item->fullId();
		crl::on_main(session, crl::guard(this, [=] {
			if (const auto item = session->data().message(itemId)) {
				post({
					{ u"t"_q, u"message"_q },
					{ u"a"_q, ItemToJson(item) },
				});
			}
		}));
	}, _sessionLifetime);
}

bool Host::filterOutgoing(Api::MessageToSend &message) {
	if (message.textWithTags.text.isEmpty()
		|| ranges::none_of(_plugins, &Plugin::send)) {
		return true;
	}
	const auto entities = EntitiesToJson(
		TextUtilities::ConvertTextTagsToEntities(message.textWithTags.tags));
	const auto &options = message.action.options;
	const auto result = call(u"send"_q, {
		{ u"text"_q, message.textWithTags.text },
		{ u"entities"_q, entities },
		{ u"dialog_id"_q, qint64(DialogId(message.action.history->peer)) },
		{ u"reply_to"_q, qint64(message.action.replyTo.messageId.msg.bare) },
		{ u"silent"_q, options.silent },
		{ u"schedule"_q, int(options.scheduled) },
	});
	if (result.value(u"cancel"_q).toBool()) {
		return false;
	} else if (result.contains(u"text"_q)) {
		message.textWithTags = WithTags(TextFromJson(result));
	}
	return true;
}

bool Host::cancels(const QString &request) {
	if (!listens(request)) {
		return false;
	}
	const auto result = call(u"request"_q, { { u"name"_q, request } });
	return result.value(u"cancel"_q).toBool()
		|| result.value(u"offline"_q).toBool();
}

void Host::enumerateMenu(
		const QString &type,
		Fn<void(const QString &text, Fn<void(QJsonObject)> click)> callback) {
	for (const auto &plugin : _plugins) {
		for (const auto &item : plugin.menu) {
			if (item.type != type) {
				continue;
			}
			callback(item.text, crl::guard(this, [
				=,
				plugin = plugin.info.id,
				item = item.id
			](QJsonObject context) {
				post({
					{ u"t"_q, u"menu"_q },
					{ u"id"_q, plugin },
					{ u"item"_q, item },
					{ u"context"_q, context },
				});
			}));
		}
	}
}

void FillRows(
		not_null<Window::SessionController*> controller,
		not_null<Ui::VerticalLayout*> container,
		const Page &page) {
	container->clear();
	const auto id = page.id;
	const auto changed = [=, path = page.path](int index, QJsonValue value) {
		auto message = QJsonObject{
			{ u"t"_q, u"changed"_q },
			{ u"id"_q, id },
			{ u"path"_q, path },
			{ u"index"_q, index },
		};
		if (!value.isUndefined()) {
			message.insert(u"value"_q, value);
		}
		if (Instance) {
			Instance->post(message);
		}
	};
	auto card = (Ui::VerticalLayout*)nullptr;
	const auto next = [&] {
		if (card) {
			::FA::Ui::AddCardDivider(card);
		} else {
			card = ::FA::Ui::CreateCardContainer(container);
		}
	};
	for (const auto &value : page.rows) {
		const auto row = value.toObject();
		const auto kind = row.value(u"kind"_q).toString();
		const auto index = row.value(u"index"_q).toInt();
		const auto text = row.value(u"text"_q).toString();
		const auto about = row.value(u"subtext"_q).toString();
		const auto current = row.value(u"value"_q);
		if (kind == u"header"_q) {
			card = nullptr;
			::FA::Ui::AddModernSectionHeader(container, rpl::single(text));
		} else if (kind == u"divider"_q) {
			card = nullptr;
			if (!text.isEmpty()) {
				::FA::Ui::AddCardDescription(container, rpl::single(text));
			}
		} else if (kind == u"switch"_q) {
			next();
			::FA::Ui::AddCardToggle(
				card,
				rpl::single(text),
				rpl::single(about),
				rpl::single(current.toBool()),
				[=](bool enabled) { changed(index, enabled); });
		} else if (kind == u"selector"_q) {
			auto items = std::vector<QString>();
			for (const auto &item : row.value(u"items"_q).toArray()) {
				items.push_back(item.toString());
			}
			if (items.empty()) {
				continue;
			}
			next();
			const auto chosen = container->lifetime().make_state<
				rpl::variable<int>>(std::clamp(
					current.toInt(),
					0,
					int(items.size()) - 1));
			::FA::Ui::AddCardButton(card, rpl::single(text), [=] {
				controller->show(Box([=](not_null<Ui::GenericBox*> box) {
					SingleChoiceBox(box, {
						.title = rpl::single(text),
						.options = items,
						.initialSelection = chosen->current(),
						.callback = [=](int now) {
							*chosen = now;
							changed(index, now);
						},
					});
				}));
			}, nullptr, chosen->value() | rpl::map([=](int now) {
				return items[now];
			}));
		} else if (kind == u"input"_q || kind == u"edittext"_q) {
			next();
			const auto raw = card->add(object_ptr<Ui::VerticalLayout>(card));
			if (!text.isEmpty()) {
				raw->add(
					object_ptr<Ui::FlatLabel>(raw, text, st::defaultFlatLabel),
					style::margins(16, 12, 16, 0));
			}
			const auto multiline = row.value(u"multiline"_q).toBool();
			const auto field = raw->add(
				object_ptr<Ui::InputField>(
					raw,
					st::defaultInputField,
					multiline
						? Ui::InputField::Mode::MultiLine
						: Ui::InputField::Mode::SingleLine,
					rpl::single(about + row.value(u"hint"_q).toString()),
					current.toString()),
				style::margins(16, 8, 16, 12));
			if (const auto limit = row.value(u"max_length"_q).toInt()) {
				field->setMaxLength(limit);
			}
			field->changes() | rpl::on_next([=] {
				changed(index, field->getLastText());
			}, field->lifetime());
		} else if (kind == u"text"_q) {
			next();
			const auto clickable = row.value(u"clickable"_q).toBool();
			auto path = std::vector<int>();
			for (const auto &step : page.path) {
				path.push_back(step.toInt());
			}
			path.push_back(index);
			const auto sub = row.value(u"sub"_q).toBool();
			::FA::Ui::AddCardButton(
				card,
				rpl::single(about.isEmpty() ? text : (text + '\n' + about)),
				clickable ? Fn<void()>([=] {
					changed(index, QJsonValue(QJsonValue::Undefined));
					if (sub) {
						ShowSettings(controller, id, path);
					}
				}) : Fn<void()>(),
				nullptr,
				nullptr,
				sub);
		}
	}
	if (const auto width = container->width(); width > 0) {
		container->resizeToWidth(width);
	}
}

} // namespace

void Start() {
	if (!Instance) {
		Instance = std::make_unique<Host>();
	}
}

void Stop() {
	Instance = nullptr;
}

void Reload() {
	if (Instance) {
		Instance->reload();
	}
}

QString Folder() {
	return cWorkingDir() + u"plugins/"_q;
}

std::vector<Info> List() {
	return Instance ? Instance->list() : std::vector<Info>();
}

rpl::producer<> Changes() {
	if (Instance) {
		return Instance->changes();
	}
	return rpl::never<>();
}

void SetEnabled(const QString &id, bool enabled) {
	if (Instance) {
		Instance->setEnabled(id, enabled);
	}
}

void Install(
		not_null<Window::SessionController*> controller,
		const QByteArray &code) {
	const auto info = ParseHeader(QString(), code);
	if (!Instance || !GoodId(info.id) || code.size() > kFileLimit) {
		controller->showToast(fatr::veil_plugin_bad_file(fatr::now));
		return;
	}
	auto text = info.name;
	if (!info.version.isEmpty()) {
		text += ' ' + info.version;
	}
	if (!info.author.isEmpty()) {
		text += u", "_q + info.author;
	}
	if (!info.about.isEmpty()) {
		text += u"\n\n"_q + info.about;
	}
	if (!info.androidOnly.isEmpty()) {
		text += u"\n\n"_q
			+ fatr::veil_plugin_android(fatr::now).arg(info.androidOnly);
	}
	if (!info.requirements.isEmpty()) {
		text += u"\n\n"_q + fatr::veil_plugin_packages(fatr::now).arg(
			info.requirements.join(u", "_q));
	}
	text += u"\n\n"_q + fatr::veil_plugin_trust(fatr::now);
	controller->show(Ui::MakeConfirmBox({
		.text = text,
		.confirmed = [=](Fn<void()> close) {
			close();
			QDir().mkpath(Folder());
			auto file = QSaveFile(Folder() + info.id + u".plugin"_q);
			if (!file.open(QIODevice::WriteOnly)
				|| file.write(code) != code.size()
				|| !file.commit()) {
				controller->showToast(fatr::veil_plugin_bad_file(fatr::now));
				return;
			}
			SaveEnabled(info.id, true);
			Reload();
			controller->showToast(
				fatr::veil_plugin_installed(fatr::now).arg(info.name));
		},
		.confirmText = fatr::veil_plugin_install(),
		.title = fatr::veil_plugin_new(),
	}));
}

void ShowSettings(
		not_null<Window::SessionController*> controller,
		const QString &id,
		std::vector<int> path) {
	if (!Instance) {
		return;
	}
	const auto list = List();
	const auto i = ranges::find(list, id, &Info::id);
	if (i == end(list)) {
		return;
	}
	auto steps = QJsonArray();
	for (const auto step : path) {
		steps.push_back(step);
	}
	const auto name = i->name;
	controller->show(Box([=](not_null<Ui::GenericBox*> box) {
		box->setTitle(rpl::single(name));
		box->setWidth(st::boxWideWidth);
		const auto rows = box->addRow(
			object_ptr<Ui::VerticalLayout>(box),
			style::margins());
		Instance->pages() | rpl::filter([=](const Page &page) {
			return (page.id == id) && (page.path == steps);
		}) | rpl::on_next([=](const Page &page) {
			FillRows(controller, rows, page);
		}, rows->lifetime());
		box->addButton(tr::lng_close(), [=] { box->closeBox(); });
	}));
	Instance->post({
		{ u"t"_q, u"settings"_q },
		{ u"id"_q, id },
		{ u"path"_q, steps },
	});
}

bool FilterOutgoing(Api::MessageToSend &message) {
	return !Instance
		|| SendingFromPlugin
		|| Instance->filterOutgoing(message);
}

bool Cancels(const QString &request) {
	return Instance && Instance->cancels(request);
}

void FillMessageMenu(not_null<Ui::PopupMenu*> menu, HistoryItem *item) {
	if (!Instance || !item || item->isService()) {
		return;
	}
	const auto itemId = item->fullId();
	const auto session = &item->history()->session();
	Instance->enumerateMenu(u"message"_q, [&](
			const QString &text,
			Fn<void(QJsonObject)> click) {
		menu->addAction(text, crl::guard(session, [=] {
			if (const auto item = session->data().message(itemId)) {
				click({
					{ u"dialog_id"_q, qint64(DialogId(item->history()->peer)) },
					{ u"message"_q, ItemToJson(item) },
				});
			}
		}), &st::menuIconCustomize);
	});
}

void FillChatMenu(
		const Ui::Menu::MenuCallback &addAction,
		not_null<PeerData*> peer) {
	if (!Instance) {
		return;
	}
	for (const auto &type : { u"chat"_q, u"profile"_q }) {
		Instance->enumerateMenu(type, [&](
				const QString &text,
				Fn<void(QJsonObject)> click) {
			addAction(text, crl::guard(&peer->session(), [=] {
				click({
					{ u"dialog_id"_q, qint64(DialogId(peer)) },
					{ peer->isUser() ? u"user"_q : u"chat"_q, PeerToJson(peer) },
				});
			}), &st::menuIconCustomize);
		});
	}
}

std::vector<DrawerItem> DrawerItems() {
	auto result = std::vector<DrawerItem>();
	if (Instance) {
		for (const auto &type : { u"drawer"_q, u"drawer_main"_q }) {
			Instance->enumerateMenu(type, [&](
					const QString &text,
					Fn<void(QJsonObject)> click) {
				result.push_back({ text, [=] { click({}); } });
			});
		}
	}
	return result;
}

} // namespace Veil::Plugins