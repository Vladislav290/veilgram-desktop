/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#include "fa/veil/veil_device.h"

#include "base/random.h"
#include "fa/settings/fa_settings.h"

#include <QtCore/QMutex>
#include <QtCore/QRegularExpression>

#include <array>

namespace Veil::Device {
namespace {

struct Info {
	QString name;
	QString system;
	QString language;
	std::optional<int> timezone;

	friend inline bool operator==(const Info &, const Info &) = default;
};

// The connections live in their own threads.
QMutex Mutex;
Info Chosen;
bool NotifyScheduled = false;

[[nodiscard]] rpl::event_stream<> &ChangesStream() {
	static auto result = rpl::event_stream<>();
	return result;
}

[[nodiscard]] Info Read() {
	const auto lock = QMutexLocker(&Mutex);
	return Chosen;
}

[[nodiscard]] Info FromSettings() {
	const auto &options = FASettings::FASettings::getInstance();
	return Info{
		.name = options.deviceName(),
		.system = options.deviceSystem(),
		.language = options.deviceLanguage(),
		.timezone = ParseTimezone(options.deviceTimezone()),
	};
}

void Update() {
	const auto now = FromSettings();
	{
		const auto lock = QMutexLocker(&Mutex);
		if (Chosen == now) {
			return;
		}
		Chosen = now;
	}
	if (!NotifyScheduled) {
		// Several settings change together, one reconnect is enough.
		NotifyScheduled = true;
		crl::on_main([] {
			NotifyScheduled = false;
			ChangesStream().fire({});
		});
	}
}

} // namespace

Profile Invent() {
	// Written the way Windows reports them.
	static const auto kNames = std::array{
		u"ThinkPad T14 Gen 3"_q,
		u"ThinkPad E14 Gen 4"_q,
		u"HP EliteBook 840 G9"_q,
		u"HP ProBook 450 G9"_q,
		u"Latitude 5430"_q,
		u"Latitude 7430"_q,
		u"Inspiron 15 3520"_q,
		u"Aspire A515-57"_q,
	};
	return {
		.name = kNames[base::RandomIndex(int(kNames.size()))],
		.system = base::RandomIndex(2) ? u"Windows 11"_q : u"Windows 10"_q,
		.language = u"en"_q,
		.timezone = u"UTC+0"_q,
	};
}

void Start(rpl::lifetime &lifetime) {
	auto &options = FASettings::FASettings::getInstance();
	if (!options.deviceInvented()) {
		// Nothing real leaves the computer, not even on the first launch.
		const auto profile = Invent();
		options.setDeviceName(profile.name);
		options.setDeviceSystem(profile.system);
		options.setDeviceLanguage(profile.language);
		options.setDeviceTimezone(profile.timezone);
		options.setDeviceInvented(true);
	}
	{
		const auto lock = QMutexLocker(&Mutex);
		Chosen = FromSettings();
	}
	rpl::merge(
		options.deviceNameValue() | rpl::to_empty,
		options.deviceSystemValue() | rpl::to_empty,
		options.deviceLanguageValue() | rpl::to_empty,
		options.deviceTimezoneValue() | rpl::to_empty
	) | rpl::on_next([] {
		Update();
	}, lifetime);
}

rpl::producer<> Changes() {
	return ChangesStream().events();
}

QString Model(const QString &real) {
	const auto own = Read().name;
	return own.isEmpty() ? real : own;
}

QString System(const QString &real) {
	const auto own = Read().system;
	return own.isEmpty() ? real : own;
}

QString Language(const QString &real) {
	const auto own = Read().language;
	return own.isEmpty() ? real : own;
}

double Timezone(double real) {
	const auto own = Read().timezone;
	return own ? double(*own) : real;
}

std::optional<int> ParseTimezone(const QString &text) {
	static const auto kExpression = QRegularExpression(
		u"^(?:UTC|GMT)?\\s*([+\\-\\x{2212}]?)(\\d{1,2})(?::([0-5]\\d))?$"_q,
		QRegularExpression::CaseInsensitiveOption);
	const auto match = kExpression.match(text.trimmed());
	if (!match.hasMatch()) {
		return std::nullopt;
	}
	const auto sign = match.captured(1);
	const auto west = !sign.isEmpty() && (sign != u"+"_q);
	const auto minutes = match.captured(2).toInt() * 60
		+ match.captured(3).toInt();
	if (minutes > (west ? 12 : 14) * 60) {
		return std::nullopt;
	}
	return (west ? -minutes : minutes) * 60;
}

QString FormatTimezone(int seconds) {
	const auto minutes = std::abs(seconds) / 60;
	auto result = QString(seconds < 0 ? u"UTC-"_q : u"UTC+"_q);
	result += QString::number(minutes / 60);
	if (minutes % 60) {
		result += u":%1"_q.arg(minutes % 60, 2, 10, QChar('0'));
	}
	return result;
}

bool ValidLanguage(const QString &text) {
	static const auto kExpression = QRegularExpression(
		u"^[a-zA-Z]{2,3}(-[a-zA-Z0-9]{2,8})*$"_q);
	return kExpression.match(text).hasMatch();
}

} // namespace Veil::Device
