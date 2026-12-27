/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#include "fa/veil/veil_panel.h"

#include "data/data_user.h"
#include "fa/settings/fa_settings.h"
#include "fa/ui/md3/fa_cards.h"
#include "fa/veil/veil_people.h"
#include "fa_lang_auto.h"
#include "main/main_session.h"
#include "ui/painter.h"
#include "ui/rp_widget.h"
#include "ui/style/style_core.h"
#include "ui/widgets/labels.h"
#include "ui/wrap/slide_wrap.h"
#include "ui/wrap/vertical_layout.h"
#include "styles/style_basic.h"
#include "styles/style_widgets.h"

namespace Veil::Panel {
namespace {

constexpr auto kTileWidth = 104;
constexpr auto kTileHeight = 124;
constexpr auto kTileSkip = 8;
constexpr auto kMaxNumber = 999999;

struct Design {
	const char *name = nullptr;
	uint32 center = 0;
	uint32 edge = 0;
	uint32 light = 0;
	uint32 shade = 0;
};

constexpr Design kDesigns[] = {
	{ "Veil", 0x8b6cff, 0x34209e, 0xffffff, 0xc9baff },
	{ "Aurora", 0x3fd6b0, 0x0c4a63, 0xf2fff9, 0x9ff0d8 },
	{ "Ember", 0xff9a5a, 0x8c1f2d, 0xfff4e6, 0xffc48f },
	{ "Frost", 0x9ad8ff, 0x2557a7, 0xffffff, 0xcdeaff },
	{ "Rose", 0xff8fb8, 0x7a1f5c, 0xfff0f6, 0xffc0d8 },
	{ "Onyx", 0x4a4a58, 0x0f0f14, 0xf5d68a, 0xb58b3a },
};

[[nodiscard]] FASettings::FASettings &Options() {
	return FASettings::FASettings::getInstance();
}

[[nodiscard]] QColor Color(uint32 value) {
	return QColor::fromRgb(QRgb(0xff000000U | value));
}

void PaintLetter(
		QPainter &p,
		const QRectF &rect,
		const QColor &left,
		const QColor &right) {
	const auto width = rect.width() * 0.24;
	const auto inner = rect.marginsRemoved(
		{ width / 2., width / 2., width / 2., width / 2. });
	const auto bottom = QPointF(inner.center().x(), inner.bottom());
	p.setPen(QPen(right, width, Qt::SolidLine, Qt::RoundCap));
	p.drawLine(inner.topRight(), bottom);
	p.setPen(QPen(left, width, Qt::SolidLine, Qt::RoundCap));
	p.drawLine(inner.topLeft(), bottom);
}

void PaintTile(QPainter &p, const QRectF &rect, const Item &item) {
	const auto &design = kDesigns[item.design];
	const auto radius = float64(style::ConvertScale(18));
	auto hq = PainterHighQualityEnabler(p);

	auto back = QRadialGradient(
		rect.center() - QPointF(0., rect.height() * 0.12),
		rect.height() * 0.75);
	back.setColorAt(0., Color(design.center));
	back.setColorAt(1., Color(design.edge));
	p.setPen(Qt::NoPen);
	p.setBrush(back);
	p.drawRoundedRect(rect, radius, radius);

	const auto light = Color(design.light);
	const auto shade = Color(design.shade);
	const QPointF places[] = {
		{ 0.14, 0.12 }, { 0.5, 0.07 }, { 0.86, 0.12 }, { 0.09, 0.4 },
		{ 0.91, 0.4 }, { 0.16, 0.66 }, { 0.84, 0.66 },
	};
	const auto small = rect.width() * 0.1;
	p.setOpacity(0.22);
	for (const auto &place : places) {
		PaintLetter(
			p,
			QRectF(
				rect.x() + rect.width() * place.x() - small / 2.,
				rect.y() + rect.height() * place.y() - small / 2.,
				small,
				small),
			light,
			shade);
	}
	p.setOpacity(1.);

	const auto big = rect.width() * 0.44;
	PaintLetter(
		p,
		QRectF(
			rect.center().x() - big / 2.,
			rect.y() + rect.height() * 0.2,
			big,
			big),
		light,
		shade);

	p.setPen(light);
	p.setFont(st::semiboldFont);
	const auto line = float64(st::semiboldFont->height);
	p.drawText(
		QRectF(
			rect.x(),
			rect.bottom() - 2 * line - style::ConvertScale(6),
			rect.width(),
			line),
		Qt::AlignCenter,
		QString::fromLatin1(design.name));
	p.setFont(st::normalFont);
	p.setPen(shade);
	p.drawText(
		QRectF(
			rect.x(),
			rect.bottom() - line - style::ConvertScale(7),
			rect.width(),
			line),
		Qt::AlignCenter,
		'#' + QString::number(item.number));
}

class Tiles final : public Ui::RpWidget {
public:
	explicit Tiles(QWidget *parent) : RpWidget(parent) {
	}

	void setItems(std::vector<Item> items) {
		_items = std::move(items);
		if (width() > 0) {
			resizeToWidth(width());
		}
		update();
	}

protected:
	int resizeGetHeight(int newWidth) override {
		const auto columns = columnsFor(newWidth);
		const auto rows = (int(_items.size()) + columns - 1) / columns;
		return rows * style::ConvertScale(kTileHeight + kTileSkip);
	}

	void paintEvent(QPaintEvent *e) override {
		auto p = QPainter(this);
		const auto columns = columnsFor(width());
		for (auto i = 0; i != int(_items.size()); ++i) {
			PaintTile(p, QRectF(
				(i % columns) * style::ConvertScale(kTileWidth + kTileSkip),
				(i / columns) * style::ConvertScale(kTileHeight + kTileSkip),
				style::ConvertScale(kTileWidth),
				style::ConvertScale(kTileHeight)), _items[i]);
		}
	}

private:
	[[nodiscard]] static int columnsFor(int width) {
		const auto skip = style::ConvertScale(kTileSkip);
		return std::max(
			(width + skip) / (style::ConvertScale(kTileWidth) + skip),
			1);
	}

	std::vector<Item> _items;

};

} // namespace

bool Allowed(not_null<Main::Session*> session) {
	const auto id = (long long)(session->userId().bare);
	return (id == kOwnerId) || (id == kAdminId);
}

QString Phone(not_null<UserData*> user, const QString &real) {
	const auto shown = Options().panelPhone().trimmed();
	return (user->isSelf() && !shown.isEmpty() && Allowed(&user->session()))
		? shown
		: real;
}

rpl::producer<> PhoneChanges() {
	return Options().panelPhoneValue() | rpl::skip(1) | rpl::to_empty;
}

int DesignsCount() {
	return int(std::size(kDesigns));
}

QString DesignName(int design) {
	return QString::fromLatin1(kDesigns[design].name);
}

std::vector<Item> Items() {
	auto result = std::vector<Item>();
	for (const auto &part : Options().panelItems().split(',')) {
		const auto pair = part.split(':');
		if (pair.size() != 2) {
			continue;
		}
		const auto design = pair[0].toInt();
		const auto number = pair[1].toInt();
		if (design >= 0 && design < DesignsCount() && number > 0) {
			result.push_back({ design, std::min(number, kMaxNumber) });
		}
	}
	return result;
}

void SetItem(int design, std::optional<int> number) {
	auto items = Items();
	const auto i = ranges::find(items, design, &Item::design);
	if (!number) {
		if (i != end(items)) {
			items.erase(i);
		}
	} else if (i != end(items)) {
		i->number = std::clamp(*number, 1, kMaxNumber);
	} else {
		items.push_back({ design, std::clamp(*number, 1, kMaxNumber) });
	}
	auto parts = QStringList();
	for (const auto &item : items) {
		parts.push_back(u"%1:%2"_q.arg(item.design).arg(item.number));
	}
	Options().setPanelItems(parts.join(','));
}

Ui::VerticalBlocks::Part MakeProfileCard(
		not_null<UserData*> user,
		not_null<Ui::VerticalLayout*> parent) {
	auto wrap = object_ptr<Ui::SlideWrap<Ui::VerticalLayout>>(
		parent,
		object_ptr<Ui::VerticalLayout>(parent));
	const auto raw = wrap.data();
	raw->hide(anim::type::instant);
	if (user->isSelf() && Allowed(&user->session())) {
		const auto inner = raw->entity();
		::FA::Ui::AddModernSectionHeader(inner, fatr::veil_panel_items());
		const auto tiles = inner->add(
			object_ptr<Tiles>(inner),
			style::margins(16, 0, 16, 0));
		::FA::Ui::AddCardDescription(inner, fatr::veil_panel_only_you());
		Options().panelItemsValue(
		) | rpl::on_next([=] {
			auto items = Items();
			const auto shown = !items.empty();
			tiles->setItems(std::move(items));
			raw->toggle(shown, anim::type::instant);
		}, raw->lifetime());
	}
	return {
		.widget = std::move(wrap),
		.shown = raw->toggledValue(),
	};
}

} // namespace Veil::Panel
