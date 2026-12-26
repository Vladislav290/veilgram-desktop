/*
This file is part of Veilgram,
an unofficial fork of FAgram Desktop.

For license and copyright information please follow this link:
https://github.com/fagramdesktop/fadesktop/blob/dev/LEGAL
*/
#pragma once

#include "base/basic_types.h"

#include <QtCore/QString>

namespace Veil {

enum class LinkMode {
	Open = 0,
	Ask = 1,
	Block = 2,
};

// Telegram's own hosts and the ones added by the user in the settings.
[[nodiscard]] bool IsAllowedUrl(const QString &url);
void AllowHost(const QString &url);

// Things that connect to somebody else's server and show it the IP address.
[[nodiscard]] bool BlocksMedia(const QString &url);
[[nodiscard]] bool BlocksWebApp(const QString &url);
[[nodiscard]] bool BlocksEmbed(const QString &url);
[[nodiscard]] bool BlocksMaps();
[[nodiscard]] bool BlocksTranslators();
[[nodiscard]] bool BlocksFallbackConfig();
[[nodiscard]] bool BlocksLink(const QString &url);
[[nodiscard]] bool RelayCallsOnly();
[[nodiscard]] bool FreshWebStorage();

void ShowBlocked(const QString &url);

// The next link was already confirmed in Telegram's own box.
void AllowNextLink();
void OpenLink(const QString &url, Fn<void()> open);

// Applies the sizes from the settings. Call once, after the styles start.
void ApplyLook();

} // namespace Veil
