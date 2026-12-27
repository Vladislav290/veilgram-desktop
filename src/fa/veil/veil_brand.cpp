/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#include "fa/veil/veil_brand.h"

#include "fa/settings/fa_settings.h"
#include "fa/veil/veil_drawings.h"
#include "ui/painter.h"
#include "ui/style/style_core.h"
#include "styles/style_basic.h"
#include "styles/style_chat_helpers.h"
#include "styles/style_fa_styles.h"
#include "styles/style_menu_icons.h"

#include <QtGui/QPainterPath>
#include <QtSvg/QSvgRenderer>

namespace Veil {
namespace {

struct Drawing {
	const style::icon *icon = nullptr;
	int size = 0;
	const char *body = nullptr;
};

[[nodiscard]] QLinearGradient BrandGradient(const QRectF &rect) {
	auto result = QLinearGradient(rect.topLeft(), rect.bottomRight());
	result.setStops({
		{ 0., QColor(0x6b, 0x2f, 0xd9) },
		{ 0.5, QColor(0x4a, 0x2f, 0xd0) },
		{ 1., QColor(0x2a, 0x1a, 0x7e) },
	});
	return result;
}

} // namespace

void PaintLogo(QPainter &p, const QRectF &rect, bool round) {
	static auto Square = QSvgRenderer(QByteArray(kLogoSquare));
	static auto Round = QSvgRenderer(QByteArray(kLogoRound));
	auto hq = PainterHighQualityEnabler(p);
	(round ? Round : Square).render(&p, rect);
}

QImage ColorizeQr(QImage image) {
	const auto rect = QRectF(
		QPointF(),
		QSizeF(image.size()) / image.devicePixelRatio());
	auto p = QPainter(&image);
	p.setCompositionMode(QPainter::CompositionMode_Lighten);
	p.fillRect(rect, QBrush(BrandGradient(rect)));
	p.end();
	return image;
}

void PaintQrCard(QPainter &p, const QRect &rect) {
	const auto line = float64(style::ConvertScale(3));
	const auto radius = float64(style::ConvertScale(22));
	const auto outer = QRectF(rect);
	auto hq = PainterHighQualityEnabler(p);
	p.setPen(Qt::NoPen);
	p.setBrush(BrandGradient(outer));
	p.drawRoundedRect(outer, radius, radius);
	p.setBrush(Qt::white);
	p.drawRoundedRect(
		outer.marginsRemoved({ line, line, line, line }),
		radius - line,
		radius - line);
}

QSize BadgeSize(bool owner) {
	const auto &font = st::semiboldFont;
	const auto height = font->height + style::ConvertScale(4);
	const auto text = owner ? u"OWNER"_q : u"ADMIN"_q;
	return QSize(height + font->width(text) + height / 2, height);
}

void PaintBadge(QPainter &p, const QRectF &rect, bool owner) {
	const auto height = rect.height();
	auto hq = PainterHighQualityEnabler(p);

	auto back = QLinearGradient(rect.topLeft(), rect.bottomRight());
	back.setColorAt(0., owner ? QColor(0xa8, 0x7b, 0xff) : QColor(0x2f, 0xd0, 0xb4));
	back.setColorAt(1., owner ? QColor(0x5b, 0x3d, 0xf0) : QColor(0x1f, 0x78, 0xd8));
	p.setPen(Qt::NoPen);
	p.setBrush(back);
	p.drawRoundedRect(rect, height / 2., height / 2.);

	// The upper half is lighter, like glass.
	auto shine = QLinearGradient(rect.topLeft(), rect.bottomLeft());
	shine.setColorAt(0., QColor(255, 255, 255, 70));
	shine.setColorAt(0.55, QColor(255, 255, 255, 0));
	p.setBrush(shine);
	p.drawRoundedRect(rect, height / 2., height / 2.);

	// A crown or a shield on a 18x18 grid.
	auto sign = QPainterPath();
	if (owner) {
		sign.moveTo(2.5, 5.);
		sign.lineTo(6., 8.2);
		sign.lineTo(9., 3.);
		sign.lineTo(12., 8.2);
		sign.lineTo(15.5, 5.);
		sign.lineTo(14.2, 13.5);
		sign.lineTo(3.8, 13.5);
		sign.closeSubpath();
	} else {
		sign.moveTo(9., 2.5);
		sign.lineTo(14.5, 4.6);
		sign.lineTo(14.5, 8.8);
		sign.cubicTo(14.5, 12.2, 12.2, 14.4, 9., 15.7);
		sign.cubicTo(5.8, 14.4, 3.5, 12.2, 3.5, 8.8);
		sign.lineTo(3.5, 4.6);
		sign.closeSubpath();
	}
	const auto scale = (height * 0.72) / 18.;
	p.save();
	p.translate(rect.x() + height * 0.24, rect.y() + height * 0.14);
	p.scale(scale, scale);
	p.fillPath(sign, owner ? QColor(0xff, 0xe0, 0x8a) : QColor(Qt::white));
	p.restore();

	p.setPen(Qt::white);
	p.setFont(st::semiboldFont);
	p.drawText(
		rect.marginsRemoved({ height * 0.98, 0., height * 0.3, 0. }),
		Qt::AlignCenter,
		owner ? u"OWNER"_q : u"ADMIN"_q);
}

void ApplyIcons() {
	const auto badge = [](const char *hole) -> QByteArray {
		return "SVG:<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"18\""
			" height=\"18\" viewBox=\"0 0 18 18\"><path fill=\"#fff\""
			" fill-rule=\"evenodd\" d=\"M9 1a8 8 0 1 0 0 16a8 8 0 1 0 0-16z"
			+ QByteArray(hole)
			+ "\"/></svg>";
	};
	style::internal::OverrideIconMask(
		st::dialogsFAgramOfficialIcon.icon,
		badge("M4.8 6.2l2.2 1.800l2-3.200l2 3.200l2.200-1.800l-0.9 5.800h-6.600z"));
	style::internal::OverrideIconMask(
		st::dialogsFAgramSupporterIcon.icon,
		badge("M9 4.200l4 1.500v3c0 2.600-1.600 4.300-4 5.300c-2.400-1-4-2.700-4-5.300v-3z"));

	const auto pack = FASettings::FASettings::getInstance().iconPack();
	if (!pack) {
		return;
	}
	// 1 has two tones, 2 is thin, 3 is bold.
	const auto fill = QByteArray((pack == 1)
		? "fill=\"#fff\" fill-opacity=\"0.28\""
		: "fill=\"none\"");
	const auto width = QByteArray((pack == 1)
		? "1.7"
		: (pack == 2)
		? "1.4"
		: "2.3");
	const Drawing drawings[] = {
		VEIL_ICON_DRAWINGS
	};
	for (const auto &drawing : drawings) {
		const auto size = QByteArray::number(drawing.size);
		const auto shift = QByteArray::number((drawing.size - 24) / 2);
		style::internal::OverrideIconMask(
			*drawing.icon,
			"SVG:<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" + size
				+ "\" height=\"" + size
				+ "\" viewBox=\"0 0 " + size + ' ' + size
				+ "\"><g transform=\"translate(" + shift + ' ' + shift
				+ ")\" fill=\"none\" stroke=\"#fff\" stroke-width=\"" + width
				+ "\" stroke-linecap=\"round\" stroke-linejoin=\"round\">"
				+ QByteArray(drawing.body).replace("@", fill)
				+ "</g></svg>");
	}
}

} // namespace Veil
