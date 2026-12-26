/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#pragma once

#include "ui/text/text_entity.h"

namespace Veil {

// Keeps all the windows out of screenshots, recordings and screen sharing.
void StartCaptureGuard(rpl::lifetime &lifetime);

// Covers a message with a spoiler if it has one of the muted words.
[[nodiscard]] TextWithEntities CoverMutedWords(TextWithEntities text);

} // namespace Veil
