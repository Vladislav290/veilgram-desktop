/*
This file is part of Veilgram,
an unofficial fork of FAgram Desktop.

For license and copyright information please follow this link:
https://github.com/fagramdesktop/fadesktop/blob/dev/LEGAL
*/
#include "fa/veil/veil.h"

#include "fa/settings/fa_settings.h"
#include "ui/style/style_core.h"
#include "styles/style_basic.h"
#include "styles/style_chat.h"
#include "styles/style_dialogs.h"
#include "styles/style_widgets.h"

namespace Veil {
namespace {

constexpr auto kDefaultTextSize = 13;
constexpr auto kDefaultBubbleRadius = 16;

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

} // namespace

void ApplyLook() {
	const auto &options = FASettings::FASettings::getInstance();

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
		Mutable(st::msgFileThumbRadiusLarge) = Px(std::max(radius - 4, 4));
	}
}

} // namespace Veil
