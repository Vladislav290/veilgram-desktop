/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#pragma once

#include "base/basic_types.h"

namespace Settings {
class AbstractSection;
} // namespace Settings

namespace Veil {

// In the Material style every page of the settings, not only ours, is made of
// cards: the rows keep their places, the page paints cards behind them.
void StartCards();
void SetupSectionCards(not_null<Settings::AbstractSection*> section);

} // namespace Veil
