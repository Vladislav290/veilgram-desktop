/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#include "fa/veil/veil_power.h"

#include "data/data_media_types.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "fa/settings/fa_settings.h"
#include "history/history_item.h"
#include "ui/power_saving.h"

#include <windows.h>

namespace Veil {
namespace {

bool RemovingLocally = false;

[[nodiscard]] const FASettings::FASettings &Options() {
	return FASettings::FASettings::getInstance();
}

[[nodiscard]] int Boost() {
	static const auto Result = Options().transferBoost();
	return Result;
}

// PROCESS_POWER_THROTTLING_STATE, there is no such thing before Windows 10.
struct Throttling {
	ULONG version = 1;
	ULONG controlMask = 0;
	ULONG stateMask = 0;
};

void SetEfficiency(bool enabled) {
	using Method = BOOL(WINAPI*)(HANDLE, int, LPVOID, DWORD);
	constexpr auto kPowerThrottling = 4;
	constexpr auto kExecutionSpeed = ULONG(1);
	static const auto Set = reinterpret_cast<Method>(GetProcAddress(
		GetModuleHandleW(L"kernel32.dll"),
		"SetProcessInformation"));
	if (!Set) {
		return;
	}
	// A zero mask gives the decision back to Windows.
	auto state = Throttling{
		.controlMask = enabled ? kExecutionSpeed : 0,
		.stateMask = enabled ? kExecutionSpeed : 0,
	};
	Set(GetCurrentProcess(), kPowerThrottling, &state, sizeof(state));
}

} // namespace

Energy CurrentEnergy() {
	return static_cast<Energy>(Options().energyMode());
}

void StartEnergy(rpl::producer<bool> deactivated, rpl::lifetime &lifetime) {
	rpl::combine(
		Options().energyModeValue(),
		std::move(deactivated)
	) | rpl::map([](int mode, bool inactive) {
		return inactive && (mode != int(Energy::Off));
	}) | rpl::distinct_until_changed(
	) | rpl::on_next([](bool efficient) {
		SetEfficiency(efficient);
	}, lifetime);

	Options().energyModeValue(
	) | rpl::skip(1) | rpl::on_next([](int) {
		PowerSaving::Refresh();
	}, lifetime);
}

int DownloadStartSessions() {
	switch (Boost()) {
	case 1: return 4;
	case 2: return 8;
	}
	return 1;
}

int DownloadStartParts() {
	switch (Boost()) {
	case 1: return 8;
	case 2: return 16;
	}
	return 4;
}

crl::time UploadInterval() {
	switch (Boost()) {
	case 1: return 100;
	case 2: return 30;
	}
	return 250;
}

bool InstantNetwork() {
	return Boost() > 0;
}

bool KeepsDeleted(not_null<HistoryItem*> item) {
	if (RemovingLocally
		|| !Options().keepDeleted()
		|| item->out()
		|| item->isService()
		|| item->ttlDestroyAt()
		|| (item->media() && item->media()->ttlSeconds())) {
		return false;
	}
	item->veilMarkDeleted();
	return true;
}

void RemoveLocally(not_null<PeerData*> peer, const QVector<MTPint> &ids) {
	RemovingLocally = true;
	const auto guard = gsl::finally([] { RemovingLocally = false; });
	peer->owner().processMessagesDeleted(peer->id, ids);
}

} // namespace Veil