/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#include "fa/veil/veil_demo.h"

#include "base/call_delayed.h"
#include "base/unixtime.h"
#include "core/application.h"
#include "core/core_settings.h"
#include "data/data_session.h"
#include "data/data_user.h"
#include "dialogs/dialogs_main_list.h"
#include "fa/veil/veil_crypt.h"
#include "fa/veil/veil_look.h"
#include "fa/veil/veil_pages.h"
#include "history/history.h"
#include "history/history_item.h"
#include "main/main_account.h"
#include "main/main_domain.h"
#include "main/main_session.h"
#include "main/main_session_settings.h"
#include "settings/sections/settings_chat.h"
#include "settings/sections/settings_notifications.h"
#include "mtproto/mtproto_proxy_data.h"
#include "window/themes/window_theme.h"
#include "window/window_controller.h"
#include "window/window_session_controller.h"
#include "logs.h"

namespace Veil::Demo {
namespace {

[[nodiscard]] QString Mode() {
	static const auto Result = qEnvironmentVariable("VEILGRAM_DEMO");
	return Result;
}

[[nodiscard]] MTPUser MakeUser(uint64 id, const QString &name, bool self) {
	using Flag = MTPDuser::Flag;
	return MTP_user(
		MTP_flags(Flag::f_first_name
			| Flag::f_status
			| (self ? Flag::f_self : Flag::f_access_hash)),
		MTP_long(id),
		MTP_long(1), // access_hash
		MTP_string(name),
		MTPstring(), // last_name
		MTPstring(), // username
		MTPstring(), // phone
		MTPUserProfilePhoto(),
		MTP_userStatusOnline(MTP_int(base::unixtime::now() + 86400)),
		MTPint(), // bot_info_version
		MTPVector<MTPRestrictionReason>(),
		MTPstring(), // bot_inline_placeholder
		MTPstring(), // lang_code
		MTPEmojiStatus(),
		MTPVector<MTPUsername>(),
		MTPRecentStory(),
		MTPPeerColor(), // color
		MTPPeerColor(), // profile_color
		MTPint(), // bot_active_users
		MTPlong(), // bot_verification_icon
		MTPlong(), // send_paid_messages_stars
		MTPlong()); // linked_community_id
}

struct Line {
	bool out = false;
	const char *text = nullptr;
};

not_null<History*> AddChat(
		not_null<Main::Session*> session,
		uint64 id,
		const QString &name,
		int minutesAgo,
		std::vector<Line> lines) {
	const auto user = session->data().processUser(MakeUser(id, name, false));
	const auto history = session->data().history(user);
	history->clearFolder();
	auto date = base::unixtime::now() - minutesAgo * 60;
	for (const auto &line : lines) {
		history->addNewLocalMessage({
			.id = session->data().nextLocalMessageId(),
			.flags = MessageFlag::HasFromId
				| (line.out ? MessageFlag::Outgoing : MessageFlag()),
			.from = line.out ? session->userPeerId() : user->id,
			.date = date++,
		}, TextWithEntities{
			QString::fromUtf8(line.text),
		}, MTP_messageMediaEmpty());
	}
	history->updateChatListExistence();
	return history;
}

void Fill(not_null<Main::Session*> session) {
	session->data().chatsList()->setLoaded();
	AddChat(session, 1007, u"Olga"_q, 2900, {
		{ false, "Photos from the lake are in the album" },
	});
	AddChat(session, 1006, u"Pavel Orlov"_q, 1500, {
		{ true, "Sent you the contract" },
		{ false, "Got it, thanks" },
	});
	AddChat(session, 1005, u"Nina"_q, 300, {
		{ false, "Can you bring the charger?" },
	});
	AddChat(session, 1004, u"Timur"_q, 95, {
		{ true, "The new build is much faster" },
		{ false, "Told you" },
	});
	AddChat(session, 1003, u"Marta Weiss"_q, 40, {
		{ false, "Meeting moved to 15:30" },
	});
	const auto main = AddChat(session, 1002, u"Kira Volkova"_q, 12, {
		{ false, "Hi! Did you try the new version?" },
		{ true, "Yes, moved to it yesterday" },
		{ false, "And how is Tor in it?" },
		{ true, "One switch in the settings. It connected in ten seconds, "
			"bridges are there too if your provider blocks it" },
		{ false, "Nice. Let's turn on encryption for this chat then" },
		{ true, "Done, the phrase is the one we agreed on. "
			"The code should be the same on both sides" },
		{ false, "It is. See you at seven!" },
	});
	crl::on_main(session, [=] {
		const auto window = Core::App().activeWindow();
		const auto controller = window ? window->sessionController() : nullptr;
		if (!controller) {
			return;
		}
		controller->showPeerHistory(main->peer);
		if (Mode().contains(u"settings"_q)) {
			base::call_delayed(1500, controller, [=] {
				controller->showSettings(Mode().contains(u"chat"_q)
					? Settings::ChatId()
					: Mode().contains(u"notify"_q)
					? Settings::NotificationsId()
					: Mode().contains(u"devices"_q)
					? Settings::VeilTor::Id()
					: Settings::VeilLook::Id());
			});
		}
	});
}

} // namespace

void Prepare() {
	if (Mode().isEmpty()) {
		return;
	}
	LOG(("Demo: encryption test %1").arg(
		Crypt::Core::SelfTest() ? u"passed"_q : u"FAILED"_q));

	// A port where nobody listens: invented accounts never go online.
	auto nowhere = MTP::ProxyData();
	nowhere.type = MTP::ProxyData::Type::Socks5;
	nowhere.host = u"127.0.0.1"_q;
	nowhere.port = 9;
	Core::App().setCurrentProxy(
		nowhere,
		MTP::ProxyData::Settings::Enabled);
	Core::App().settings().setSystemDarkModeEnabled(false);
}

void Start() {
	if (Mode().isEmpty()) {
		return;
	}
	const auto dark = Mode().contains(u"dark"_q);
	if (Window::Theme::IsNightMode() != dark) {
		Window::Theme::ToggleNightMode();
		Window::Theme::KeepApplied();
	}
	auto &domain = Core::App().domain();
	if (!domain.started() || domain.active().sessionExists()) {
		return;
	}
	const auto account = &domain.active();
	crl::on_main(account, [=] {
		account->createSession(MakeUser(1001, u"Vladislav"_q, true));
		Fill(&account->session());
	});
}

} // namespace Veil::Demo