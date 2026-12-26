/*
This file is part of Veilgram,
an unofficial fork of FAgram Desktop.

For license and copyright information please follow this link:
https://github.com/fagramdesktop/fadesktop/blob/dev/LEGAL
*/
#pragma once

#include "fa/settings/fa_settings.h"

namespace MG {

[[nodiscard]] inline const FASettings::FASettings &Options() {
	return FASettings::FASettings::getInstance();
}

[[nodiscard]] inline bool GhostRead() {
	return Options().ghostRead();
}

[[nodiscard]] inline bool GhostOnline() {
	return Options().ghostOnline();
}

[[nodiscard]] inline bool GhostTyping() {
	return Options().ghostTyping();
}

[[nodiscard]] inline bool GhostStories() {
	return Options().ghostStories();
}

[[nodiscard]] inline bool BlockTelemetry() {
	return Options().blockTelemetry();
}

[[nodiscard]] inline bool AllowLookupBot() {
	return false;
}

} // namespace MG
