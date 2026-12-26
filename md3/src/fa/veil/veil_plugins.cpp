/*
This file is part of Veilgram,
an unofficial fork of FAgram Desktop.

For license and copyright information please follow this link:
https://github.com/fagramdesktop/fadesktop/blob/dev/LEGAL
*/
#include "fa/veil/veil_plugins.h"

#include "api/api_common.h"
#include "apiwrap.h"
#include "base/timer.h"
#include "base/unixtime.h"
#include "base/weak_ptr.h"
#include "core/application.h"
#include "data/data_histories.h"
#include "data/data_msg_id.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "data/data_user.h"
#include "dialogs/dialogs_key.h"
#include "fa/settings/fa_settings.h"
#include "fa/veil/veil_bundled.h"
#include "fa/veil/veil_prelude.h"
#include "history/history.h"
#include "history/history_item.h"
#include "main/main_account.h"
#include "main/main_domain.h"
#include "main/main_session.h"
#include "settings.h"
#include "ui/basic_click_handlers.h"
#include "ui/widgets/popup_menu.h"
#include "window/window_controller.h"
#include "window/window_session_controller.h"
#include "styles/style_menu_icons.h"

#include "fa/veil/lua/lua.h"
#include "fa/veil/lua/lauxlib.h"
#include "fa/veil/lua/lualib.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QRegularExpression>
#include <QtCore/QSaveFile>
#include <QtCore/QUrl>
#include <QtGui/QClipboard>
#include <QtGui/QGuiApplication>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkRequest>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <deque>

namespace Veil::Plugins {
namespace {

constexpr auto kMemoryLimit = std::size_t(32 * 1024 * 1024);
constexpr auto kFileLimit = 512 * 1024;
constexpr auto kInstructionsBetweenChecks = 10'000;
constexpr auto kCallTimeLimit = crl::time(300);
constexpr auto kStartTimeLimit = crl::time(2000);
constexpr auto kErrorsLimit = 10;
constexpr auto kSendsLimit = 20;
constexpr auto kSendsPeriod = crl::time(60 * 1000);
constexpr auto kMinTimerDelay = 0.2;
constexpr auto kMaxTimerDelay = 24. * 3600.;
constexpr auto kTimersLimit = 100;
constexpr auto kHttpTimeout = 15 * 1000;
constexpr auto kHttpSizeLimit = 1024 * 1024;
constexpr auto kHttpRequestsLimit = 8;
constexpr auto kJsonDepthLimit = 16;
constexpr auto kSaveDelay = crl::time(1000);

bool SendingFromPlugin = false;

struct Memory {
	std::size_t used = 0;

	// Outside of a protected call an "out of memory" error would close the
	// app, so the limit works only while the plugin's own code is running.
	bool limited = false;
};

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

[[nodiscard]] QString DataFolder() {
	return Folder() + u"data/"_q;
}

[[nodiscard]] QByteArray ReadFile(const QString &path) {
	auto file = QFile(path);
	return (file.size() <= kFileLimit && file.open(QIODevice::ReadOnly))
		? file.readAll()
		: QByteArray();
}

// -- @name, -- @version, -- @author, -- @about, -- @host example.com
// -- @toggle key true|false Title
// -- @text key Title = default value
[[nodiscard]] Info ParseHeader(const QString &id, const QByteArray &code) {
	static const auto expression = QRegularExpression(
		u"^--\\s*@(\\w+)\\s+(.*)$"_q);
	static const auto toggle = QRegularExpression(
		u"^(\\w+)\\s+(true|false)\\s+(.+)$"_q);
	static const auto field = QRegularExpression(
		u"^(\\w+)\\s+([^=]+?)\\s*(?:=\\s*(.*))?$"_q);

	auto result = Info{ .id = id, .name = id };
	const auto lines = QString::fromUtf8(code).split('\n');
	for (const auto &raw : lines) {
		const auto line = raw.trimmed();
		if (line.isEmpty()) {
			continue;
		} else if (!line.startsWith(u"--"_q)) {
			break;
		}
		const auto match = expression.match(line);
		if (!match.hasMatch()) {
			continue;
		}
		const auto key = match.captured(1);
		const auto value = match.captured(2).trimmed();
		if (key == u"name"_q) {
			result.name = value;
		} else if (key == u"version"_q) {
			result.version = value;
		} else if (key == u"author"_q) {
			result.author = value;
		} else if (key == u"about"_q) {
			result.about = value;
		} else if (key == u"host"_q) {
			result.hosts.push_back(value.toLower());
		} else if (key == u"toggle"_q) {
			const auto parts = toggle.match(value);
			if (parts.hasMatch()) {
				result.fields.push_back({
					.key = parts.captured(1),
					.title = parts.captured(3),
					.value = (parts.captured(2) == u"true"_q),
				});
			}
		} else if (key == u"text"_q) {
			const auto parts = field.match(value);
			if (parts.hasMatch()) {
				result.fields.push_back({
					.key = parts.captured(1),
					.title = parts.captured(2),
					.value = parts.captured(3),
				});
			}
		}
	}
	return result;
}

// Lua values.

void Push(lua_State *lua, const QString &value) {
	const auto utf8 = value.toUtf8();
	lua_pushlstring(lua, utf8.constData(), std::size_t(utf8.size()));
}

void Push(lua_State *lua, const QJsonValue &value) {
	luaL_checkstack(lua, 4, "too many values");
	switch (value.type()) {
	case QJsonValue::Bool:
		lua_pushboolean(lua, value.toBool() ? 1 : 0);
		break;
	case QJsonValue::Double: {
		const auto number = value.toDouble();
		constexpr auto kExact = 9007199254740992.;
		if (number == std::floor(number) && std::abs(number) < kExact) {
			lua_pushinteger(lua, lua_Integer(number));
		} else {
			lua_pushnumber(lua, number);
		}
	} break;
	case QJsonValue::String:
		Push(lua, value.toString());
		break;
	case QJsonValue::Array: {
		const auto array = value.toArray();
		lua_createtable(lua, int(array.size()), 0);
		for (auto i = 0; i != int(array.size()); ++i) {
			Push(lua, array.at(i));
			lua_rawseti(lua, -2, i + 1);
		}
	} break;
	case QJsonValue::Object: {
		const auto object = value.toObject();
		lua_createtable(lua, 0, int(object.size()));
		for (auto i = object.constBegin(); i != object.constEnd(); ++i) {
			Push(lua, i.key());
			Push(lua, i.value());
			lua_rawset(lua, -3);
		}
	} break;
	default:
		lua_pushnil(lua);
		break;
	}
}

[[nodiscard]] QString ToString(lua_State *lua, int index) {
	auto size = std::size_t(0);
	const auto data = luaL_checklstring(lua, index, &size);
	return QString::fromUtf8(data, qsizetype(size));
}

[[nodiscard]] QJsonValue ToJson(lua_State *lua, int index, int depth = 0) {
	if (depth > kJsonDepthLimit) {
		luaL_error(lua, "the table is too deep");
	}
	luaL_checkstack(lua, 4, "too many values");
	index = lua_absindex(lua, index);
	switch (lua_type(lua, index)) {
	case LUA_TBOOLEAN:
		return (lua_toboolean(lua, index) != 0);
	case LUA_TNUMBER:
		return lua_isinteger(lua, index)
			? QJsonValue(qint64(lua_tointeger(lua, index)))
			: QJsonValue(double(lua_tonumber(lua, index)));
	case LUA_TSTRING:
		return ToString(lua, index);
	case LUA_TTABLE: {
		const auto count = lua_Integer(lua_rawlen(lua, index));
		if (count > 0) {
			auto array = QJsonArray();
			for (auto i = lua_Integer(1); i <= count; ++i) {
				lua_rawgeti(lua, index, i);
				array.push_back(ToJson(lua, -1, depth + 1));
				lua_pop(lua, 1);
			}
			return array;
		}
		auto object = QJsonObject();
		lua_pushnil(lua);
		while (lua_next(lua, index) != 0) {
			// A copy of the key: lua_tolstring would change a number in place.
			lua_pushvalue(lua, -2);
			const auto key = ToString(lua, -1);
			lua_pop(lua, 1);
			object.insert(key, ToJson(lua, -1, depth + 1));
			lua_pop(lua, 1);
		}
		return object;
	}
	}
	return QJsonValue();
}

void SetText(lua_State *lua, const char *key, const QString &value) {
	Push(lua, value);
	lua_setfield(lua, -2, key);
}

void SetInteger(lua_State *lua, const char *key, int64 value) {
	lua_pushinteger(lua, lua_Integer(value));
	lua_setfield(lua, -2, key);
}

void SetFlag(lua_State *lua, const char *key, bool value) {
	lua_pushboolean(lua, value ? 1 : 0);
	lua_setfield(lua, -2, key);
}

[[nodiscard]] QString PeerType(not_null<PeerData*> peer) {
	if (const auto user = peer->asUser()) {
		return user->isBot() ? u"bot"_q : u"user"_q;
	}
	return (peer->isChat() || peer->isMegagroup())
		? u"group"_q
		: u"channel"_q;
}

void PushPeer(lua_State *lua, not_null<PeerData*> peer) {
	lua_createtable(lua, 0, 5);
	SetInteger(lua, "id", int64(peer->id.value));
	SetText(lua, "title", peer->name());
	SetText(lua, "username", peer->username());
	SetText(lua, "type", PeerType(peer));
	SetFlag(lua, "self", peer->isSelf());
}

void PushItem(lua_State *lua, not_null<HistoryItem*> item) {
	const auto peer = item->history()->peer;
	const auto from = item->from();
	lua_createtable(lua, 0, 13);
	SetInteger(lua, "id", item->id.bare);
	SetInteger(lua, "chat_id", int64(peer->id.value));
	SetText(lua, "chat_title", peer->name());
	SetText(lua, "chat_type", PeerType(peer));
	SetInteger(lua, "sender_id", int64(from->id.value));
	SetText(lua, "sender_name", from->name());
	SetText(lua, "sender_type", PeerType(from));
	SetText(lua, "text", item->originalText().text);
	SetInteger(lua, "date", item->date());
	SetInteger(lua, "reply_to_id", item->replyToId().bare);
	SetFlag(lua, "out", item->out());
	SetFlag(lua, "media", item->media() != nullptr);
	SetFlag(lua, "service", item->isService());
}

// A plugin.

class Script final : public base::has_weak_ptr {
public:
	Script(const QString &id, const QByteArray &code);
	~Script();

	[[nodiscard]] Info info() const;
	[[nodiscard]] const QString &id() const {
		return _info.id;
	}
	[[nodiscard]] bool running() const {
		return _lua != nullptr;
	}

	void start();
	void stop();
	void approveHosts();
	void setField(const QString &key, const QJsonValue &value);

	void messageAdded(not_null<HistoryItem*> item);
	[[nodiscard]] bool filterOutgoing(Api::MessageToSend &message);
	void fillMenu(not_null<Ui::PopupMenu*> menu, not_null<HistoryItem*> item);

	// Called from Lua. An empty string means that everything is fine.
	[[nodiscard]] QString send(PeerId peerId, const QString &text, MsgId to);
	[[nodiscard]] QString remove(FullMsgId itemId, bool forEveryone);
	[[nodiscard]] QString http(
		int id,
		const QUrl &url,
		const QByteArray &method,
		const QByteArray &body,
		const QJsonObject &headers);
	[[nodiscard]] int nextId() {
		return ++_lastId;
	}
	[[nodiscard]] bool addTimer(int id, crl::time delay, bool again);
	void cancelTimer(int id);
	[[nodiscard]] QJsonValue stored(const QString &key) const;
	void store(const QString &key, const QJsonValue &value);
	[[nodiscard]] QJsonValue field(const QString &key) const;
	void checkTime(lua_State *lua) const;

private:
	[[nodiscard]] bool prepare(const char *method);
	[[nodiscard]] bool invoke(
		int arguments,
		int results,
		crl::time limit = kCallTimeLimit);
	void timerFired(int id, bool again);
	void httpDone(int id, not_null<QNetworkReply*> reply);
	void failed(const QString &error);
	void load();
	void save();

	Info _info;
	QByteArray _code;
	QJsonObject _data;
	Memory _memory;
	lua_State *_lua = nullptr;
	int _api = LUA_NOREF;
	int _lastId = 0;
	int _errors = 0;
	int _requests = 0;
	bool _busy = false;
	crl::time _deadline = 0;
	std::deque<crl::time> _sends;
	base::flat_map<int, std::unique_ptr<base::Timer>> _timers;
	std::unique_ptr<QNetworkAccessManager> _network;
	base::Timer _saveTimer;

};

class Manager final : public base::has_weak_ptr {
public:
	Manager();
	~Manager();

	void reload();
	void setEnabled(const QString &id, bool enabled);
	void setField(
		const QString &id,
		const QString &key,
		const QJsonValue &value);
	[[nodiscard]] std::vector<Info> list() const;
	[[nodiscard]] rpl::producer<> changes() const {
		return _changes.events();
	}
	void changed() {
		_changes.fire({});
	}

	[[nodiscard]] bool filterOutgoing(Api::MessageToSend &message);
	void fillMenu(not_null<Ui::PopupMenu*> menu, not_null<HistoryItem*> item);

private:
	void watch(Main::Session *session);
	[[nodiscard]] Script *find(const QString &id) const;

	std::vector<std::unique_ptr<Script>> _scripts;
	rpl::event_stream<> _changes;
	rpl::lifetime _sessionLifetime;
	rpl::lifetime _lifetime;

};

std::unique_ptr<Manager> Instance;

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

// Functions for prelude.lua.

[[nodiscard]] Script *Get(lua_State *lua) {
	return *static_cast<Script**>(lua_getextraspace(lua));
}

[[nodiscard]] PeerId CheckPeer(lua_State *lua, int index) {
	return PeerId(PeerIdHelper(BareId(luaL_checkinteger(lua, index))));
}

int Result(lua_State *lua, const QString &error) {
	if (error.isEmpty()) {
		lua_pushboolean(lua, 1);
		return 1;
	}
	lua_pushnil(lua);
	Push(lua, error);
	return 2;
}

int HostSend(lua_State *lua) {
	const auto peerId = CheckPeer(lua, 1);
	const auto text = ToString(lua, 2);
	const auto to = MsgId(int64(luaL_optinteger(lua, 3, 0)));
	return Result(lua, Get(lua)->send(peerId, text, to));
}

int HostDelete(lua_State *lua) {
	const auto peerId = CheckPeer(lua, 1);
	const auto itemId = MsgId(int64(luaL_checkinteger(lua, 2)));
	const auto forEveryone = (lua_toboolean(lua, 3) != 0);
	return Result(
		lua,
		Get(lua)->remove(FullMsgId(peerId, itemId), forEveryone));
}

int HostToast(lua_State *lua) {
	ShowText(ToString(lua, 1));
	return 0;
}

int HostCopy(lua_State *lua) {
	QGuiApplication::clipboard()->setText(ToString(lua, 1));
	return 0;
}

int HostLog(lua_State *lua) {
	LOG(("Plugin %1: %2").arg(Get(lua)->id(), ToString(lua, 1)));
	return 0;
}

int HostOpen(lua_State *lua) {
	const auto url = ToString(lua, 1);
	const auto scheme = QUrl(url).scheme().toLower();
	if (scheme != u"https"_q && scheme != u"http"_q && scheme != u"tg"_q) {
		return Result(lua, u"only http, https and tg links"_q);
	}
	crl::on_main([=] { UrlClickHandler::Open(url); });
	return Result(lua, QString());
}

int HostOpenChat(lua_State *lua) {
	const auto peerId = CheckPeer(lua, 1);
	const auto session = CurrentSession();
	const auto peer = session ? session->data().peerLoaded(peerId) : nullptr;
	if (!peer) {
		return Result(lua, u"chat not found"_q);
	}
	crl::on_main(&peer->session(), [=] {
		const auto controller = CurrentController();
		if (controller && &controller->session() == &peer->session()) {
			controller->showPeerHistory(peer);
		}
	});
	return Result(lua, QString());
}

int HostMe(lua_State *lua) {
	if (const auto session = CurrentSession()) {
		PushPeer(lua, session->user());
	} else {
		lua_pushnil(lua);
	}
	return 1;
}

int HostChat(lua_State *lua) {
	const auto peerId = CheckPeer(lua, 1);
	const auto session = CurrentSession();
	if (const auto peer = session
		? session->data().peerLoaded(peerId)
		: nullptr) {
		PushPeer(lua, peer);
	} else {
		lua_pushnil(lua);
	}
	return 1;
}

int HostCurrent(lua_State *lua) {
	const auto controller = CurrentController();
	if (const auto peer = controller
		? controller->activeChatCurrent().peer()
		: nullptr) {
		PushPeer(lua, peer);
	} else {
		lua_pushnil(lua);
	}
	return 1;
}

int HostTime(lua_State *lua) {
	lua_pushinteger(lua, lua_Integer(base::unixtime::now()));
	return 1;
}

int HostStoreGet(lua_State *lua) {
	Push(lua, Get(lua)->stored(ToString(lua, 1)));
	return 1;
}

int HostStoreSet(lua_State *lua) {
	const auto key = ToString(lua, 1);
	Get(lua)->store(key, ToJson(lua, 2));
	return 0;
}

int HostSetting(lua_State *lua) {
	Push(lua, Get(lua)->field(ToString(lua, 1)));
	return 1;
}

int HostTimer(lua_State *lua) {
	const auto seconds = std::clamp(
		double(luaL_checknumber(lua, 1)),
		kMinTimerDelay,
		kMaxTimerDelay);
	const auto again = (lua_toboolean(lua, 2) != 0);
	const auto script = Get(lua);
	const auto id = script->nextId();
	if (!script->addTimer(id, crl::time(seconds * 1000), again)) {
		luaL_error(lua, "too many timers");
	}
	lua_pushinteger(lua, id);
	return 1;
}

int HostCancel(lua_State *lua) {
	Get(lua)->cancelTimer(int(luaL_checkinteger(lua, 1)));
	return 0;
}

int HostJsonEncode(lua_State *lua) {
	const auto value = ToJson(lua, 1);
	const auto document = value.isArray()
		? QJsonDocument(value.toArray())
		: QJsonDocument(value.toObject());
	Push(lua, QString::fromUtf8(document.toJson(QJsonDocument::Compact)));
	return 1;
}

int HostJsonDecode(lua_State *lua) {
	auto error = QJsonParseError();
	const auto document = QJsonDocument::fromJson(
		ToString(lua, 1).toUtf8(),
		&error);
	if (error.error != QJsonParseError::NoError) {
		return Result(lua, error.errorString());
	}
	Push(lua, document.isArray()
		? QJsonValue(document.array())
		: QJsonValue(document.object()));
	return 1;
}

int HostHttp(lua_State *lua) {
	const auto url = QUrl(ToString(lua, 1));
	const auto method = ToString(lua, 2).toUpper().toLatin1();
	const auto body = ToString(lua, 3).toUtf8();
	const auto headers = ToJson(lua, 4).toObject();
	const auto script = Get(lua);
	const auto id = script->nextId();
	const auto error = script->http(id, url, method, body, headers);
	if (!error.isEmpty()) {
		return Result(lua, error);
	}
	lua_pushinteger(lua, id);
	return 1;
}

constexpr luaL_Reg kHostFunctions[] = {
	{ "send", HostSend },
	{ "delete", HostDelete },
	{ "toast", HostToast },
	{ "copy", HostCopy },
	{ "log", HostLog },
	{ "open", HostOpen },
	{ "open_chat", HostOpenChat },
	{ "me", HostMe },
	{ "chat", HostChat },
	{ "current", HostCurrent },
	{ "time", HostTime },
	{ "store_get", HostStoreGet },
	{ "store_set", HostStoreSet },
	{ "setting", HostSetting },
	{ "timer", HostTimer },
	{ "cancel", HostCancel },
	{ "json_encode", HostJsonEncode },
	{ "json_decode", HostJsonDecode },
	{ "http", HostHttp },
	{ nullptr, nullptr },
};

void *Allocate(void *data, void *pointer, std::size_t was, std::size_t now) {
	const auto memory = static_cast<Memory*>(data);
	const auto old = pointer ? was : std::size_t(0);
	if (!now) {
		std::free(pointer);
		memory->used -= old;
		return nullptr;
	} else if (memory->limited
		&& now > old
		&& memory->used + (now - old) > kMemoryLimit) {
		return nullptr;
	}
	const auto result = std::realloc(pointer, now);
	if (result) {
		memory->used += now;
		memory->used -= old;
	}
	return result;
}

int Traceback(lua_State *lua) {
	const auto message = lua_tostring(lua, 1);
	luaL_traceback(lua, lua, message ? message : "unknown error", 1);
	return 1;
}

void CheckTime(lua_State *lua, lua_Debug *) {
	Get(lua)->checkTime(lua);
}

void OpenLibraries(lua_State *lua) {
	luaL_requiref(lua, LUA_GNAME, luaopen_base, 1);
	luaL_requiref(lua, LUA_COLIBNAME, luaopen_coroutine, 1);
	luaL_requiref(lua, LUA_TABLIBNAME, luaopen_table, 1);
	luaL_requiref(lua, LUA_STRLIBNAME, luaopen_string, 1);
	luaL_requiref(lua, LUA_MATHLIBNAME, luaopen_math, 1);
	luaL_requiref(lua, LUA_UTF8LIBNAME, luaopen_utf8, 1);
	lua_settop(lua, 0);

	// Files and bytecode could be used to leave the sandbox.
	for (const auto name : { "dofile", "loadfile", "load" }) {
		lua_pushnil(lua);
		lua_setglobal(lua, name);
	}
	lua_getglobal(lua, LUA_STRLIBNAME);
	lua_pushnil(lua);
	lua_setfield(lua, -2, "dump");
	lua_settop(lua, 0);
}

int LoadPrelude(lua_State *lua) {
	OpenLibraries(lua);
	const auto status = luaL_loadbufferx(
		lua,
		kPrelude,
		sizeof(kPrelude) - 1,
		"=api",
		"t");
	if (status != LUA_OK) {
		return lua_error(lua);
	}
	luaL_newlib(lua, kHostFunctions);
	lua_call(lua, 1, 2);
	return 2; // tg, api.
}

Script::Script(const QString &id, const QByteArray &code)
: _info(ParseHeader(id, code))
, _code(code)
, _saveTimer([=] { save(); }) {
	load();
}

Script::~Script() {
	stop();
	if (_saveTimer.isActive()) {
		save();
	}
}

Info Script::info() const {
	auto result = _info;
	result.enabled = running();
	for (auto &entry : result.fields) {
		entry.value = field(entry.key);
	}
	return result;
}

void Script::start() {
	stop();
	_info.error = QString();
	_errors = 0;

	_lua = lua_newstate(Allocate, &_memory);
	if (!_lua) {
		_info.error = u"not enough memory"_q;
		return;
	}
	*static_cast<Script**>(lua_getextraspace(_lua)) = this;
	lua_sethook(
		_lua,
		CheckTime,
		LUA_MASKCOUNT,
		kInstructionsBetweenChecks);

	lua_pushcfunction(_lua, LoadPrelude);
	if (!invoke(0, 2, kStartTimeLimit)) {
		stop();
		return;
	}
	_api = luaL_ref(_lua, LUA_REGISTRYINDEX);
	lua_setglobal(_lua, "tg");

	const auto name = '=' + _info.id.toUtf8();
	if (luaL_loadbufferx(
			_lua,
			_code.constData(),
			std::size_t(_code.size()),
			name.constData(),
			"t") != LUA_OK) {
		failed(QString::fromUtf8(lua_tostring(_lua, -1)));
		stop();
		return;
	}
	if (!invoke(0, 0, kStartTimeLimit)
		|| !prepare("start")
		|| !invoke(0, 0, kStartTimeLimit)) {
		stop();
		return;
	}
	if (prepare("commands") && invoke(0, 1)) {
		_info.commands = QStringList();
		const auto count = int(lua_rawlen(_lua, -1));
		for (auto i = 1; i <= count; ++i) {
			lua_rawgeti(_lua, -1, i);
			if (const auto text = lua_tostring(_lua, -1)) {
				_info.commands.push_back(QString::fromUtf8(text));
			}
			lua_pop(_lua, 1);
		}
		lua_pop(_lua, 1);
	}
}

void Script::stop() {
	invalidate_weak_ptrs(this);
	_timers.clear();
	_network = nullptr;
	_requests = 0;
	_api = LUA_NOREF;
	if (const auto lua = base::take(_lua)) {
		lua_close(lua);
	}
	_memory = Memory();
	_busy = false;
}

bool Script::prepare(const char *method) {
	if (!_lua || _busy || _api == LUA_NOREF) {
		return false;
	}
	lua_rawgeti(_lua, LUA_REGISTRYINDEX, _api);
	lua_getfield(_lua, -1, method);
	lua_remove(_lua, -2);
	return true;
}

// The function and its arguments are on the top of the stack.
bool Script::invoke(int arguments, int results, crl::time limit) {
	const auto base = lua_gettop(_lua) - arguments;
	lua_pushcfunction(_lua, Traceback);
	lua_insert(_lua, base);
	_busy = true;
	_deadline = crl::now() + limit;
	_memory.limited = true;
	const auto status = lua_pcall(_lua, arguments, results, base);
	_memory.limited = false;
	_busy = false;
	lua_remove(_lua, base);
	if (status == LUA_OK) {
		return true;
	}
	const auto error = lua_tostring(_lua, -1);
	failed(error ? QString::fromUtf8(error) : u"unknown error"_q);
	lua_pop(_lua, 1);
	return false;
}

void Script::checkTime(lua_State *lua) const {
	if (crl::now() > _deadline) {
		luaL_error(lua, "the plugin works for too long");
	}
}

void Script::failed(const QString &error) {
	_info.error = error;
	LOG(("Plugin %1 Error: %2").arg(_info.id, error));
	if (!_errors++) {
		ShowText(_info.name + u": "_q + error.section('\n', 0, 0));
	}
	if (_errors == 1 || _errors == kErrorsLimit) {
		crl::on_main(this, [=] {
			if (_errors >= kErrorsLimit) {
				stop();
			}
			if (Instance) {
				Instance->changed();
			}
		});
	}
}

void Script::messageAdded(not_null<HistoryItem*> item) {
	if (prepare("message")) {
		PushItem(_lua, item);
		[[maybe_unused]] const auto good = invoke(1, 0);
	}
}

bool Script::filterOutgoing(Api::MessageToSend &message) {
	if (!prepare("send")) {
		return true;
	}
	const auto peer = message.action.history->peer;
	const auto replyTo = message.action.replyTo.messageId;
	lua_createtable(_lua, 0, 5);
	SetText(_lua, "text", message.textWithTags.text);
	SetInteger(_lua, "chat_id", int64(peer->id.value));
	SetText(_lua, "chat_title", peer->name());
	SetText(_lua, "chat_type", PeerType(peer));
	SetInteger(_lua, "reply_to_id", replyTo.msg.bare);
	if (!invoke(1, 1)) {
		return true;
	}
	auto result = true;
	if (lua_type(_lua, -1) == LUA_TBOOLEAN) {
		result = (lua_toboolean(_lua, -1) != 0);
	} else if (lua_type(_lua, -1) == LUA_TSTRING) {
		message.textWithTags = TextWithTags{ ToString(_lua, -1) };
	}
	lua_pop(_lua, 1);
	return result;
}

void Script::fillMenu(
		not_null<Ui::PopupMenu*> menu,
		not_null<HistoryItem*> item) {
	if (!prepare("menu")) {
		return;
	}
	PushItem(_lua, item);
	if (!invoke(1, 1)) {
		return;
	}
	const auto itemId = item->fullId();
	const auto session = &item->history()->session();
	const auto count = int(lua_rawlen(_lua, -1));
	for (auto i = 1; i <= count; ++i) {
		lua_rawgeti(_lua, -1, i);
		if (lua_type(_lua, -1) == LUA_TSTRING) {
			const auto run = crl::guard(this, [=] {
				const auto item = (CurrentSession() == session)
					? session->data().message(itemId)
					: nullptr;
				if (item && prepare("menu_run")) {
					lua_pushinteger(_lua, i);
					PushItem(_lua, item);
					[[maybe_unused]] const auto good = invoke(2, 0);
				}
			});
			menu->addAction(
				ToString(_lua, -1),
				run,
				&st::menuIconCustomize);
		}
		lua_pop(_lua, 1);
	}
	lua_pop(_lua, 1);
}

QString Script::send(PeerId peerId, const QString &text, MsgId to) {
	const auto session = CurrentSession();
	const auto peer = session ? session->data().peerLoaded(peerId) : nullptr;
	if (!peer) {
		return u"chat not found"_q;
	} else if (text.trimmed().isEmpty()) {
		return u"the text is empty"_q;
	}
	const auto now = crl::now();
	while (!_sends.empty() && _sends.front() + kSendsPeriod <= now) {
		_sends.pop_front();
	}
	if (int(_sends.size()) >= kSendsLimit) {
		return u"too many messages, wait a minute"_q;
	}
	_sends.push_back(now);

	// Not right now: the chat should not change while Lua code is running.
	crl::on_main(session, [=] {
		const auto history = peer->owner().history(peer);
		auto message = Api::MessageToSend(Api::SendAction(history));
		message.action.clearDraft = false;
		if (to) {
			message.action.replyTo.messageId = FullMsgId(peer->id, to);
		}
		message.textWithTags = TextWithTags{ text };
		SendingFromPlugin = true;
		const auto guard = gsl::finally([] { SendingFromPlugin = false; });
		peer->session().api().sendMessage(std::move(message));
	});
	return QString();
}

QString Script::remove(FullMsgId itemId, bool forEveryone) {
	const auto session = CurrentSession();
	const auto item = session ? session->data().message(itemId) : nullptr;
	if (!item) {
		return u"message not found"_q;
	} else if (!item->out() || !item->canDelete()) {
		return u"only own messages can be deleted"_q;
	}
	const auto revoke = forEveryone
		&& item->canDeleteForEveryone(base::unixtime::now());
	crl::on_main(session, [=] {
		session->data().histories().deleteMessages(
			MessageIdsList{ itemId },
			revoke);
	});
	return QString();
}

QString Script::http(
		int id,
		const QUrl &url,
		const QByteArray &method,
		const QByteArray &body,
		const QJsonObject &headers) {
	const auto host = url.host().toLower();
	const auto approved = _data.value(u"hosts"_q).toArray();
	if (url.scheme().toLower() != u"https"_q) {
		return u"only https"_q;
	} else if (!_info.hosts.contains(host)) {
		return u"add \"-- @host %1\" to the plugin header"_q.arg(host);
	} else if (!approved.contains(QJsonValue(host))) {
		return u"%1 is not approved, turn the plugin off and on"_q.arg(host);
	} else if (_requests >= kHttpRequestsLimit) {
		return u"too many requests at once"_q;
	}
	if (!_network) {
		_network = std::make_unique<QNetworkAccessManager>();
	}
	auto request = QNetworkRequest(url);
	request.setTransferTimeout(kHttpTimeout);
	// A redirect could lead to a host that was not approved.
	request.setAttribute(
		QNetworkRequest::RedirectPolicyAttribute,
		QNetworkRequest::ManualRedirectPolicy);
	request.setAttribute(
		QNetworkRequest::CookieLoadControlAttribute,
		QNetworkRequest::Manual);
	request.setAttribute(
		QNetworkRequest::CookieSaveControlAttribute,
		QNetworkRequest::Manual);
	request.setHeader(QNetworkRequest::UserAgentHeader, u"Mozilla/5.0"_q);
	for (auto i = headers.constBegin(); i != headers.constEnd(); ++i) {
		request.setRawHeader(
			i.key().toLatin1(),
			i.value().toString().toUtf8());
	}
	++_requests;
	const auto reply = _network->sendCustomRequest(request, method, body);
	const auto network = _network.get();
	QObject::connect(reply, &QNetworkReply::downloadProgress, network, [=](
			qint64 ready,
			qint64 total) {
		if (std::max(ready, total) > kHttpSizeLimit) {
			reply->abort();
		}
	});
	// The manager is destroyed in stop(), together with its replies.
	QObject::connect(reply, &QNetworkReply::finished, network, [=] {
		httpDone(id, reply);
	});
	return QString();
}

void Script::httpDone(int id, not_null<QNetworkReply*> reply) {
	--_requests;
	reply->deleteLater();
	const auto status = reply->attribute(
		QNetworkRequest::HttpStatusCodeAttribute).toInt();
	const auto body = reply->isOpen() ? reply->readAll() : QByteArray();
	const auto error = (reply->error() == QNetworkReply::NoError)
		? QString()
		: reply->errorString();
	if (prepare("http")) {
		lua_pushinteger(_lua, id);
		lua_pushinteger(_lua, status);
		lua_pushlstring(_lua, body.constData(), std::size_t(body.size()));
		if (error.isEmpty()) {
			lua_pushnil(_lua);
		} else {
			Push(_lua, error);
		}
		[[maybe_unused]] const auto good = invoke(4, 0);
	}
}

bool Script::addTimer(int id, crl::time delay, bool again) {
	if (int(_timers.size()) >= kTimersLimit) {
		return false;
	}
	const auto timer = _timers.emplace(
		id,
		std::make_unique<base::Timer>([=] { timerFired(id, again); })
	).first->second.get();
	if (again) {
		timer->callEach(delay);
	} else {
		timer->callOnce(delay);
	}
	return true;
}

void Script::cancelTimer(int id) {
	const auto i = _timers.find(id);
	if (i != end(_timers)) {
		// Can be called from this very timer, so it is destroyed later.
		i->second->cancel();
		crl::on_main(this, [=] { _timers.remove(id); });
	}
}

void Script::timerFired(int id, bool again) {
	if (!again) {
		cancelTimer(id);
	}
	if (prepare("timer")) {
		lua_pushinteger(_lua, id);
		[[maybe_unused]] const auto good = invoke(1, 0);
	}
}

QJsonValue Script::stored(const QString &key) const {
	const auto value = _data.value(u"store"_q).toObject().value(key);
	return value.isUndefined() ? QJsonValue() : value;
}

void Script::store(const QString &key, const QJsonValue &value) {
	auto store = _data.value(u"store"_q).toObject();
	if (value.isNull() || value.isUndefined()) {
		store.remove(key);
	} else {
		store.insert(key, value);
	}
	_data.insert(u"store"_q, store);
	_saveTimer.callOnce(kSaveDelay);
}

QJsonValue Script::field(const QString &key) const {
	const auto saved = _data.value(u"settings"_q).toObject().value(key);
	if (!saved.isUndefined()) {
		return saved;
	}
	for (const auto &entry : _info.fields) {
		if (entry.key == key) {
			return entry.value;
		}
	}
	return QJsonValue();
}

void Script::setField(const QString &key, const QJsonValue &value) {
	auto settings = _data.value(u"settings"_q).toObject();
	settings.insert(key, value);
	_data.insert(u"settings"_q, settings);
	_saveTimer.callOnce(kSaveDelay);
}

void Script::approveHosts() {
	_data.insert(u"hosts"_q, QJsonArray::fromStringList(_info.hosts));
	_saveTimer.callOnce(kSaveDelay);
}

void Script::load() {
	_data = QJsonDocument::fromJson(
		ReadFile(DataFolder() + _info.id + u".json"_q)).object();
}

void Script::save() {
	_saveTimer.cancel();
	QDir().mkpath(DataFolder());
	auto file = QSaveFile(DataFolder() + _info.id + u".json"_q);
	if (file.open(QIODevice::WriteOnly)) {
		file.write(QJsonDocument(_data).toJson());
		file.commit();
	}
}

// All the plugins.

Manager::Manager() {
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
}

Manager::~Manager() = default;

void Manager::reload() {
	static const auto good = QRegularExpression(u"^[\\w-]+$"_q);

	_scripts.clear();
	const auto enabled = EnabledIds();
	const auto files = QDir(Folder()).entryInfoList(
		{ u"*.lua"_q },
		QDir::Files,
		QDir::Name);
	for (const auto &file : files) {
		const auto id = file.completeBaseName();
		const auto code = ReadFile(file.absoluteFilePath());
		if (!good.match(id).hasMatch() || code.isEmpty()) {
			LOG(("Plugin Error: Skipping '%1'.").arg(file.fileName()));
			continue;
		}
		_scripts.push_back(std::make_unique<Script>(id, code));
		if (enabled.contains(id)) {
			_scripts.back()->start();
		}
	}
	changed();
}

void Manager::watch(Main::Session *session) {
	_sessionLifetime.destroy();
	if (!session) {
		return;
	}
	session->data().newItemAdded(
	) | rpl::on_next([=](not_null<HistoryItem*> item) {
		const auto running = [](const std::unique_ptr<Script> &script) {
			return script->running();
		};
		if (ranges::none_of(_scripts, running)) {
			return;
		}
		// Not right now: the message is still being added to the chat.
		const auto itemId = item->fullId();
		crl::on_main(session, crl::guard(this, [=] {
			for (auto i = 0; i < int(_scripts.size()); ++i) {
				if (const auto item = session->data().message(itemId)) {
					_scripts[i]->messageAdded(item);
				}
			}
		}));
	}, _sessionLifetime);
}

Script *Manager::find(const QString &id) const {
	const auto i = ranges::find(
		_scripts,
		id,
		[](const std::unique_ptr<Script> &script) { return script->id(); });
	return (i != end(_scripts)) ? i->get() : nullptr;
}

void Manager::setEnabled(const QString &id, bool enabled) {
	SaveEnabled(id, enabled);
	if (const auto script = find(id)) {
		if (enabled) {
			script->approveHosts();
			script->start();
		} else {
			script->stop();
		}
	}
	changed();
}

void Manager::setField(
		const QString &id,
		const QString &key,
		const QJsonValue &value) {
	if (const auto script = find(id)) {
		script->setField(key, value);
	}
}

std::vector<Info> Manager::list() const {
	auto result = std::vector<Info>();
	result.reserve(_scripts.size());
	for (const auto &script : _scripts) {
		result.push_back(script->info());
	}
	return result;
}

bool Manager::filterOutgoing(Api::MessageToSend &message) {
	if (message.textWithTags.text.isEmpty()) {
		return true;
	}
	for (const auto &script : _scripts) {
		if (!script->filterOutgoing(message)) {
			return false;
		}
	}
	return true;
}

void Manager::fillMenu(
		not_null<Ui::PopupMenu*> menu,
		not_null<HistoryItem*> item) {
	for (const auto &script : _scripts) {
		script->fillMenu(menu, item);
	}
}

} // namespace

void Start() {
	if (!Instance) {
		Instance = std::make_unique<Manager>();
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

void SetField(
		const QString &id,
		const QString &key,
		const QJsonValue &value) {
	if (Instance) {
		Instance->setField(id, key, value);
	}
}

bool FilterOutgoing(Api::MessageToSend &message) {
	return !Instance
		|| SendingFromPlugin
		|| Instance->filterOutgoing(message);
}

void FillMessageMenu(not_null<Ui::PopupMenu*> menu, HistoryItem *item) {
	if (Instance && item) {
		Instance->fillMenu(menu, item);
	}
}

} // namespace Veil::Plugins
