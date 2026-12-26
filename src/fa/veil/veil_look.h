/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#pragma once

#include "base/basic_types.h"
#include "ui/style/style_core.h"

#include <QtCore/QString>
#include <QtGui/QBrush>

class QPainter;

namespace FASettings {
class FASettings;
} // namespace FASettings

namespace Veil {

enum class Preset {
	Windows = 0,
	Mac = 1,
	Material = 2,
};

// Veilgram's own colours, they work with every style.
enum class Palette {
	Style = 0, // The colours of the style itself.
	Lavender = 1,
	Violet = 2,
	Amoled = 3,
	Midnight = 4,
	Sunset = 5,
};
void SwitchPalette(Palette palette);

// The preset this launch has started with. A new one needs a restart,
// because sizes and icons are filled only once.
[[nodiscard]] Preset CurrentPreset();

// Changes all the options that a preset consists of and its palette.
void SwitchPreset(Preset preset);

// Applies the palette of the preset on the very first launch.
void ApplyPresetTheme();
[[nodiscard]] QString DayThemePath();
[[nodiscard]] QString NightThemePath();
[[nodiscard]] QString FontFamily(const QString &custom);

// Applies the sizes from the settings. Call once, after the styles start.
void ApplyLook();

// Shapes. The numbers without a comment are in pixels at 100%.
[[nodiscard]] bool MaterialShapes();
[[nodiscard]] const style::font &RowFont();
[[nodiscard]] int RowHeight(int material);
[[nodiscard]] float64 CardGap();
[[nodiscard]] float64 CardInnerRadius(float64 material, float64 outer);
[[nodiscard]] int NavRowHeight();
[[nodiscard]] float64 NavMargin();
[[nodiscard]] float64 NavRadius(float64 height);

// False if the caller has to paint its own Material switch.
[[nodiscard]] bool PaintSwitch(
	QPainter &p,
	float64 x,
	float64 y,
	float64 toggled,
	float64 width,
	float64 height);

// The background of one row in the chats list.
void PaintChatRow(
	QPainter &p,
	const QRect &geometry,
	const QBrush &bg,
	const QBrush &listBg,
	bool active);
[[nodiscard]] bool ChatRowRipple();

} // namespace Veil