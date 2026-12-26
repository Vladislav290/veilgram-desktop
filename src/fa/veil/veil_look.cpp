/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#include "fa/veil/veil_look.h"

#include "core/application.h"
#include "core/core_settings.h"
#include "fa/settings/fa_settings.h"
#include "ui/effects/animation_value.h"
#include "ui/painter.h"
#include "ui/platform/ui_platform_window_title.h"
#include "window/themes/window_theme.h"
#include "styles/style_basic.h"
#include "styles/style_chat.h"
#include "styles/style_dialogs.h"
#include "styles/style_layers.h"
#include "styles/style_widgets.h"

#include <QtGui/QFontDatabase>
#include <QtGui/QPainterPath>

namespace Veil {
namespace {

constexpr auto kDefaultTextSize = 13;
constexpr auto kDefaultBubbleRadius = 16;

[[nodiscard]] FASettings::FASettings &Options() {
	return FASettings::FASettings::getInstance();
}

// Generated style values are const references to plain globals. They are
// filled once, by style::StartManager(). Changing them right after that,
// before the first widget exists, restyles the whole app from one place.
template <typename Type>
[[nodiscard]] Type &Mutable(const Type &metric) {
	return const_cast<Type&>(metric);
}

[[nodiscard]] int Px(int value) {
	return style::ConvertScale(value);
}

struct ChatRow {
	int height = 0;
	int side = 0;
	int vertical = 0;
	int photo = 0;
	int skip = 0;
	int nameTop = 0;
	int textTop = 0;
};

void ApplyChatRow(const ChatRow &metrics) {
	const auto side = Px(metrics.side);
	const auto vertical = Px(metrics.vertical);
	const auto photo = Px(metrics.photo);
	const auto left = side + photo + Px(metrics.skip);

	auto &row = Mutable(st::defaultDialogRow);
	row.height = Px(metrics.height);
	row.padding = style::margins(side, vertical, side, vertical);
	row.photoSize = photo;
	row.nameLeft = left;
	row.nameTop = Px(metrics.nameTop);
	row.textLeft = left;
	row.textTop = Px(metrics.textTop);

	// Rows with folder tags or topics keep their own heights.
	const auto wide = {
		&Mutable(st::taggedDialogRow),
		&Mutable(st::forumDialogRow),
		&Mutable(st::taggedForumDialogRow),
	};
	for (const auto entry : wide) {
		entry->padding = row.padding;
		entry->photoSize = row.photoSize;
		entry->nameLeft = row.nameLeft;
		entry->textLeft = row.textLeft;
	}

	Mutable(st::dialogsRowHeight) = row.height;
	const auto buttonTop = row.textTop - Px(2);
	Mutable(st::dialogRowOpenBot).margin.setTop(buttonTop);
	Mutable(st::dialogRowOpenBotRecent).margin.setTop(buttonTop);
}

struct Corners {
	int box = 0;
	int button = 0;
	int large = 0;
	int small = 0;
};

void ApplyCorners(const Corners &corners) {
	Mutable(st::boxRadius) = Px(corners.box);
	Mutable(st::buttonRadius) = Px(corners.button);
	Mutable(st::roundRadiusLarge) = Px(corners.large);
	Mutable(st::roundRadiusSmall) = Px(corners.small);
}

// Everything but the palette.
void ApplyPresetOptions(Preset preset) {
	auto &options = Options();
	options.setPreset(int(preset));
	options.setUseMaterialIconPack(preset == Preset::Material);
	options.setAvatarShape(0);
	options.setRoundness(50);
	options.setMessageTextSize(kDefaultTextSize);
	switch (preset) {
	case Preset::Windows:
		options.setBubbleRadius(8);
		options.setCardRadius(8);
		options.setListDensity(1);
		break;
	case Preset::Mac:
		options.setBubbleRadius(14);
		options.setCardRadius(10);
		options.setListDensity(2);
		break;
	case Preset::Material:
		options.setBubbleRadius(kDefaultBubbleRadius);
		options.setCardRadius(24);
		options.setListDensity(1);
		break;
	}
}

[[nodiscard]] QString ThemePath(Preset preset, bool night) {
	const auto palette = static_cast<Palette>(Options().palette());
	if (palette != Palette::Style && !night) {
		return u":/gui/Veil Lavender.tdesktop-theme"_q;
	}
	switch (palette) {
	case Palette::Style: break;
	case Palette::Lavender:
	case Palette::Violet: return u":/gui/Veil Violet.tdesktop-theme"_q;
	case Palette::Amoled: return u":/gui/Veil AMOLED.tdesktop-theme"_q;
	case Palette::Midnight: return u":/gui/Veil Midnight.tdesktop-theme"_q;
	case Palette::Sunset: return u":/gui/Veil Sunset.tdesktop-theme"_q;
	}
	switch (preset) {
	case Preset::Windows: return night
		? u":/gui/Windows Dark.tdesktop-theme"_q
		: u":/gui/Windows Light.tdesktop-theme"_q;
	case Preset::Mac: return night
		? u":/gui/Mac Dark.tdesktop-theme"_q
		: u":/gui/Mac Light.tdesktop-theme"_q;
	case Preset::Material: break;
	}
	return night
		? u":/gui/Google Dark.tdesktop-theme"_q
		: u":/gui/Google Day.tdesktop-theme"_q;
}

void ApplyTheme(Preset preset) {
	Window::Theme::ApplyDefaultWithPath(
		ThemePath(preset, Window::Theme::IsNightMode()));
	Window::Theme::KeepApplied();
	Options().setPresetTheme(int(preset));
}

} // namespace

Preset CurrentPreset() {
	static const auto Result = static_cast<Preset>(Options().preset());
	return Result;
}

void SwitchPreset(Preset preset) {
	ApplyPresetOptions(preset);
	ApplyTheme(preset);

	// The traffic lights are painted in the app's own title bar.
	if (preset == Preset::Mac) {
		Core::App().settings().setNativeWindowFrame(false);
		Core::App().saveSettingsDelayed();
	}
}

void SwitchPalette(Palette palette) {
	Options().setPalette(int(palette));

	const auto night = (palette == Palette::Style)
		? Window::Theme::IsNightMode()
		: (palette != Palette::Lavender);
	if (night == Window::Theme::IsNightMode()) {
		ApplyTheme(CurrentPreset());
		return;
	}
	// The system would switch the mode back.
	if (Core::App().settings().systemDarkModeEnabled()) {
		Core::App().settings().setSystemDarkModeEnabled(false);
		Core::App().saveSettingsDelayed();
	}
	Window::Theme::ToggleNightMode(ThemePath(CurrentPreset(), night));
	Window::Theme::KeepApplied();
}

void ApplyPresetTheme() {
	if (Options().presetTheme() != int(CurrentPreset())) {
		ApplyTheme(CurrentPreset());
	}
}

QString DayThemePath() {
	return ThemePath(CurrentPreset(), false);
}

QString NightThemePath() {
	return ThemePath(CurrentPreset(), true);
}

QString FontFamily(const QString &custom) {
	if (!custom.isEmpty()) {
		return custom;
	}
	switch (CurrentPreset()) {
	case Preset::Windows: {
		const auto modern = u"Segoe UI Variable Text"_q;
		return QFontDatabase::hasFamily(modern) ? modern : u"Segoe UI"_q;
	}
	case Preset::Mac: return u"Inter"_q;
	case Preset::Material: break;
	}
	return QString();
}

void ApplyLook() {
	const auto &options = Options();
	const auto preset = CurrentPreset();

	Ui::Platform::SetMacTitleButtons(preset == Preset::Mac);

	if (preset == Preset::Windows) {
		ApplyCorners({ .box = 8, .button = 4, .large = 8, .small = 4 });
	} else if (preset == Preset::Mac) {
		ApplyCorners({ .box = 12, .button = 7, .large = 9, .small = 5 });
	}

	switch (options.listDensity()) {
	case 0: ApplyChatRow({
		.height = 52,
		.side = 10,
		.vertical = 6,
		.photo = 40,
		.skip = 11,
		.nameTop = 7,
		.textTop = 28,
	}); break;
	case 2: ApplyChatRow({
		.height = 72,
		.side = 12,
		.vertical = 10,
		.photo = 52,
		.skip = 12,
		.nameTop = 14,
		.textTop = 39,
	}); break;
	default: if (preset != Preset::Material) {
		// Rounded rows need some air on the sides.
		ApplyChatRow({
			.height = 62,
			.side = 14,
			.vertical = 9,
			.photo = 44,
			.skip = 12,
			.nameTop = 11,
			.textTop = 33,
		});
	} break;
	}

	if (const auto size = options.messageTextSize()
		; size != kDefaultTextSize) {
		auto &text = Mutable(st::messageTextStyle);
		text.font = style::font(
			Px(size),
			text.font->flags(),
			text.font->family());
	}

	if (const auto radius = options.bubbleRadius()
		; radius != kDefaultBubbleRadius) {
		Mutable(st::bubbleRadiusLarge) = Px(radius);
		Mutable(st::bubbleRadiusSmall) = Px(std::min(radius, 6));
		Mutable(st::msgFileThumbRadiusLarge) = Px(std::max(radius - 4, 4));
	}
}

bool MaterialShapes() {
	return CurrentPreset() == Preset::Material;
}

const style::font &RowFont() {
	return MaterialShapes() ? st::semiboldFont : st::normalFont;
}

int RowHeight(int material) {
	switch (CurrentPreset()) {
	case Preset::Windows: return material - 8;
	case Preset::Mac: return material - 14;
	case Preset::Material: break;
	}
	return material;
}

float64 CardGap() {
	switch (CurrentPreset()) {
	case Preset::Windows: return 0.5;
	case Preset::Mac: return 0.;
	case Preset::Material: break;
	}
	return 1.;
}

float64 CardInnerRadius(float64 material, float64 outer) {
	switch (CurrentPreset()) {
	case Preset::Windows: return std::min(outer, 3.);
	case Preset::Mac: return 0.;
	case Preset::Material: break;
	}
	return std::min(material, outer);
}

int NavRowHeight() {
	switch (CurrentPreset()) {
	case Preset::Windows: return 40;
	case Preset::Mac: return 36;
	case Preset::Material: break;
	}
	return 50;
}

float64 NavMargin() {
	switch (CurrentPreset()) {
	case Preset::Windows: return 5.;
	case Preset::Mac: return 10.;
	case Preset::Material: break;
	}
	return 12.;
}

float64 NavRadius(float64 height) {
	switch (CurrentPreset()) {
	case Preset::Windows: return 5.;
	case Preset::Mac: return 7.;
	case Preset::Material: break;
	}
	return height / 2.;
}

bool PaintSwitch(
		QPainter &p,
		float64 x,
		float64 y,
		float64 toggled,
		float64 width,
		float64 height) {
	const auto preset = CurrentPreset();
	if (preset == Preset::Material) {
		return false;
	}
	auto hq = PainterHighQualityEnabler(p);
	const auto mac = (preset == Preset::Mac);
	const auto w = mac ? 38. : 40.;
	const auto h = mac ? 22. : 20.;
	const auto track = QRectF(x + width - w, y + (height - h) / 2., w, h);
	const auto on = st::windowBgActive->c;
	if (mac) {
		auto off = st::windowSubTextFg->c;
		off.setAlphaF(0.35);
		p.setPen(Qt::NoPen);
		p.setBrush(anim::color(off, on, toggled));
		p.drawRoundedRect(track, h / 2., h / 2.);

		const auto size = h - 4.;
		const auto left = track.x() + 2. + (w - 4. - size) * toggled;
		const auto thumb = QRectF(left, track.y() + 2., size, size);
		p.setBrush(QColor(0, 0, 0, 40));
		p.drawEllipse(thumb.translated(0., 0.8));
		p.setBrush(Qt::white);
		p.drawEllipse(thumb);
		return true;
	}
	const auto inner = track.marginsRemoved({ 0.5, 0.5, 0.5, 0.5 });
	auto fill = on;
	fill.setAlphaF(toggled);
	p.setPen(QPen(anim::color(st::windowSubTextFg->c, on, toggled), 1.));
	p.setBrush(fill);
	p.drawRoundedRect(inner, inner.height() / 2., inner.height() / 2.);

	const auto size = 12.;
	const auto left = track.x() + 4. + (w - 8. - size) * toggled;
	p.setPen(Qt::NoPen);
	p.setBrush(anim::color(
		st::windowSubTextFg->c,
		st::activeButtonFg->c,
		toggled));
	p.drawEllipse(QRectF(left, track.y() + (h - size) / 2., size, size));
	return true;
}

void PaintChatRow(
		QPainter &p,
		const QRect &geometry,
		const style::color &bg,
		const style::color &listBg,
		bool active) {
	p.fillRect(geometry, listBg);
	if (bg == listBg) {
		return;
	}
	const auto preset = CurrentPreset();
	const auto material = (preset == Preset::Material);
	const auto side = material ? 6. : (preset == Preset::Mac) ? 8. : 4.;
	const auto vertical = material ? 2. : 1.;
	const auto radius = material ? 16. : (preset == Preset::Mac) ? 8. : 5.;
	const auto rect = QRectF(geometry).marginsRemoved(
		{ side, vertical, side, vertical });
	auto hq = PainterHighQualityEnabler(p);
	p.setPen(Qt::NoPen);
	p.setBrush(bg);
	p.drawRoundedRect(rect, radius, radius);

	// The accent mark of a selected item in Windows 11.
	if (active && preset == Preset::Windows) {
		const auto height = std::min(rect.height() / 3., 20.);
		p.setBrush(st::windowBgActive);
		p.drawRoundedRect(
			QRectF(
				rect.x(),
				rect.y() + (rect.height() - height) / 2.,
				3.,
				height),
			1.5,
			1.5);
	}
}

bool ChatRowRipple() {
	return false;
}

} // namespace Veil