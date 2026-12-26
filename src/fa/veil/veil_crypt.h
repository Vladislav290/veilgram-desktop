/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#pragma once

#include "base/basic_types.h"
#include "ui/text/text_entity.h"

#include <QtCore/QByteArray>
#include <QtCore/QString>

class HistoryItem;
class PeerData;

namespace Api {
struct MessageToSend;
} // namespace Api

namespace Window {
class SessionController;
} // namespace Window

// End-to-end encrypted text inside of ordinary chats. Both sides enter the
// same phrase, Telegram stores and delivers only the sealed text.
//
// phrase --scrypt(salt = the ids of the chat)--> 32 byte chat key
// chat key --HMAC-SHA256(random 16 bytes)--> AES-256-GCM key and nonce
//
// See docs/ENCRYPTION.md for the format and for what it does not protect.
namespace Veil::Crypt {

[[nodiscard]] bool Enabled(not_null<PeerData*> peer);
[[nodiscard]] bool HasAny();

// Empty phrase turns the encryption off.
void SetPhrase(not_null<PeerData*> peer, const QString &phrase);
[[nodiscard]] QString Fingerprint(not_null<PeerData*> peer);
[[nodiscard]] QString RandomPhrase();

// True if the message was sealed and sent in parts by itself.
[[nodiscard]] bool SendSealed(Api::MessageToSend &message);
[[nodiscard]] TextWithEntities SealEdit(
	not_null<HistoryItem*> item,
	const TextWithEntities &text);
[[nodiscard]] TextWithEntities Open(
	not_null<HistoryItem*> item,
	TextWithEntities text);
[[nodiscard]] bool IsSealed(const QString &text);

// Media would go to Telegram as it is, so it is refused with a message.
[[nodiscard]] bool RefusesMedia(not_null<PeerData*> peer);

void ShowBox(
	not_null<Window::SessionController*> controller,
	not_null<PeerData*> peer);

// The part without the app around it.
namespace Core {

[[nodiscard]] QByteArray DeriveKey(const QString &phrase, const QByteArray &salt);
[[nodiscard]] QString Seal(const QByteArray &key, const QByteArray &data);
[[nodiscard]] std::optional<QByteArray> Unseal(
	const QByteArray &key,
	const QString &text);
[[nodiscard]] bool SelfTest();

} // namespace Core
} // namespace Veil::Crypt