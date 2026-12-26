/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#include "fa/veil/veil.h"

#include "core/application.h"
#include "fa/settings/fa_settings.h"
#include "fa/veil/veil_crypt.h"
#include "fa/veil/veil_tor.h"
#include "fa_lang_auto.h"
#include "lang/lang_keys.h"
#include "ui/boxes/confirm_box.h"
#include "ui/layers/generic_box.h"
#include "ui/toast/toast.h"
#include "window/window_controller.h"

#include <QtCore/QRegularExpression>
#include <QtCore/QUrl>

namespace Veil {
namespace {

constexpr auto kNextLinkTimeout = crl::time(2000);
constexpr auto kShownUrlLimit = 200;

crl::time NextLinkAllowedTill = 0;

[[nodiscard]] const FASettings::FASettings &Options() {
	return FASettings::FASettings::getInstance();
}

[[nodiscard]] QUrl ParseUrl(const QString &url) {
	const auto parsed = QUrl(url);
	return parsed.scheme().isEmpty() ? QUrl::fromUserInput(url) : parsed;
}

[[nodiscard]] QString HostFromUrl(const QString &url) {
	auto result = ParseUrl(url).host().toLower();
	while (result.endsWith('.')) {
		result.chop(1);
	}
	return result;
}

[[nodiscard]] bool HostInDomain(const QString &host, const QString &domain) {
	return !domain.isEmpty()
		&& (host == domain || host.endsWith('.' + domain));
}

[[nodiscard]] QStringList UserDomains() {
	static const auto separator = QRegularExpression(u"[\\s,;]+"_q);
	auto result = QStringList();
	const auto list = Options().allowedDomains().split(
		separator,
		Qt::SkipEmptyParts);
	for (const auto &entry : list) {
		const auto host = HostFromUrl(entry);
		if (!host.isEmpty()) {
			result.push_back(host);
		}
	}
	return result;
}

[[nodiscard]] QString HostForMessage(const QString &url) {
	const auto host = HostFromUrl(url);
	return host.isEmpty() ? url.left(kShownUrlLimit) : host;
}

[[nodiscard]] LinkMode CurrentLinkMode() {
	return static_cast<LinkMode>(Options().linkMode());
}

} // namespace

bool IsAllowedUrl(const QString &url) {
	const auto scheme = ParseUrl(url).scheme().toLower();
	if (scheme != u"http"_q && scheme != u"https"_q) {
		return true;
	}
	const auto host = HostFromUrl(url);
	if (host.isEmpty()) {
		return false;
	}
	const auto official = {
		u"telegram.org"_q,
		u"telegram.me"_q,
		u"telegram.dog"_q,
		u"t.me"_q,
		u"telegra.ph"_q,
		u"te.legra.ph"_q,
		u"graph.org"_q,
		u"telesco.pe"_q,
		u"fragment.com"_q,
		u"cdn-telegram.org"_q,
		u"tdesktop.com"_q,
	};
	for (const auto &domain : official) {
		if (HostInDomain(host, domain)) {
			return true;
		}
	}
	for (const auto &domain : UserDomains()) {
		if (HostInDomain(host, domain)) {
			return true;
		}
	}
	return false;
}

void AllowHost(const QString &url) {
	const auto host = HostFromUrl(url);
	if (host.isEmpty() || IsAllowedUrl(url)) {
		return;
	}
	const auto was = Options().allowedDomains().trimmed();
	FASettings::FASettings::getInstance().setAllowedDomains(
		was.isEmpty() ? host : (was + u", "_q + host));
}

bool BlocksMedia(const QString &url) {
	// These are loaded by Qt through the same proxy, so Tor is not a reason.
	return Options().blockMedia() && !IsAllowedUrl(url);
}

bool BlocksWebApp(const QString &url) {
	// The web view does not use the proxy of the app and would go around Tor.
	return Tor::Enabled() || (Options().blockWebApps() && !IsAllowedUrl(url));
}

bool BlocksEmbed(const QString &url) {
	return Tor::Enabled()
		|| (Options().blockEmbeds()
			&& (url.isEmpty() || !IsAllowedUrl(url)));
}

bool BlocksMaps() {
	return Tor::Enabled() || Options().blockEmbeds();
}

bool BlocksTranslators() {
	// Opened text of an encrypted chat must not reach a translator.
	return Options().blockTranslators() || Crypt::HasAny();
}

bool BlocksFallbackConfig() {
	return Tor::Enabled() || Options().blockFallbackConfig();
}

bool BlocksLink(const QString &url) {
	return (CurrentLinkMode() == LinkMode::Block) && !IsAllowedUrl(url);
}

bool RelayCallsOnly() {
	return Options().relayCalls();
}

bool FreshWebStorage() {
	return Options().freshWebStorage();
}

void ShowBlocked(const QString &url) {
	const auto text = fatr::veil_blocked(fatr::now).arg(HostForMessage(url));
	crl::on_main([=] {
		if (const auto window = Core::App().activeWindow()) {
			window->showToast(text);
		} else {
			Ui::Toast::Show(text);
		}
	});
}

void AllowNextLink() {
	NextLinkAllowedTill = crl::now() + kNextLinkTimeout;
}

void OpenLink(const QString &url, Fn<void()> open) {
	const auto confirmed = (crl::now()
		< std::exchange(NextLinkAllowedTill, crl::time(0)));
	const auto mode = CurrentLinkMode();
	if (mode == LinkMode::Open || IsAllowedUrl(url)) {
		open();
		return;
	} else if (mode == LinkMode::Block) {
		ShowBlocked(url);
		return;
	} else if (confirmed) {
		open();
		return;
	}
	crl::on_main([=] {
		const auto window = Core::App().activeWindow();
		if (!window || Core::App().passcodeLocked()) {
			ShowBlocked(url);
			return;
		}
		const auto text = url.left(kShownUrlLimit)
			+ u"\n\n"_q
			+ fatr::veil_link_ask(fatr::now);
		window->show(Box([=](not_null<Ui::GenericBox*> box) {
			Ui::ConfirmBox(box, {
				.text = text,
				.confirmed = [=](Fn<void()> close) {
					close();
					open();
				},
				.confirmText = tr::lng_open_link(),
			});
			box->addLeftButton(fatr::veil_link_always(), [=] {
				AllowHost(url);
				box->closeBox();
				open();
			});
		}));
		window->activate();
	});
}

} // namespace Veil
