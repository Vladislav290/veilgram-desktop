/*
This file is part of Veilgram,
an unofficial fork of FAgram Desktop.

For license and copyright information please follow this link:
https://github.com/fagramdesktop/fadesktop/blob/dev/LEGAL
*/
#pragma once

#include <QtCore/QString>

#include <optional>

// What the app says about this computer when it connects. On the first launch
// it is an invented one. The country, the city and the IP address are not
// here: the server takes them from the connection.
namespace Veil::Device {

struct Profile {
	QString name;
	QString system;
	QString language;
	QString timezone;
};

// A random common laptop.
[[nodiscard]] Profile Invent();

// Follows the settings. Call once, before the connections start.
void Start(rpl::lifetime &lifetime);

// The connections should send the data again.
[[nodiscard]] rpl::producer<> Changes();

// Return the value from the settings or the real one. For any thread.
[[nodiscard]] QString Model(const QString &real);
[[nodiscard]] QString System(const QString &real);
[[nodiscard]] QString Language(const QString &real);
[[nodiscard]] double Timezone(double real);

// "+2", "UTC-5:30" and the like in seconds.
[[nodiscard]] std::optional<int> ParseTimezone(const QString &text);
[[nodiscard]] QString FormatTimezone(int seconds);
[[nodiscard]] bool ValidLanguage(const QString &text);

} // namespace Veil::Device
