/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#pragma once

// Invented chats without any network, for screenshots and for checking the
// look. Works only with the VEILGRAM_DEMO environment variable and an empty
// data folder: windows, mac or material, "-dark" can be added.
namespace Veil::Demo {

void Prepare();
void Start();

} // namespace Veil::Demo