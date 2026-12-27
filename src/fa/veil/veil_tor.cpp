/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#include "fa/veil/veil_tor.h"

#include "base/call_delayed.h"
#include "base/weak_ptr.h"
#include "core/application.h"
#include "core/core_settings.h"
#include "core/core_settings_proxy.h"
#include "fa/settings/fa_settings.h"
#include "mtproto/mtproto_proxy_data.h"
#include "settings.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QProcess>
#include <QtCore/QRegularExpression>
#include <QtCore/QSaveFile>
#include <QtNetwork/QHostAddress>
#include <QtNetwork/QTcpServer>

namespace Veil::Tor {
namespace {

constexpr auto kRestartDelay = crl::time(3000);
constexpr auto kRestartsLimit = 5;
constexpr auto kStopTimeout = 1500;

[[nodiscard]] FASettings::FASettings &Options() {
	return FASettings::FASettings::getInstance();
}

[[nodiscard]] QString ProgramFolder() {
	return cExeDir() + u"modules/tor/"_q;
}

[[nodiscard]] QString DataFolder() {
	return cWorkingDir() + u"tdata/tor/"_q;
}

[[nodiscard]] int FreePort() {
	auto server = QTcpServer();
	return server.listen(QHostAddress::LocalHost, 0)
		? int(server.serverPort())
		: 0;
}

[[nodiscard]] QStringList BundledBridges(const QString &name) {
	auto file = QFile(
		ProgramFolder() + u"pluggable_transports/pt_config.json"_q);
	if (!file.open(QIODevice::ReadOnly)) {
		return {};
	}
	const auto bridges = QJsonDocument::fromJson(
		file.readAll()
	).object().value(u"bridges"_q).toObject().value(name).toArray();
	auto result = QStringList();
	for (const auto &bridge : bridges) {
		result.push_back(bridge.toString());
	}
	return result;
}

[[nodiscard]] QStringList Bridges() {
	switch (static_cast<Transport>(Options().torTransport())) {
	case Transport::Direct: return {};
	case Transport::Obfs4: return BundledBridges(u"obfs4"_q);
	case Transport::Snowflake: return BundledBridges(u"snowflake"_q);
	case Transport::Custom: break;
	}
	static const auto separator = QRegularExpression(u"[\\r\\n;]+"_q);
	auto result = QStringList();
	for (const auto &line : Options().torBridges().split(separator)) {
		const auto bridge = line.simplified();
		if (!bridge.isEmpty()) {
			result.push_back(bridge.startsWith(u"Bridge "_q)
				? bridge.mid(7)
				: bridge);
		}
	}
	return result;
}

class Runner final : public base::has_weak_ptr {
public:
	Runner() = default;
	~Runner() {
		finish();
	}

	void start();
	void finish();

	[[nodiscard]] int port() const {
		return _port;
	}
	[[nodiscard]] const rpl::variable<Status> &status() const {
		return _status;
	}

private:
	[[nodiscard]] bool writeConfig();
	void read();
	void stopped();
	void failed(const QString &error);
	void route();

	std::unique_ptr<QProcess> _process;
	rpl::variable<Status> _status;
	QString _lastError;
	int _port = 0;
	int _restarts = 0;

};

std::unique_ptr<Runner> Instance;
rpl::event_stream<> Recreated;

struct Previous {
	MTP::ProxyData::Settings settings = MTP::ProxyData::Settings::System;
	MTP::ProxyData selected;
	bool calls = false;
};
std::optional<Previous> Before;

void Runner::start() {
	finish();
	if (!_port) {
		_port = FreePort();
	}
	if (!_port) {
		failed(u"no free port"_q);
		return;
	}

	// First of all, so that nothing goes around Tor while it is starting.
	route();

	const auto program = ProgramFolder() + u"tor.exe"_q;
	if (!QFile::exists(program)) {
		failed(u"modules/tor/tor.exe not found"_q);
		return;
	} else if (!writeConfig()) {
		failed(u"can't write to %1"_q.arg(DataFolder()));
		return;
	}
	_lastError = QString();
	_status = Status{ .state = State::Connecting };

	_process = std::make_unique<QProcess>();
	const auto raw = _process.get();
	raw->setWorkingDirectory(ProgramFolder());
	raw->setProcessChannelMode(QProcess::MergedChannels);
	QObject::connect(raw, &QProcess::readyReadStandardOutput, raw, [=] {
		read();
	});
	QObject::connect(raw, &QProcess::finished, raw, [=] {
		crl::on_main(this, [=] {
			if (_process.get() == raw) {
				stopped();
			}
		});
	});
	QObject::connect(raw, &QProcess::errorOccurred, raw, [=](
			QProcess::ProcessError error) {
		if (error == QProcess::FailedToStart) {
			const auto text = raw->errorString();
			crl::on_main(this, [=] { failed(text); });
		}
	});
	raw->start(program, {
		u"--ignore-missing-torrc"_q,
		u"-f"_q,
		QDir::toNativeSeparators(DataFolder() + u"torrc"_q),
	});
}

void Runner::finish() {
	if (const auto process = base::take(_process)) {
		process->disconnect();
		if (process->state() != QProcess::NotRunning) {
			process->kill();
			process->waitForFinished(kStopTimeout);
		}
	}
	_status = Status();
}

bool Runner::writeConfig() {
	if (!QDir().mkpath(DataFolder())) {
		return false;
	}
	const auto quoted = [](const QString &path) {
		return '"' + QDir::fromNativeSeparators(path) + '"';
	};
	const auto program = ProgramFolder();
	auto lines = QStringList{
		u"SocksPort 127.0.0.1:%1"_q.arg(_port),
		u"ControlPort 0"_q,
		u"ClientOnly 1"_q,
		u"AvoidDiskWrites 1"_q,
		u"Log notice stdout"_q,
		u"DataDirectory "_q + quoted(DataFolder() + u"data"_q),
		u"GeoIPFile "_q + quoted(program + u"data/geoip"_q),
		u"GeoIPv6File "_q + quoted(program + u"data/geoip6"_q),
		// Tor closes by itself if the app crashes.
		u"__OwningControllerProcess %1"_q.arg(
			QCoreApplication::applicationPid()),
	};
	if (const auto country = Options().torCountry(); country.size() == 2) {
		// Sites and Telegram see an address from this country.
		lines.push_back(u"ExitNodes {%1}"_q.arg(country.toLower()));
		lines.push_back(u"StrictNodes 1"_q);
	}
	if (const auto bridges = Bridges(); !bridges.isEmpty()) {
		// Relative: Tor splits this line by spaces.
		lines.push_back(u"ClientTransportPlugin meek_lite,obfs4,webtunnel,"
			"snowflake exec pluggable_transports/lyrebird.exe"_q);
		lines.push_back(u"UseBridges 1"_q);
		for (const auto &bridge : bridges) {
			lines.push_back(u"Bridge "_q + bridge);
		}
	} else if (Options().torTransport() == int(Transport::Custom)) {
		_lastError = u"no bridges"_q;
	}
	auto file = QSaveFile(DataFolder() + u"torrc"_q);
	return file.open(QIODevice::WriteOnly)
		&& (file.write(lines.join('\n').toUtf8() + '\n') > 0)
		&& file.commit();
}

void Runner::read() {
	static const auto progress = QRegularExpression(
		u"Bootstrapped (\\d+)%"_q);
	while (_process && _process->canReadLine()) {
		const auto line = QString::fromUtf8(_process->readLine()).trimmed();
		const auto match = progress.match(line);
		if (match.hasMatch()) {
			const auto percent = match.captured(1).toInt();
			_status = Status{
				.state = (percent >= 100) ? State::Ready : State::Connecting,
				.percent = percent,
			};
			if (percent >= 100) {
				_restarts = 0;
				LOG(("Tor: connected."));
			}
		} else if (line.contains(u"[warn]"_q) || line.contains(u"[err]"_q)) {
			LOG(("Tor: %1").arg(line));
			_lastError = line.section(']', 1).trimmed();
		}
	}
}

void Runner::stopped() {
	const auto error = _lastError.isEmpty() ? u"tor has stopped"_q : _lastError;
	if (++_restarts > kRestartsLimit) {
		failed(error);
		return;
	}
	_status = Status{ .state = State::Failed, .error = error };
	base::call_delayed(kRestartDelay, this, [=] { start(); });
}

void Runner::failed(const QString &error) {
	LOG(("Tor Error: %1").arg(error));
	_status = Status{ .state = State::Failed, .error = error };
}

void Runner::route() {
	auto proxy = MTP::ProxyData();
	proxy.type = MTP::ProxyData::Type::Socks5;
	proxy.host = u"127.0.0.1"_q;
	proxy.port = uint32(_port);
	auto &settings = Core::App().settings().proxy();
	settings.setUseProxyForCalls(true);
	settings.setProxyRotationEnabled(false);
	if (settings.isEnabled() && settings.selected() == proxy) {
		return;
	}
	Core::App().setCurrentProxy(proxy, MTP::ProxyData::Settings::Enabled);
}

} // namespace

void Start() {
	if (Enabled() && !Instance) {
		Instance = std::make_unique<Runner>();
		Instance->start();
		Recreated.fire({});
	}
}

void Stop() {
	Instance = nullptr;
}

bool Enabled() {
	return Options().tor();
}

void SetEnabled(bool enabled) {
	if (enabled == Enabled()) {
		return;
	}
	auto &proxy = Core::App().settings().proxy();
	if (enabled) {
		Before = Previous{
			.settings = proxy.settings(),
			.selected = proxy.selected(),
			.calls = proxy.useProxyForCalls(),
		};
	}
	Options().setTor(enabled);
	if (enabled) {
		Start();
	} else {
		Stop();
		// After a restart it is not known what was there before Tor.
		const auto before = base::take(Before).value_or(Previous());
		proxy.setUseProxyForCalls(before.calls);
		Core::App().setCurrentProxy(before.selected, before.settings);
		Recreated.fire({});
	}
	Core::App().saveSettingsDelayed();
}

void Restart() {
	if (Instance) {
		Instance->start();
	} else {
		Start();
	}
}

Status CurrentStatus() {
	return Instance ? Instance->status().current() : Status();
}

rpl::producer<Status> StatusValue() {
	return rpl::single(rpl::empty) | rpl::then(
		Recreated.events()
	) | rpl::map([]() -> rpl::producer<Status> {
		if (Instance) {
			return Instance->status().value();
		}
		return rpl::single(Status());
	}) | rpl::flatten_latest();
}

QString ProxyUrl() {
	return Instance
		? u"socks5h://127.0.0.1:%1"_q.arg(Instance->port())
		: QString();
}

} // namespace Veil::Tor