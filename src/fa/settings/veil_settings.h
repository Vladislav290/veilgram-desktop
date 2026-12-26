/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#pragma once

#include "fa/settings/fa_settings.h"
#include "fa/veil/veil_plugins.h"

namespace MG {

[[nodiscard]] inline const FASettings::FASettings &Options() {
	return FASettings::FASettings::getInstance();
}

[[nodiscard]] inline bool GhostRead() {
	return Options().ghostRead()
		|| Veil::Plugins::Cancels(u"TL_messages_readHistory"_q);
}

[[nodiscard]] inline bool GhostOnline() {
	return Options().ghostOnline()
		|| Veil::Plugins::Cancels(u"TL_account_updateStatus"_q);
}

[[nodiscard]] inline bool GhostTyping() {
	return Options().ghostTyping()
		|| Veil::Plugins::Cancels(u"TL_messages_setTyping"_q);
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
