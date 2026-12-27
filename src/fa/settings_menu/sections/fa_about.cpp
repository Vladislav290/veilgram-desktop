/*
This file is part of FAgram Desktop,
the unofficial desktop client based on Telegram Desktop.

For license and copyright information please follow this link:
https://github.com/fagramdesktop/fadesktop/blob/dev/LEGAL
*/

#include "fa/settings_menu/sections/fa_about.h"
#include "fa/veil/veil_drawings.h"
#include "fa/ui/md3/fa_cards.h"
#include "fa/ui/md3/svg_assets.h"
#include "fa/veil/veil_look.h"
#include "fa/fa_version.h"
#include "fa_lang_auto.h"

#include "boxes/about_box.h"
#include "core/application.h"
#include "core/file_utilities.h"
#include "lang_auto.h"
#include "settings/settings_common.h"
#include "ui/basic_click_handlers.h"
#include "ui/effects/animation_value.h"
#include "ui/painter.h"
#include "ui/rect.h"
#include "ui/rp_widget.h"
#include "ui/vertical_list.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/labels.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_session_controller.h"
#include "styles/style_boxes.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"
#include "styles/style_settings.h"

#include <QtGui/QImage>
#include <QtGui/QPainter>
#include <QtSvg/QSvgRenderer>

namespace Settings {
namespace {

const auto kSourceUrl = u"https://github.com/Vladislav290/veilgram-desktop"_q;

void RenderSvgShape(
		QPainter &p,
		std::string_view svgData,
		const QRectF &rect,
		const QColor &color) {
	const auto colorName = color.name().toUtf8();
	auto data = QByteArray::fromRawData(svgData.data(), svgData.size()).trimmed();
	data.replace("#FFFFFF", colorName);
	data.replace("#ffffff", colorName);
	data.replace("#D0BCFF", colorName);
	data.replace("#d0bcff", colorName);
	data.replace("#E3E3E3", colorName);
	data.replace("#e3e3e3", colorName);

	auto renderer = QSvgRenderer(data);
	renderer.render(&p, rect);
}

class AboutLogoWidget final : public Ui::RpWidget {
public:
	explicit AboutLogoWidget(QWidget *parent) : RpWidget(parent) {
		resize(width(), 230);
	}

	int resizeGetHeight(int newWidth) override {
		return 230;
	}

protected:
	void paintEvent(QPaintEvent *e) override {
		Painter p(this);
		PainterHighQualityEnabler hq(p);

		constexpr auto logoSize = 128;
		const auto cx = width() / 2.0;
		const auto cy = height() / 2.0;
		if (Veil::MaterialShapes()) {
			constexpr auto outerSize = 176.0;
			RenderSvgShape(p, fa::svg::material_shape2, QRectF(
				cx - outerSize / 2.0,
				cy - outerSize / 2.0,
				outerSize,
				outerSize), st::settingsThemeNotSupportedBg->c);
		}
		static const auto logo = QImage(u":/gui/art/logo_256.png"_q);
		p.drawImage(QRectF(
			cx - logoSize / 2.0,
			cy - logoSize / 2.0,
			logoSize,
			logoSize), logo);
	}
};
class AboutCardWidget final : public Ui::RpWidget {
public:
	explicit AboutCardWidget(QWidget *parent);

	int resizeGetHeight(int newWidth) override;

protected:
	void paintEvent(QPaintEvent *e) override;
	void resizeEvent(QResizeEvent *e) override;

private:
	static constexpr auto kPaddingLeft = 18;
	static constexpr auto kPaddingRight = 18;
	static constexpr auto kPaddingTop = 16;
	static constexpr auto kPaddingBottom = 18;
	static constexpr auto kSpacingTitle = 4;
	static constexpr auto kSpacingVersion = 8;

	void updatePositions(int w);

	object_ptr<Ui::FlatLabel> _appTitle;
	object_ptr<Ui::FlatLabel> _versionLabel;
	object_ptr<Ui::FlatLabel> _descLabel;
};

AboutCardWidget::AboutCardWidget(QWidget *parent)
: RpWidget(parent)
, _appTitle(
	this,
	rpl::single(u"Veilgram"_q),
	st::boxTitle)
, _versionLabel(
	this,
	rpl::single(QString::fromLatin1(Veil::kVersion)),
	st::boxDividerLabel)
, _descLabel(
	this,
	rpl::single(fatr::veil_about(fatr::now)),
	st::boxDividerLabel) {
	_appTitle->setTextColorOverride(st::windowFg->c);
	_versionLabel->setTextColorOverride(st::windowSubTextFg->c);
	_descLabel->setTextColorOverride(st::windowSubTextFg->c);

	_versionLabel->setClickHandlerFilter([=](const auto &...) {
		File::OpenUrl(Core::App().changelogLink());
		return true;
	});

	rpl::combine(
		_appTitle->heightValue(),
		_versionLabel->heightValue(),
		_descLabel->heightValue()
	) | rpl::on_next([=] {
		const auto w = width();
		if (w > 0) {
			const auto h = resizeGetHeight(w);
			if (height() != h) {
				resize(w, h);
			}
		}
	}, lifetime());
}

int AboutCardWidget::resizeGetHeight(int newWidth) {
	if (newWidth <= 0) {
		return height();
	}
	const auto contentWidth = std::max(1, newWidth - kPaddingLeft - kPaddingRight);
	_appTitle->resizeToWidth(contentWidth);
	_versionLabel->resizeToWidth(contentWidth);
	_descLabel->resizeToWidth(contentWidth);

	return kPaddingTop
		+ _appTitle->height()
		+ kSpacingTitle
		+ _versionLabel->height()
		+ kSpacingVersion
		+ _descLabel->height()
		+ kPaddingBottom;
}

void AboutCardWidget::resizeEvent(QResizeEvent *e) {
	RpWidget::resizeEvent(e);
	updatePositions(width());
}

void AboutCardWidget::updatePositions(int w) {
	if (w <= 0) {
		return;
	}
	const auto contentWidth = std::max(1, w - kPaddingLeft - kPaddingRight);
	_appTitle->resizeToWidth(contentWidth);
	_versionLabel->resizeToWidth(contentWidth);
	_descLabel->resizeToWidth(contentWidth);

	auto y = kPaddingTop;
	_appTitle->moveToLeft(kPaddingLeft, y, w);
	y += _appTitle->height() + kSpacingTitle;

	_versionLabel->moveToLeft(kPaddingLeft, y, w);
	y += _versionLabel->height() + kSpacingVersion;

	_descLabel->moveToLeft(kPaddingLeft, y, w);
}

void AboutCardWidget::paintEvent(QPaintEvent *e) {
	Painter p(this);
	PainterHighQualityEnabler hq(p);
	p.setPen(Qt::NoPen);
	p.setBrush(st::settingsThemeNotSupportedBg);
	const auto r = QRectF(0.5, 0.5, width() - 1.0, height() - 1.0);
	p.drawPath(FA::Ui::MakeSegmentPath(r, FA::Ui::CardSegmentPosition::Single, 24.0, 4.0));
}

} // namespace

FAAbout::FAAbout(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent(controller);
}

rpl::producer<QString> FAAbout::title() {
	return tr::lng_menu_about();
}

void FAAbout::setupLogo(not_null<Ui::VerticalLayout*> container) {
	container->add(
		object_ptr<AboutLogoWidget>(container),
		style::margins(0, 8, 0, 8));
}

void FAAbout::setupAbout(
		not_null<Ui::VerticalLayout*> container,
		not_null<Window::SessionController*> controller) {
	FA::Ui::AddModernSectionHeader(container, tr::lng_menu_about());

	container->add(
		object_ptr<AboutCardWidget>(container),
		style::margins(16, 0, 16, 8));
}

void FAAbout::setupLinks(
		not_null<Ui::VerticalLayout*> container,
		not_null<Window::SessionController*> controller) {
	FA::Ui::AddModernSectionHeader(container, fatr::fa_links());
	const auto card = FA::Ui::CreateCardContainer(container, 0, 8);

	FA::Ui::AddCardButton(
		card,
		fatr::fa_source_code(),
		[=] { UrlClickHandler::Open(kSourceUrl); },
		&st::menuIconLink,
		rpl::single(u"GitHub"_q),
		false);
	FA::Ui::AddCardDivider(card);
	FA::Ui::AddCardButton(
		card,
		fatr::veil_about_issue(),
		[=] { UrlClickHandler::Open(kSourceUrl + u"/issues"_q); },
		&st::menuIconReport);
}
void FAAbout::setupFooter(not_null<Ui::VerticalLayout*> container) {
	Ui::AddSkip(container, 8);
	const auto label = container->add(
		object_ptr<Ui::FlatLabel>(
			container,
			fatr::veil_about_thanks(),
			st::boxDividerLabel),
		style::margins(16, 8, 16, 24),
		style::al_top);
	label->setTextColorOverride(st::windowSubTextFg->c);
}

void FAAbout::setupContent(not_null<Window::SessionController*> controller) {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);

	setupLogo(content);
	setupAbout(content, controller);
	setupLinks(content, controller);
	setupFooter(content);

	Ui::ResizeFitChild(this, content);
}

} // namespace Settings
