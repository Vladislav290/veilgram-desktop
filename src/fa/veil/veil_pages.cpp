/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#include "fa/veil/veil_pages.h"

#include "base/algorithm.h"
#include "base/invoke_queued.h"
#include "base/platform/base_platform_info.h"
#include "boxes/connection_box.h"
#include "core/application.h"
#include "core/core_settings.h"
#include "core/file_utilities.h"
#include "countries/countries_instance.h"
#include "data/data_channel.h"
#include "fa/settings/fa_settings.h"
#include "fa/ui/md3/fa_cards.h"
#include "fa/ui/md3/fa_slider.h"
#include "fa/veil/veil.h"
#include "fa/veil/veil_ai.h"
#include "fa/veil/veil_device.h"
#include "fa/veil/veil_look.h"
#include "fa/veil/veil_panel.h"
#include "fa/veil/veil_plugins.h"
#include "fa/veil/veil_shield.h"
#include "fa/veil/veil_tor.h"
#include "fa_lang_auto.h"
#include "lang/lang_instance.h"
#include "lang/lang_keys.h"
#include "ui/boxes/confirm_box.h"
#include "ui/boxes/single_choice_box.h"
#include "ui/layers/generic_box.h"
#include "ui/vertical_list.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/checkbox.h"
#include "ui/widgets/fields/input_field.h"
#include "ui/widgets/labels.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_session_controller.h"
#include "styles/style_basic.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"
#include "styles/style_settings.h"
#include "styles/style_widgets.h"

#include <QtCore/QDateTime>
#include <QtCore/QFile>

namespace Settings {
namespace {

using Options = FASettings::FASettings;
using Setter = void (Options::*)(bool);

constexpr auto kMaxDeviceField = 32;

[[nodiscard]] Options &Current() {
	return Options::getInstance();
}

// A Material card that puts dividers between its rows.
class Card final {
public:
	explicit Card(not_null<Ui::VerticalLayout*> container)
	: _card(::FA::Ui::CreateCardContainer(container)) {
	}
	Card(
		not_null<Ui::VerticalLayout*> container,
		const fatr::phrase &title)
	: _card([&] {
		::FA::Ui::AddModernSectionHeader(container, title());
		return ::FA::Ui::CreateCardContainer(container);
	}()) {
	}

	void toggle(
			const fatr::phrase &title,
			const fatr::phrase &about,
			rpl::producer<bool> value,
			Setter setter) {
		toggle(title(), about(), std::move(value), [=](bool enabled) {
			(Current().*setter)(enabled);
		});
	}
	void toggle(
			const fatr::phrase &title,
			rpl::producer<bool> value,
			Setter setter) {
		toggle(
			title(),
			rpl::single(QString()),
			std::move(value),
			[=](bool enabled) { (Current().*setter)(enabled); });
	}
	void toggle(
			rpl::producer<QString> title,
			rpl::producer<QString> about,
			rpl::producer<bool> value,
			Fn<void(bool)> changed) {
		next();
		::FA::Ui::AddCardToggle(
			_card,
			std::move(title),
			std::move(about),
			std::move(value),
			std::move(changed));
	}
	void button(
			const fatr::phrase &title,
			Fn<void()> clicked,
			const style::icon *icon = nullptr) {
		next();
		::FA::Ui::AddCardButton(_card, title(), std::move(clicked), icon);
	}
	void row(
			rpl::producer<QString> title,
			rpl::producer<QString> right,
			Fn<void()> clicked) {
		next();
		::FA::Ui::AddCardButton(
			_card,
			std::move(title),
			std::move(clicked),
			nullptr,
			std::move(right));
	}
	void radio(
			const std::shared_ptr<Ui::RadiobuttonGroup> &group,
			int value,
			const fatr::phrase &title) {
		next();
		::FA::Ui::AddCardRadio(_card, group, value, title());
	}
	void slider(
			const fatr::phrase &title,
			int from,
			int till,
			int normal,
			int current,
			Fn<void(int)> changed) {
		next();
		const auto row = ::FA::Ui::AddCardSliderRow(_card);
		const auto label = row.label;
		const auto slider = row.slider;
		const auto text = title(fatr::now);
		const auto update = [=](int value) {
			label->setText(text.arg(value));
			changed(value);
		};
		slider->setPseudoDiscrete(
			till - from + 1,
			[=](int index) { return index + from; },
			current,
			update);
		label->setText(text.arg(current));
		row.reset->setClickedCallback([=] {
			slider->setValue((normal - from) / float64(till - from));
			update(normal);
		});
	}
	not_null<Ui::InputField*> input(
			rpl::producer<QString> title,
			rpl::producer<QString> about,
			const QString &value,
			Fn<void(QString)> changed) {
		next();
		const auto row = _card->add(object_ptr<Ui::VerticalLayout>(_card));
		row->add(
			object_ptr<Ui::FlatLabel>(
				row,
				std::move(title),
				st::defaultFlatLabel),
			style::margins(16, 12, 16, 0));
		if (about) {
			const auto label = row->add(
				object_ptr<Ui::FlatLabel>(
					row,
					std::move(about),
					st::defaultFlatLabel),
				style::margins(16, 4, 16, 0));
			label->setTextColorOverride(st::windowSubTextFg->c);
		}
		const auto field = row->add(
			object_ptr<Ui::InputField>(
				row,
				st::defaultInputField,
				nullptr,
				value),
			style::margins(16, 8, 16, 12));
		field->changes() | rpl::on_next([=] {
			changed(field->getLastText());
		}, field->lifetime());
		row->resizeToWidth(_card->width());
		return field;
	}

private:
	void next() {
		if (_filled) {
			::FA::Ui::AddCardDivider(_card);
		}
		_filled = true;
	}

	const not_null<Ui::VerticalLayout*> _card;
	bool _filled = false;

};

void Describe(
		not_null<Ui::VerticalLayout*> container,
		const fatr::phrase &text) {
	::FA::Ui::AddCardDescription(container, text());
}

[[nodiscard]] rpl::producer<QString> TargetTitle(
		Veil::Shield::Target target) {
	using Key = Api::UserPrivacy::Key;
	switch (target.key) {
	case Key::PhoneNumber: return fatr::veil_shield_phone();
	case Key::AddedByPhone: return fatr::veil_shield_find();
	case Key::Forwards: return fatr::veil_shield_forwards();
	case Key::ProfilePhoto: return fatr::veil_shield_photo();
	case Key::About: return fatr::veil_shield_about();
	case Key::Birthday: return fatr::veil_shield_birthday();
	case Key::LastSeen: return fatr::veil_shield_seen();
	case Key::Invites: return fatr::veil_shield_invites();
	case Key::Calls: return fatr::veil_shield_calls();
	case Key::CallsPeer2Peer: return fatr::veil_shield_direct();
	case Key::SavedMusic: return fatr::veil_shield_music();
	}
	return rpl::single(QString());
}

[[nodiscard]] rpl::producer<QString> TargetState(
		not_null<Main::Session*> session,
		Veil::Shield::Target target) {
	return rpl::single(
		QString()
	) | rpl::then(Veil::Shield::OpenValue(
		session,
		target
	) | rpl::map([](bool open) {
		return open
			? fatr::veil_shield_is_open(fatr::now)
			: fatr::veil_shield_is_closed(fatr::now);
	}));
}

void AskEraseMessages(
		not_null<Window::SessionController*> controller,
		not_null<ChannelData*> group) {
	const auto name = group->name();
	controller->show(Ui::MakeConfirmBox({
		.text = fatr::veil_shield_erase_sure(fatr::now).arg(name),
		.confirmed = [=](Fn<void()> close) {
			close();
			controller->showToast(fatr::veil_shield_erasing(fatr::now));
			const auto weak = base::make_weak(controller);
			Veil::Shield::EraseOwnMessages(group, [=](int count) {
				if (const auto strong = weak.get()) {
					strong->showToast(fatr::veil_shield_erased(
						fatr::now).arg(count).arg(name));
				}
			});
		},
		.confirmText = fatr::veil_shield_erase(),
		.confirmStyle = &st::attentionBoxButton,
	}));
}

void ApplyMinimalLook(bool minimal) {
	auto &options = Current();
	options.setHidePremiumBadges(minimal);
	options.setHideGiftButton(minimal);
	options.setHideTopBarAdmin(minimal);
	options.setHideStories(minimal);
	options.setDisablePremiumAnimation(minimal);
	options.setDisableGreetingSticker(minimal);
	options.setMenuBots(!minimal);
	options.setMenuCreate(!minimal);
	options.setMenuCalls(!minimal);
	options.setMenuWallet(!minimal);
	options.setMenuProfile(true);
	options.setMenuContacts(true);
	options.setMenuSaved(true);
	options.setListDensity(minimal ? 0 : 1);
}

void AskRestart(not_null<Window::SessionController*> controller) {
	controller->show(Ui::MakeConfirmBox({
		.text = fatr::fa_setting_need_restart(),
		.confirmed = [=] { ::Core::Restart(); },
		.confirmText = fatr::fa_restart(),
	}));
}

void SetPluginEnabled(
		not_null<Window::SessionController*> controller,
		const Veil::Plugins::Info &info,
		bool enabled) {
	const auto id = info.id;
	if (!enabled) {
		Veil::Plugins::SetEnabled(id, false);
		return;
	}
	auto text = fatr::veil_plugin_trust(fatr::now);
	if (!info.requirements.isEmpty()) {
		text = fatr::veil_plugin_packages(fatr::now).arg(
			info.requirements.join(u", "_q)) + u"\n\n"_q + text;
	}
	controller->show(Ui::MakeConfirmBox({
		.text = text,
		.confirmed = [=](Fn<void()> close) {
			close();
			Veil::Plugins::SetEnabled(id, true);
		},
		// The switch has already moved, so the list has to be shown again.
		.cancelled = [=](Fn<void()> close) {
			close();
			Veil::Plugins::SetEnabled(id, false);
		},
		.confirmText = fatr::veil_plugin_allow(),
		.title = rpl::single(info.name),
	}));
}

void FillPlugins(
		not_null<Window::SessionController*> controller,
		not_null<Ui::VerticalLayout*> container) {
	container->clear();
	const auto list = Veil::Plugins::List();
	if (list.empty()) {
		Describe(container, fatr::veil_plugins_empty);
	}
	for (const auto &info : list) {
		auto about = QStringList();
		if (!info.about.isEmpty()) {
			about.push_back(info.about);
		}
		if (!info.error.isEmpty()) {
			about.push_back(
				fatr::veil_plugin_error(fatr::now).arg(info.error));
		} else if (!info.androidOnly.isEmpty()) {
			about.push_back(fatr::veil_plugin_android(fatr::now).arg(
				info.androidOnly));
		}
		auto author = QStringList();
		if (!info.version.isEmpty()) {
			author.push_back(info.version);
		}
		if (!info.author.isEmpty()) {
			author.push_back(info.author);
		}
		if (!author.isEmpty()) {
			about.push_back(author.join(u", "_q));
		}
		auto card = Card(container);
		card.toggle(
			rpl::single(info.name),
			rpl::single(about.join('\n')),
			rpl::single(info.enabled),
			[=](bool enabled) {
				SetPluginEnabled(controller, info, enabled);
			});
		if (info.enabled && info.hasSettings) {
			const auto id = info.id;
			card.button(fatr::veil_plugin_settings, [=] {
				Veil::Plugins::ShowSettings(controller, id);
			}, &st::menuIconSettings);
		}
	}
	if (const auto width = container->width(); width > 0) {
		container->resizeToWidth(width);
	}
}

[[nodiscard]] QString TorStatusText(const Veil::Tor::Status &status) {
	using State = Veil::Tor::State;
	switch (status.state) {
	case State::Off: return fatr::veil_tor_off(fatr::now);
	case State::Connecting:
		return fatr::veil_tor_connecting(fatr::now).arg(status.percent);
	case State::Ready: return fatr::veil_tor_ready(fatr::now);
	case State::Failed:
		return fatr::veil_tor_failed(fatr::now).arg(status.error);
	}
	return QString();
}

[[nodiscard]] QString CountryTitle(const QString &code) {
	return code.isEmpty()
		? fatr::veil_country_any(fatr::now)
		: Countries::Instance().countryNameByISO2(code);
}

// Countries where Tor has many exits.
void ChooseCountry(not_null<Window::SessionController*> controller) {
	const auto codes = QStringList{
		QString(), u"DE"_q, u"NL"_q, u"US"_q, u"FR"_q, u"SE"_q, u"CH"_q,
		u"AT"_q, u"PL"_q, u"FI"_q, u"RO"_q, u"GB"_q, u"CA"_q, u"CZ"_q,
		u"NO"_q, u"LU"_q,
	};
	auto names = std::vector<QString>();
	for (const auto &code : codes) {
		names.push_back(CountryTitle(code));
	}
	const auto now = int(codes.indexOf(Current().torCountry()));
	controller->show(Box([=](not_null<Ui::GenericBox*> box) {
		SingleChoiceBox(box, {
			.title = fatr::veil_country(),
			.options = names,
			.initialSelection = std::max(now, 0),
			.callback = [=](int index) {
				Current().setTorCountry(codes[index]);
				if (Veil::Tor::Enabled()) {
					Veil::Tor::Restart();
				} else if (index) {
					Veil::Tor::SetEnabled(true);
				}
			},
		});
	}));
}

} // namespace

// Privacy.

VeilPrivacy::VeilPrivacy(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent(controller);
}

rpl::producer<QString> VeilPrivacy::title() {
	return fatr::veil_privacy();
}

void VeilPrivacy::setupContent(
		not_null<Window::SessionController*> controller) {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	auto &options = Current();
	Ui::AddSkip(content);

	auto ghost = Card(content, fatr::veil_ghost);
	ghost.toggle(
		fatr::veil_ghost_read,
		fatr::veil_ghost_read_desc,
		options.ghostReadValue(),
		&Options::setGhostRead);
	ghost.toggle(
		fatr::veil_ghost_online,
		fatr::veil_ghost_online_desc,
		options.ghostOnlineValue(),
		&Options::setGhostOnline);
	ghost.toggle(
		fatr::veil_ghost_typing,
		fatr::veil_ghost_typing_desc,
		options.ghostTypingValue(),
		&Options::setGhostTyping);
	ghost.toggle(
		fatr::veil_ghost_stories,
		fatr::veil_ghost_stories_desc,
		options.ghostStoriesValue(),
		&Options::setGhostStories);

	auto kept = Card(content);
	kept.toggle(
		fatr::veil_keep_deleted,
		fatr::veil_keep_deleted_desc,
		options.keepDeletedValue(),
		&Options::setKeepDeleted);
	kept.toggle(
		fatr::veil_capture,
		fatr::veil_capture_desc,
		options.hideFromCaptureValue(),
		&Options::setHideFromCapture);
	kept.input(
		fatr::veil_words(),
		fatr::veil_words_desc(),
		options.mutedWords(),
		[](QString value) { Current().setMutedWords(value); });

	const auto links = std::make_shared<Ui::RadiobuttonGroup>(
		options.linkMode());
	links->setChangedCallback([](int value) {
		Current().setLinkMode(value);
	});

	auto strict = Card(content, fatr::veil_third);
	strict.button(fatr::veil_strict, [=] {
		auto &options = Current();
		options.setBlockMedia(true);
		options.setBlockEmbeds(true);
		options.setBlockWebApps(true);
		options.setBlockTranslators(true);
		options.setBlockTelemetry(true);
		options.setRelayCalls(true);
		options.setFreshWebStorage(true);
		options.setDisableAutoDownload(true);
		links->setValue(int(Veil::LinkMode::Block));
		controller->showToast(fatr::veil_strict_done(fatr::now));
	}, &st::menuIconLock);
	Describe(content, fatr::veil_strict_desc);

	auto third = Card(content);
	third.toggle(
		fatr::veil_block_media,
		fatr::veil_block_media_desc,
		options.blockMediaValue(),
		&Options::setBlockMedia);
	third.toggle(
		fatr::veil_block_embeds,
		fatr::veil_block_embeds_desc,
		options.blockEmbedsValue(),
		&Options::setBlockEmbeds);
	third.toggle(
		fatr::veil_block_web_apps,
		fatr::veil_block_web_apps_desc,
		options.blockWebAppsValue(),
		&Options::setBlockWebApps);
	third.toggle(
		fatr::veil_block_translators,
		fatr::veil_block_translators_desc,
		options.blockTranslatorsValue(),
		&Options::setBlockTranslators);
	third.toggle(
		fatr::veil_relay_calls,
		fatr::veil_relay_calls_desc,
		options.relayCallsValue(),
		&Options::setRelayCalls);
	third.toggle(
		fatr::veil_fresh_web_storage,
		fatr::veil_fresh_web_storage_desc,
		options.freshWebStorageValue(),
		&Options::setFreshWebStorage);
	third.toggle(
		fatr::veil_block_telemetry,
		fatr::veil_block_telemetry_desc,
		options.blockTelemetryValue(),
		&Options::setBlockTelemetry);
	third.toggle(
		fatr::veil_block_fallback,
		fatr::veil_block_fallback_desc,
		options.blockFallbackConfigValue(),
		&Options::setBlockFallbackConfig);

	auto modes = Card(content, fatr::veil_links);
	modes.radio(links, int(Veil::LinkMode::Open), fatr::veil_links_open);
	modes.radio(links, int(Veil::LinkMode::Ask), fatr::veil_links_ask);
	modes.radio(links, int(Veil::LinkMode::Block), fatr::veil_links_block);
	Describe(content, fatr::veil_links_desc);

	auto allowed = Card(content);
	allowed.input(
		fatr::veil_domains(),
		fatr::veil_domains_desc(),
		options.allowedDomains(),
		[](QString value) { Current().setAllowedDomains(value); });

	Ui::ResizeFitChild(this, content);
}

// Shield.

VeilShield::VeilShield(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent(controller);
}

rpl::producer<QString> VeilShield::title() {
	return fatr::veil_shield();
}

void VeilShield::setupContent(
		not_null<Window::SessionController*> controller) {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	const auto session = &controller->session();
	auto &options = Current();
	Ui::AddSkip(content);

	auto all = Card(content, fatr::veil_shield_profile);
	all.button(fatr::veil_shield_all, [=] {
		controller->show(Ui::MakeConfirmBox({
			.text = fatr::veil_shield_all_sure(),
			.confirmed = [=](Fn<void()> close) {
				close();
				for (const auto &target : Veil::Shield::Targets()) {
					Veil::Shield::Close(session, target);
				}
				controller->showToast(fatr::veil_shield_all_done(fatr::now));
			},
			.confirmText = fatr::veil_shield_close(),
		}));
	}, &st::menuIconLock);
	Describe(content, fatr::veil_shield_all_desc);

	auto rows = Card(content);
	for (const auto &target : Veil::Shield::Targets()) {
		rows.row(TargetTitle(target), TargetState(session, target), [=] {
			Veil::Shield::Close(session, target);
		});
	}
	Describe(content, fatr::veil_shield_rows_desc);

	auto leaks = Card(content, fatr::veil_shield_leaks);
	leaks.toggle(
		fatr::veil_block_phone,
		fatr::veil_block_phone_desc,
		options.blockPhoneSharingValue(),
		&Options::setBlockPhoneSharing);
	leaks.toggle(
		fatr::veil_strip_metadata,
		fatr::veil_strip_metadata_desc,
		options.stripMetadataValue(),
		&Options::setStripMetadata);

	const auto groups = Veil::Shield::PublicGroups(session);
	auto traces = Card(content, fatr::veil_shield_groups);
	for (const auto &group : groups) {
		traces.row(
			rpl::single(group->name()),
			rpl::single('@' + group->username()),
			[=] { AskEraseMessages(controller, group); });
	}
	Describe(content, groups.empty()
		? fatr::veil_shield_groups_none
		: fatr::veil_shield_groups_desc);

	::FA::Ui::AddModernSectionHeader(content, fatr::veil_shield_rest());
	Describe(content, fatr::veil_shield_rest_desc);

	Ui::ResizeFitChild(this, content);
}

// Device.

VeilDevice::VeilDevice(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent(controller);
}

rpl::producer<QString> VeilDevice::title() {
	return fatr::veil_device();
}

void VeilDevice::setupContent(
		not_null<Window::SessionController*> controller) {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	auto &options = Current();
	Ui::AddSkip(content);

	const auto real = [](const QString &value) {
		return rpl::single(fatr::veil_device_real(fatr::now).arg(value));
	};
	const auto offset = QDateTime::currentDateTime().offsetFromUtc();
	auto fields = Card(content, fatr::veil_device_sees);
	const auto name = fields.input(
		fatr::veil_device_name(),
		real(Platform::DeviceModelPretty()),
		(Core::App().settings().customDeviceModel().isEmpty()
			? options.deviceName()
			: Core::App().settings().customDeviceModel()),
		[](QString) {});
	const auto system = fields.input(
		fatr::veil_device_system(),
		real(Platform::SystemVersionPretty()),
		options.deviceSystem(),
		[](QString) {});
	const auto language = fields.input(
		fatr::veil_device_language(),
		real(Lang::GetInstance().systemLangCode()),
		options.deviceLanguage(),
		[](QString) {});
	const auto timezone = fields.input(
		fatr::veil_device_timezone(),
		real(Veil::Device::FormatTimezone(offset)),
		options.deviceTimezone(),
		[](QString) {});
	for (const auto &field : { name, system, language, timezone }) {
		field->setMaxLength(kMaxDeviceField);
	}

	const auto apply = [=] {
		const auto text = [](not_null<Ui::InputField*> field) {
			return base::CleanAndSimplify(field->getLastText());
		};
		const auto zone = text(timezone);
		const auto parsed = Veil::Device::ParseTimezone(zone);
		const auto code = text(language).replace('_', '-');
		if (!zone.isEmpty() && !parsed) {
			timezone->showError();
			return;
		} else if (!code.isEmpty() && !Veil::Device::ValidLanguage(code)) {
			language->showError();
			return;
		}
		auto &options = Current();
		options.setDeviceName(text(name));
		options.setDeviceSystem(text(system));
		options.setDeviceLanguage(code);
		options.setDeviceTimezone(parsed
			? Veil::Device::FormatTimezone(*parsed)
			: QString());
		// The name from Settings > Devices would win over this one.
		Core::App().settings().setCustomDeviceModel(QString());
		Core::App().saveSettingsDelayed();
		controller->showToast(fatr::veil_device_done(fatr::now));
	};
	const auto fill = [=](const Veil::Device::Profile &profile) {
		name->setText(profile.name);
		system->setText(profile.system);
		language->setText(profile.language);
		timezone->setText(profile.timezone);
		apply();
	};
	Describe(content, fatr::veil_device_desc);

	auto actions = Card(content);
	actions.button(fatr::veil_device_apply, apply, &st::menuIconDevices);
	actions.button(fatr::veil_device_invent, [=] {
		fill(Veil::Device::Invent());
	}, &st::menuIconLock);
	actions.button(fatr::veil_device_reset, [=] {
		fill({});
	}, &st::menuIconRestore);

	auto region = Card(content, fatr::veil_device_region);
	region.row(
		fatr::veil_country(),
		options.torCountryValue() | rpl::map(CountryTitle),
		[=] { ChooseCountry(controller); });
	region.button(fatr::veil_device_proxy, [=] {
		ProxiesBoxController::Show(controller);
	});
	Describe(content, fatr::veil_device_region_desc);

	Ui::ResizeFitChild(this, content);
}

// Assistant.

VeilAi::VeilAi(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent(controller);
}

rpl::producer<QString> VeilAi::title() {
	return fatr::veil_ai();
}

void VeilAi::setupContent(
		not_null<Window::SessionController*> controller) {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	const auto session = &controller->session();
	const auto account = content->lifetime().make_state<Veil::Ai::Account>(
		Veil::Ai::Load(session));
	const auto save = [=] { Veil::Ai::Save(session, *account); };
	Ui::AddSkip(content);

	auto open = Card(content);
	open.button(fatr::veil_ai_open, [=] {
		Veil::Ai::Show(controller);
	}, &st::menuIconBot);
	Describe(content, fatr::veil_ai_desc);

	auto fields = Card(content, fatr::veil_ai_connection);
	const auto address = std::make_shared<Ui::InputField*>(nullptr);
	fields.button(fatr::veil_ai_provider, [=] {
		auto names = std::vector<QString>();
		auto current = -1;
		for (const auto &provider : Veil::Ai::Providers()) {
			if (account->url == QLatin1String(provider.url)) {
				current = int(names.size());
			}
			names.push_back(QString::fromLatin1(provider.name));
		}
		controller->show(Box([=](not_null<Ui::GenericBox*> box) {
			SingleChoiceBox(box, {
				.title = fatr::veil_ai_provider(),
				.options = names,
				.initialSelection = current,
				.callback = [=](int index) {
					(*address)->setText(QString::fromLatin1(
						Veil::Ai::Providers()[index].url));
				},
			});
		}));
	}, &st::menuIconBot);
	*address = fields.input(
		fatr::veil_ai_url(),
		fatr::veil_ai_url_desc(),
		account->url,
		[=](QString value) { account->url = value.trimmed(); save(); });
	fields.input(
		fatr::veil_ai_key(),
		fatr::veil_ai_key_desc(),
		account->key,
		[=](QString value) { account->key = value.trimmed(); save(); });
	const auto model = fields.input(
		fatr::veil_ai_model(),
		fatr::veil_ai_model_desc(),
		account->model,
		[=](QString value) { account->model = value.trimmed(); save(); });
	fields.button(fatr::veil_ai_models, [=] {
		Veil::Ai::RequestModels(session, *account, crl::guard(this, [=](
				QStringList models,
				QString error) {
			if (models.isEmpty()) {
				controller->showToast(error.isEmpty()
					? fatr::veil_ai_empty(fatr::now)
					: error);
				return;
			}
			const auto names = std::vector<QString>(
				models.begin(),
				models.end());
			controller->show(Box([=](not_null<Ui::GenericBox*> box) {
				SingleChoiceBox(box, {
					.title = fatr::veil_ai_model(),
					.options = names,
					.initialSelection = int(models.indexOf(account->model)),
					.callback = [=](int index) {
						model->setText(names[index]);
					},
				});
			}));
		}));
	}, &st::menuIconRestore);
	Describe(content, fatr::veil_ai_privacy);

	Ui::ResizeFitChild(this, content);
}

// Tor.
VeilTor::VeilTor(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent(controller);
}

rpl::producer<QString> VeilTor::title() {
	return fatr::veil_tor();
}

void VeilTor::setupContent(
		not_null<Window::SessionController*> controller) {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	auto &options = Current();
	Ui::AddSkip(content);

	auto main = Card(content);
	main.toggle(
		fatr::veil_tor_use(),
		Veil::Tor::StatusValue() | rpl::map(TorStatusText),
		options.torValue(),
		[](bool enabled) { Veil::Tor::SetEnabled(enabled); });
	main.row(
		fatr::veil_country(),
		options.torCountryValue() | rpl::map(CountryTitle),
		[=] { ChooseCountry(controller); });
	Describe(content, fatr::veil_tor_desc);
	Describe(content, fatr::veil_country_desc);

	using Transport = Veil::Tor::Transport;
	const auto transport = std::make_shared<Ui::RadiobuttonGroup>(
		options.torTransport());
	const auto custom = [=](int value) {
		return value == int(Transport::Custom);
	};
	transport->setChangedCallback([=](int value) {
		Current().setTorTransport(value);
		if (Veil::Tor::Enabled()
			&& (!custom(value) || !Current().torBridges().trimmed().isEmpty())) {
			Veil::Tor::Restart();
		}
	});
	auto bridges = Card(content, fatr::veil_tor_bridges);
	bridges.radio(transport, int(Transport::Direct), fatr::veil_tor_direct);
	bridges.radio(transport, int(Transport::Obfs4), fatr::veil_tor_obfs4);
	bridges.radio(
		transport,
		int(Transport::Snowflake),
		fatr::veil_tor_snowflake);
	bridges.radio(transport, int(Transport::Custom), fatr::veil_tor_custom);
	Describe(content, fatr::veil_tor_bridges_desc);

	auto own = Card(content);
	own.input(
		fatr::veil_tor_own(),
		fatr::veil_tor_own_desc(),
		options.torBridges(),
		[](QString value) { Current().setTorBridges(value); });
	own.button(fatr::veil_tor_restart, [=] {
		if (Veil::Tor::Enabled()) {
			Veil::Tor::Restart();
		}
	}, &st::menuIconRestore);

	Ui::ResizeFitChild(this, content);
}

// Look.
VeilLook::VeilLook(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent(controller);
}

rpl::producer<QString> VeilLook::title() {
	return fatr::veil_look();
}

void VeilLook::setupContent(
		not_null<Window::SessionController*> controller) {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	auto &options = Current();
	Ui::AddSkip(content);

	const auto preset = std::make_shared<Ui::RadiobuttonGroup>(
		options.preset());
	preset->setChangedCallback([=](int value) {
		Veil::SwitchPreset(static_cast<Veil::Preset>(value));
		AskRestart(controller);
	});
	auto styles = Card(content, fatr::veil_style);
	styles.radio(
		preset,
		int(Veil::Preset::Windows),
		fatr::veil_style_windows);
	styles.radio(preset, int(Veil::Preset::Mac), fatr::veil_style_mac);
	styles.radio(
		preset,
		int(Veil::Preset::Material),
		fatr::veil_style_material);
	Describe(content, fatr::veil_style_desc);

	const auto palette = std::make_shared<Ui::RadiobuttonGroup>(
		options.palette());
	palette->setChangedCallback([](int value) {
		Veil::SwitchPalette(static_cast<Veil::Palette>(value));
	});
	auto colours = Card(content, fatr::veil_palette);
	colours.radio(palette, 0, fatr::veil_palette_style);
	colours.radio(palette, 1, fatr::veil_palette_lavender);
	colours.radio(palette, 2, fatr::veil_palette_violet);
	colours.radio(palette, 3, fatr::veil_palette_amoled);
	colours.radio(palette, 4, fatr::veil_palette_midnight);
	colours.radio(palette, 5, fatr::veil_palette_sunset);
	Describe(content, fatr::veil_palette_desc);

	const auto icons = std::make_shared<Ui::RadiobuttonGroup>(
		options.iconPack());
	icons->setChangedCallback([=](int value) {
		Current().setIconPack(value);
		AskRestart(controller);
	});
	auto pack = Card(content, fatr::veil_icons);
	pack.radio(icons, 1, fatr::veil_icons_duo);
	pack.radio(icons, 2, fatr::veil_icons_line);
	pack.radio(icons, 3, fatr::veil_icons_bold);
	pack.radio(icons, 0, fatr::veil_icons_default);

	auto presets = Card(content, fatr::veil_presets);
	presets.button(fatr::veil_preset_minimal, [=] {
		ApplyMinimalLook(true);
		AskRestart(controller);
	}, &st::menuIconPalette);
	presets.button(fatr::veil_preset_full, [=] {
		ApplyMinimalLook(false);
		AskRestart(controller);
	}, &st::menuIconShowAll);

	const auto energy = std::make_shared<Ui::RadiobuttonGroup>(
		options.energyMode());
	energy->setChangedCallback([](int value) {
		Current().setEnergyMode(value);
	});
	auto saving = Card(content, fatr::veil_energy);
	saving.radio(energy, 0, fatr::veil_energy_off);
	saving.radio(energy, 1, fatr::veil_energy_partial);
	saving.radio(energy, 2, fatr::veil_energy_full);
	Describe(content, fatr::veil_energy_desc);

	const auto boost = std::make_shared<Ui::RadiobuttonGroup>(
		options.transferBoost());
	boost->setChangedCallback([=](int value) {
		Current().setTransferBoost(value);
		AskRestart(controller);
	});
	auto speed = Card(content, fatr::veil_speed);
	speed.radio(boost, 0, fatr::veil_speed_normal);
	speed.radio(boost, 1, fatr::veil_speed_fast);
	speed.radio(boost, 2, fatr::veil_speed_max);
	Describe(content, fatr::veil_speed_desc);
	auto sizes = Card(content, fatr::veil_sizes);
	sizes.slider(
		fatr::veil_text_size,
		12,
		18,
		13,
		options.messageTextSize(),
		[](int value) { Current().setMessageTextSize(value); });
	sizes.slider(
		fatr::veil_bubble_radius,
		6,
		16,
		16,
		options.bubbleRadius(),
		[](int value) { Current().setBubbleRadius(value); });
	sizes.slider(
		fatr::veil_card_radius,
		0,
		28,
		24,
		options.cardRadius(),
		[](int value) { Current().setCardRadius(value); });

	const auto density = std::make_shared<Ui::RadiobuttonGroup>(
		options.listDensity());
	density->setChangedCallback([](int value) {
		Current().setListDensity(value);
	});
	auto rows = Card(content, fatr::veil_density);
	rows.radio(density, 0, fatr::veil_density_compact);
	rows.radio(density, 1, fatr::veil_density_normal);
	rows.radio(density, 2, fatr::veil_density_spacious);
	rows.button(fatr::veil_apply_sizes, [] {
		::Core::Restart();
	}, &st::menuIconRestore);
	Describe(content, fatr::veil_sizes_desc);

	auto clean = Card(content, fatr::veil_clean);
	clean.toggle(
		fatr::veil_hide_badges,
		fatr::veil_hide_badges_desc,
		options.hidePremiumBadgesValue(),
		&Options::setHidePremiumBadges);
	clean.toggle(
		fatr::veil_hide_gift,
		fatr::veil_hide_gift_desc,
		options.hideGiftButtonValue(),
		&Options::setHideGiftButton);
	clean.toggle(
		fatr::veil_hide_admin,
		fatr::veil_hide_admin_desc,
		options.hideTopBarAdminValue(),
		&Options::setHideTopBarAdmin);

	auto menu = Card(content, fatr::veil_menu);
	menu.toggle(
		fatr::veil_menu_profile,
		options.menuProfileValue(),
		&Options::setMenuProfile);
	menu.toggle(
		fatr::veil_menu_bots,
		options.menuBotsValue(),
		&Options::setMenuBots);
	menu.toggle(
		fatr::veil_menu_create,
		options.menuCreateValue(),
		&Options::setMenuCreate);
	menu.toggle(
		fatr::veil_menu_contacts,
		options.menuContactsValue(),
		&Options::setMenuContacts);
	menu.toggle(
		fatr::veil_menu_calls,
		options.menuCallsValue(),
		&Options::setMenuCalls);
	menu.toggle(
		fatr::veil_menu_saved,
		options.menuSavedValue(),
		&Options::setMenuSaved);
	menu.toggle(
		fatr::veil_menu_wallet,
		options.menuWalletValue(),
		&Options::setMenuWallet);
	Describe(content, fatr::veil_menu_desc);

	Ui::ResizeFitChild(this, content);
}

// The panel.

VeilPanel::VeilPanel(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent(controller);
}

rpl::producer<QString> VeilPanel::title() {
	return fatr::veil_panel();
}

void VeilPanel::setupContent(
		not_null<Window::SessionController*> controller) {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	Ui::AddSkip(content);
	if (Veil::Panel::Allowed(&controller->session())) {
		auto number = Card(content);
		const auto field = number.input(
			fatr::veil_panel_phone(),
			fatr::veil_panel_phone_desc(),
			Current().panelPhone(),
			[](QString value) { Current().setPanelPhone(value); });
		field->setMaxLength(kMaxDeviceField);

		const auto items = Veil::Panel::Items();
		::FA::Ui::AddModernSectionHeader(content, fatr::veil_panel_items());
		for (auto i = 0; i != Veil::Panel::DesignsCount(); ++i) {
			const auto was = ranges::find(items, i, &Veil::Panel::Item::design);
			const auto shown = (was != end(items));
			const auto value = std::make_shared<int>(shown ? was->number : (i + 1));
			const auto on = std::make_shared<bool>(shown);
			auto card = Card(content);
			card.toggle(
				rpl::single(Veil::Panel::DesignName(i)),
				rpl::single(QString()),
				rpl::single(shown),
				[=](bool enabled) {
					*on = enabled;
					Veil::Panel::SetItem(i, enabled
						? std::make_optional(*value)
						: std::nullopt);
				});
			card.input(
				rpl::single(u"#"_q),
				nullptr,
				QString::number(*value),
				[=](QString text) {
					*value = std::max(text.toInt(), 1);
					if (*on) {
						Veil::Panel::SetItem(i, *value);
					}
				});
		}
		Describe(content, fatr::veil_panel_only_you);
	}
	Ui::ResizeFitChild(this, content);
}

// Plugins.

VeilPlugins::VeilPlugins(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent(controller);
}

rpl::producer<QString> VeilPlugins::title() {
	return fatr::veil_plugins();
}

void VeilPlugins::setupContent(
		not_null<Window::SessionController*> controller) {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	Ui::AddSkip(content);

	auto actions = Card(content, fatr::veil_plugins);
	actions.button(fatr::veil_plugins_install, [=] {
		FileDialog::GetOpenPath(
			this,
			fatr::veil_plugins_install(fatr::now),
			u"exteraGram plugin (*.plugin)"_q,
			crl::guard(this, [=](FileDialog::OpenResult &&result) {
				auto code = result.remoteContent;
				if (code.isEmpty() && !result.paths.isEmpty()) {
					auto file = QFile(result.paths.front());
					if (file.open(QIODevice::ReadOnly)) {
						code = file.readAll();
					}
				}
				if (!code.isEmpty()) {
					Veil::Plugins::Install(controller, code);
				}
			}));
	}, &st::menuIconAdd);	actions.button(fatr::veil_plugins_folder, [] {
		File::Launch(Veil::Plugins::Folder());
	}, &st::menuIconShowInFolder);
	actions.button(fatr::veil_plugins_reload, [] {
		Veil::Plugins::Reload();
	}, &st::menuIconRestore);
	Describe(content, fatr::veil_plugins_desc);

	const auto list = content->add(object_ptr<Ui::VerticalLayout>(content));
	FillPlugins(controller, list);

	// A plugin can change while its own row is still handling a click.
	Veil::Plugins::Changes() | rpl::on_next([=] {
		InvokeQueued(list, [=] { FillPlugins(controller, list); });
	}, list->lifetime());

	Ui::ResizeFitChild(this, content);
}

} // namespace Settings
