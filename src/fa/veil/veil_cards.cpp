/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#include "fa/veil/veil_cards.h"

#include "boxes/peer_list_box.h"
#include "fa/ui/md3/fa_cards.h"
#include "fa/ui/md3/fa_switch.h"
#include "fa/veil/veil_look.h"
#include "settings/settings_common.h"
#include "ui/painter.h"
#include "ui/rp_widget.h"
#include "ui/style/style_core.h"
#include "ui/widgets/box_content_divider.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/checkbox.h"
#include "ui/widgets/labels.h"
#include "ui/wrap/padding_wrap.h"
#include "ui/wrap/vertical_layout.h"
#include "styles/style_settings.h"
#include "styles/style_widgets.h"

#include <QtGui/QPainterPath>

#include <typeinfo>

namespace Veil {
namespace {

using Position = ::FA::Ui::CardSegmentPosition;

constexpr auto kSide = 10;
constexpr auto kContentPadding = 8;
constexpr auto kWrapDepth = 4;

enum class Kind {
	Button,
	Content,
	Title,
	Border,
};

struct Row {
	Kind kind = Kind::Content;
	QRect rect;
};

struct Segment {
	QRect rect;
	bool button = false;
	Position position = Position::Single;
};

[[nodiscard]] const Settings::AbstractSection *FindSection(
		const QWidget *widget) {
	for (auto w = widget; w; w = w->parentWidget()) {
		if (const auto section = dynamic_cast<
				const Settings::AbstractSection*>(w)) {
			return section;
		}
	}
	return nullptr;
}

// Pages that already have cards of their own, or a big cover, are left as is.
[[nodiscard]] bool HasCards(not_null<const Settings::AbstractSection*> section) {
	constexpr auto kProperty = "veil_cards";
	const auto known = section->property(kProperty);
	if (known.isValid()) {
		return known.toBool();
	}
	auto result = !section->hasFlexibleTopBar();
	if (result) {
		for (const auto widget : section->findChildren<QWidget*>()) {
			if (widget->property("is_fa_card").toBool()) {
				result = false;
				break;
			}
		}
	}
	const_cast<Settings::AbstractSection*>(section.get())->setProperty(
		kProperty,
		result);
	return result;
}

[[nodiscard]] const QWidget *AsWidget(const QObject *object) {
	return object->isWidgetType()
		? static_cast<const QWidget*>(object)
		: nullptr;
}

[[nodiscard]] bool IsBorder(const QWidget *widget) {
	return dynamic_cast<const Ui::BoxContentDivider*>(widget)
		|| dynamic_cast<const Ui::DividerLabel*>(widget)
		|| dynamic_cast<const PeerListContent*>(widget);
}

[[nodiscard]] bool HoldsRows(const QWidget *widget, int depth = kWrapDepth) {
	if (dynamic_cast<const Ui::VerticalLayout*>(widget)) {
		return true;
	} else if (!depth || dynamic_cast<const Ui::AbstractButton*>(widget)) {
		return false;
	}
	for (const auto child : widget->children()) {
		if (const auto inner = AsWidget(child)) {
			if (IsBorder(inner)
				|| dynamic_cast<const Ui::SettingsButton*>(inner)
				|| HoldsRows(inner, depth - 1)) {
				return true;
			}
		}
	}
	return false;
}

// A label in a wrap that can hide it.
[[nodiscard]] bool IsLabel(const QWidget *widget, int depth = kWrapDepth) {
	if (dynamic_cast<const Ui::FlatLabel*>(widget)) {
		return true;
	} else if (!depth || (widget->children().size() != 1)) {
		return false;
	}
	const auto inner = AsWidget(widget->children().front());
	return inner && IsLabel(inner, depth - 1);
}

[[nodiscard]] bool IsSkip(const QWidget *widget) {
	return (typeid(*widget) == typeid(Ui::FixedHeightWidget))
		&& widget->children().isEmpty();
}

void Collect(
		const QWidget *parent,
		const QWidget *section,
		const QRect &clip,
		std::vector<Row> &rows) {
	for (const auto child : parent->children()) {
		const auto widget = AsWidget(child);
		if (!widget
			|| widget->isWindow()
			|| widget->isHidden()
			|| IsSkip(widget)) {
			continue;
		}
		const auto rect = clip.intersected(QRect(
			widget->mapTo(section, QPoint()),
			widget->size()));
		if (rect.isEmpty()) {
			continue;
		} else if (dynamic_cast<const Ui::SettingsButton*>(widget)) {
			rows.push_back({ Kind::Button, rect });
		} else if (IsBorder(widget)) {
			rows.push_back({ Kind::Border, rect });
		} else if (IsLabel(widget)) {
			rows.push_back({ Kind::Title, rect });
		} else if (HoldsRows(widget)) {
			Collect(widget, section, rect, rows);
		} else {
			rows.push_back({ Kind::Content, rect });
		}
	}
}

[[nodiscard]] std::vector<Segment> CollectSegments(
		not_null<const Settings::AbstractSection*> section) {
	auto rows = std::vector<Row>();
	Collect(section, section, section->rect(), rows);
	ranges::stable_sort(rows, ranges::less(), [](const Row &row) {
		return row.rect.top();
	});

	const auto padding = style::ConvertScale(kContentPadding);
	auto result = std::vector<Segment>();
	auto group = std::vector<Segment>();
	auto titled = false;
	const auto finish = [&] {
		const auto worth = titled
			|| ranges::contains(group, true, &Segment::button);
		if (worth && !group.empty()) {
			if (!group.back().button) {
				group.back().rect.setBottom(
					group.back().rect.bottom() + padding);
			}
			const auto count = int(group.size());
			for (auto i = 0; i != count; ++i) {
				group[i].position = (count == 1)
					? Position::Single
					: !i
					? Position::Top
					: (i + 1 == count)
					? Position::Bottom
					: Position::Middle;
				result.push_back(group[i]);
			}
		}
		group.clear();
		titled = false;
	};
	for (const auto &row : rows) {
		const auto center = row.rect.center();
		if (row.kind == Kind::Border || row.kind == Kind::Title) {
			finish();
			titled = (row.kind == Kind::Title);
			continue;
		}
		// A toggle over its button or a picture over a divider.
		const auto covered = ranges::any_of(rows, [&](const Row &other) {
			return (&other != &row)
				&& ((other.kind == Kind::Border)
					|| (other.kind == Kind::Button && &other < &row))
				&& other.rect.contains(center);
		});
		if (covered) {
			continue;
		}
		if (row.kind == Kind::Button) {
			if (!group.empty() && !group.back().button) {
				group.back().rect.setBottom(row.rect.top() - 1);
			}
			group.push_back({ row.rect, true });
		} else if (!group.empty() && !group.back().button) {
			group.back().rect = group.back().rect.united(row.rect);
		} else {
			auto rect = row.rect;
			rect.setTop(group.empty()
				? (rect.top() - padding)
				: (group.back().rect.bottom() + 1));
			group.push_back({ rect, false });
		}
	}
	finish();
	return result;
}

[[nodiscard]] QPainterPath SegmentPath(
		const Segment &segment,
		int sectionWidth) {
	const auto side = float64(style::ConvertScale(kSide));
	const auto first = (segment.position == Position::Top)
		|| (segment.position == Position::Single);
	const auto last = (segment.position == Position::Bottom)
		|| (segment.position == Position::Single);
	const auto gap = CardGap();
	const auto top = segment.rect.top() + (first ? 0. : gap);
	const auto bottom = segment.rect.top()
		+ segment.rect.height()
		- (last ? 0. : gap);
	return ::FA::Ui::MakeSegmentPath(
		QRectF(side, top, sectionWidth - 2 * side, bottom - top),
		segment.position);
}

[[nodiscard]] std::optional<QPainterPath> RowShape(const QWidget *row) {
	const auto section = FindSection(row);
	if (!section || !HasCards(section)) {
		return {};
	}
	const auto position = row->mapTo(section, QPoint());
	const auto center = QRect(position, row->size()).center();
	for (const auto &segment : CollectSegments(section)) {
		if (segment.rect.contains(center)) {
			return SegmentPath(
				segment,
				section->width()).translated(-position);
		}
	}
	return {};
}

} // namespace

void StartCards() {
	if (!MaterialShapes()) {
		return;
	}
	Ui::SetRowShapeMethod(RowShape);
	Ui::SetDividerHiddenMethod([](const QWidget *divider) {
		const auto section = FindSection(divider);
		return section && HasCards(section);
	});
	Ui::SetTogglePaintMethod([](
			QPainter &p,
			const QRectF &rect,
			float64 toggled) {
		::FA::Ui::PaintMd3Switch(
			p,
			rect.x(),
			rect.y(),
			toggled,
			rect.width(),
			rect.height());
	});
}

void SetupSectionCards(not_null<Settings::AbstractSection*> section) {
	if (!MaterialShapes()) {
		return;
	}
	const auto raw = section.get();
	raw->sizeValue() | rpl::on_next([=] {
		raw->update();
	}, raw->lifetime());
	raw->paintRequest() | rpl::on_next([=](QRect clip) {
		if (!HasCards(raw)) {
			return;
		}
		auto p = QPainter(raw);
		auto hq = PainterHighQualityEnabler(p);
		p.setPen(Qt::NoPen);
		p.setBrush(st::settingsThemeNotSupportedBg);
		for (const auto &segment : CollectSegments(raw)) {
			if (segment.rect.intersects(clip)) {
				p.drawPath(SegmentPath(segment, raw->width()));
			}
		}
	}, raw->lifetime());
}

} // namespace Veil
