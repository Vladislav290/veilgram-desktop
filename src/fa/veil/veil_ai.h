/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#pragma once

#include "base/basic_types.h"

#include <QtCore/QString>

class PeerData;

namespace Main {
class Session;
} // namespace Main

namespace Window {
class SessionController;
} // namespace Window

// An assistant that works in the chats through any model with the
// chat/completions API and function calls: Gemini, OpenAI, Claude,
// OpenRouter, a local Ollama and so on. The user brings the key.
namespace Veil::Ai {

struct Provider {
	const char *name = nullptr;
	const char *url = nullptr;
};
[[nodiscard]] const std::vector<Provider> &Providers();

struct Account {
	QString url;
	QString key;
	QString model;

	[[nodiscard]] bool ready() const {
		return !url.isEmpty() && !model.isEmpty();
	}
};
// Kept with the other data of the account, encrypted with the local key.
[[nodiscard]] Account Load(not_null<Main::Session*> session);
void Save(not_null<Main::Session*> session, const Account &account);

void RequestModels(
	not_null<Main::Session*> session,
	const Account &account,
	Fn<void(QStringList models, QString error)> done);

void Show(
	not_null<Window::SessionController*> controller,
	PeerData *peer = nullptr);

} // namespace Veil::Ai