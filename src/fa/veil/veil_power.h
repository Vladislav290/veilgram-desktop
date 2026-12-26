/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#pragma once

#include "base/basic_types.h"

#include <QtCore/QVector>
#include <tl/tl_basic_types.h>

class HistoryItem;
class PeerData;

namespace Veil {

enum class Energy {
	Off = 0,
	Partial = 1, // No decorative animations, the interface stays smooth.
	Full = 2, // No animations at all, no CPU boost in the background.
};
[[nodiscard]] Energy CurrentEnergy();

// Asks Windows to run the app in the efficiency mode while it is not used.
void StartEnergy(rpl::producer<bool> deactivated, rpl::lifetime &lifetime);

// Transfers. Read once per launch: a change needs a restart.
[[nodiscard]] int DownloadStartSessions();
[[nodiscard]] int DownloadStartParts();
[[nodiscard]] crl::time UploadInterval();

// False if a short animation may hold back the network for a moment.
[[nodiscard]] bool InstantNetwork();

// Marks a message deleted by the other side instead of removing it.
[[nodiscard]] bool KeepsDeleted(not_null<HistoryItem*> item);
void RemoveLocally(not_null<PeerData*> peer, const QVector<MTPint> &ids);

} // namespace Veil