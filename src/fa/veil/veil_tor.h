/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#pragma once

#include "base/basic_types.h"

#include <rpl/producer.h>
#include <QtCore/QString>

namespace Veil::Tor {

enum class Transport {
	Direct = 0,
	Obfs4 = 1,
	Snowflake = 2,
	Custom = 3,
};

enum class State {
	Off,
	Connecting,
	Ready,
	Failed,
};

struct Status {
	State state = State::Off;
	int percent = 0;
	QString error;

	friend inline bool operator==(const Status&, const Status&) = default;
};

// Call before the accounts start: nothing may be sent around Tor.
void Start();
void Stop();

// While it is on, the app talks only to the local Tor port. If Tor is not
// ready or has crashed, there is simply no connection.
[[nodiscard]] bool Enabled();
void SetEnabled(bool enabled);
void Restart();

[[nodiscard]] Status CurrentStatus();
[[nodiscard]] rpl::producer<Status> StatusValue();

// "socks5h://127.0.0.1:port" for plugins, empty if Tor is off.
[[nodiscard]] QString ProxyUrl();

} // namespace Veil::Tor