# Styles, Tor, encrypted chats and Python plugins. Loaded by patch.ps1.

$ai = '#include "fa/veil/veil_ai.h"'

# Styles: Windows 11, macOS, Material 3.
$cards = "$s\fa\ui\md3\fa_cards.cpp"
Add-Sweep $cards 'st::semiboldFont' 'Veil::RowFont()' 7
Add-Sweep $cards 'constexpr auto minH = (\d+);' 'const auto minH = Veil::RowHeight($1);' 4
Add-Edit $cards 'return hasSubtitle ? 68 : 56;' 'return Veil::RowHeight(hasSubtitle ? 68 : 56);'
Add-Edit $cards 'const auto topGap = (i == 0) ? 0.0 : 1.0;' 'const auto topGap = (i == 0) ? 0.0 : Veil::CardGap();'
Add-Edit $cards 'const auto bottomGap = (i == N - 1) ? 0.0 : 1.0;' 'const auto bottomGap = (i == N - 1) ? 0.0 : Veil::CardGap();'
Add-Edit "$s\fa\ui\md3\fa_switch.cpp" "#include `"fa/ui/md3/fa_switch.h`"`n" "#include `"fa/ui/md3/fa_switch.h`"`n$look`n"
Add-Edit "$s\fa\ui\md3\fa_switch.cpp" "`tPainterHighQualityEnabler hq(p);`n`n`tconst auto trackRadius" "`tif (Veil::PaintSwitch(p, x, y, toggled, switchWidth, switchHeight)) {`n`t`treturn;`n`t}`n`tPainterHighQualityEnabler hq(p);`n`n`tconst auto trackRadius"
$nav = "$s\fa\ui\md3\fa_nav_drawer.cpp"
Add-Edit $nav "#include `"fa/ui/md3/fa_nav_drawer.h`"`n" "#include `"fa/ui/md3/fa_nav_drawer.h`"`n$look`n"
Add-Edit $nav "constexpr auto kNavDrawerItemHeight = 50;`nconstexpr auto kPillMargin = 12.0;`n" ''
Add-Sweep $nav 'kNavDrawerItemHeight' 'Veil::NavRowHeight()' 2
Add-Sweep $nav 'kPillMargin' 'Veil::NavMargin()' 6
Add-Sweep $nav 'pillRect\.height\(\) / 2\.0' 'Veil::NavRadius(pillRect.height())' 2
Add-Edit "$s\fa\ui\md3\fa_top_bar.cpp" "#include `"fa/ui/md3/fa_top_bar.h`"`n" "#include `"fa/ui/md3/fa_top_bar.h`"`n$look`n"
Add-Edit "$s\fa\ui\md3\fa_top_bar.cpp" 'if (selectionMode) {' 'if (selectionMode || !Veil::MaterialShapes()) {'
$rows = "$s\dialogs\ui\dialogs_layout.cpp"
Add-Edit $rows "#include `"fa/settings/fa_settings.h`"`n" "#include `"fa/settings/fa_settings.h`"`n$look`n"
Add-Edit $rows "`tp.fillRect(geometry, bg);`n`tif (!(flags & Flag::TopicJumpRipple)) {" "`tVeil::PaintChatRow(p, geometry, bg, context.currentBg, context.active);`n`tif (Veil::ChatRowRipple() && !(flags & Flag::TopicJumpRipple)) {"
Add-Edit "$s\core\application.cpp" 'style::SetCustomFont(settings().customFontFamily());' 'style::SetCustomFont(Veil::FontFamily(settings().customFontFamily()));'

# Palettes. The two Material ones stay where they were.
$theme = "$s\window\themes\window_theme.cpp"
Add-Edit $theme "#include `"window/themes/window_theme.h`"`n" "#include `"window/themes/window_theme.h`"`n$look`n"
Add-Edit $theme "constexpr auto kNightThemeFile = `":/gui/Google Dark.tdesktop-theme`"_cs;`n" ''
Add-Edit $theme 'return kNightThemeFile.utf16();' 'return Veil::NightThemePath();'
Add-Edit $theme ': (newNightMode ? NightThemePath() : QString());' ': (newNightMode ? NightThemePath() : Veil::DayThemePath());'
Add-Edit $theme 'IsNightMode() ? NightThemePath() : QString(),' 'IsNightMode() ? NightThemePath() : Veil::DayThemePath(),'
$embedded = "$s\window\themes\window_themes_embedded.cpp"
Add-Edit $embedded "#include `"window/themes/window_themes_embedded.h`"`n" "#include `"window/themes/window_themes_embedded.h`"`n$look`n"
Add-Edit $embedded "constexpr auto kDayBaseFile = `":/gui/Google Day.tdesktop-theme`"_cs;`nconstexpr auto kNightBaseFile = `":/gui/Google Dark.tdesktop-theme`"_cs;`n" ''
Add-Edit $embedded "`t`tkNightBaseFile.utf16(),`n" "`t`tVeil::NightThemePath(),`n"
Add-Edit $embedded '(dark ? kNightBaseFile : kDayBaseFile).utf16(),' '(dark ? Veil::NightThemePath() : Veil::DayThemePath()),'
Add-Edit $embedded "std::vector<EmbeddedScheme> EmbeddedThemes() {`n" @'
std::vector<EmbeddedScheme> EmbeddedThemes() {
	const auto preset = Veil::CurrentPreset();
	const auto pick = [&](
			std::string_view material,
			std::string_view windows,
			std::string_view mac) {
		return style::ColorFromHex((preset == Veil::Preset::Windows)
			? windows
			: (preset == Veil::Preset::Mac)
			? mac
			: material);
	};

'@
Add-Edit $embedded @'
			qColor("fffcf5"),
			qColor("dfe6c4"),
			qColor("f3f3e7"),
			qColor("f3f3e7"),
			qColor("b9cf7a"),
			name(tr::lng_settings_theme_day),
			":/gui/Google Day.tdesktop-theme",
			qColor("b9cf7a")

'@ @'
			pick("fffcf5", "f3f3f3", "ffffff"),
			pick("dfe6c4", "e9e3ff", "007aff"),
			pick("f3f3e7", "ffffff", "e9e9eb"),
			pick("f3f3e7", "ffffff", "e9e9eb"),
			pick("b9cf7a", "5b3df0", "007aff"),
			name(tr::lng_settings_theme_day),
			Veil::DayThemePath(),
			pick("b9cf7a", "5b3df0", "007aff")

'@
Add-Edit $embedded @'
			qColor("1b1c17"),
			qColor("45483d"),
			qColor("30312b"),
			qColor("30312b"),
			qColor("b9cf7a"),
			name(tr::lng_settings_theme_tinted),
			":/gui/Google Dark.tdesktop-theme",
			qColor("b9cf7a")

'@ @'
			pick("1b1c17", "1a1a1a", "161617"),
			pick("45483d", "3b3070", "1f6feb"),
			pick("30312b", "2d2d2d", "2c2c2e"),
			pick("30312b", "2d2d2d", "2c2c2e"),
			pick("b9cf7a", "b4a0ff", "0a84ff"),
			name(tr::lng_settings_theme_tinted),
			Veil::NightThemePath(),
			pick("b9cf7a", "b4a0ff", "0a84ff")

'@
$old = '<file alias="Google Dark.tdesktop-theme">../../Google Dark.tdesktop-theme</file>'
Add-Edit "$t\Resources\qrc\telegram\telegram.qrc" $old ((@($old) + @('Windows Light', 'Windows Dark', 'Mac Light', 'Mac Dark', 'Veil Lavender', 'Veil Violet', 'Veil AMOLED', 'Veil Midnight', 'Veil Sunset' | ForEach-Object { "<file alias=`"$_.tdesktop-theme`">../../$_.tdesktop-theme</file>" })) -join "`n    ")

# The traffic lights of macOS and the Inter font, both live in lib_ui.
$title = "$ui\platform\ui_platform_window_title.cpp"
Add-Edit "$ui\platform\ui_platform_window_title.h" "class TitleControlsLayout;`n`nenum class HitTestResult {" "class TitleControlsLayout;`n`n// Red, yellow and green buttons on the left. Call before any window.`nvoid SetMacTitleButtons(bool enabled);`n[[nodiscard]] bool MacTitleButtons();`n`nenum class HitTestResult {"
Add-Edit $title "namespace Ui {`nnamespace Platform {`n" @'
namespace Ui {
namespace Platform {
namespace {

bool MacButtons = false;

class TrafficLight final : public AbstractButton {
public:
	TrafficLight(QWidget *parent, TitleControl control, int height)
	: AbstractButton(parent)
	, _control(control) {
		// Close is the first one and stands off the edge of the window.
		resize(control == TitleControl::Close ? 28 : 20, height);
	}

protected:
	void paintEvent(QPaintEvent *e) override {
		constexpr auto kSize = 12.;
		const auto color = (!window()->isActiveWindow() && !isOver())
			? QColor(127, 127, 127, 110)
			: (_control == TitleControl::Close)
			? QColor(255, 95, 87)
			: (_control == TitleControl::Minimize)
			? QColor(254, 188, 46)
			: QColor(40, 200, 64);
		const auto rect = QRectF(
			width() - 4. - kSize,
			(height() - kSize) / 2.,
			kSize,
			kSize);
		auto p = QPainter(this);
		p.setRenderHint(QPainter::Antialiasing);
		p.setPen(QPen(color.darker(112), 0.5));
		p.setBrush(isDown() ? color.darker(125) : color);
		p.drawEllipse(rect);
		if (!isOver()) {
			return;
		}
		const auto c = rect.center();
		p.setPen(QPen(QColor(0, 0, 0, 140), 1.2, Qt::SolidLine, Qt::RoundCap));
		if (_control == TitleControl::Close) {
			p.drawLine(c - QPointF(2.2, 2.2), c + QPointF(2.2, 2.2));
			p.drawLine(c + QPointF(-2.2, 2.2), c + QPointF(2.2, -2.2));
		} else {
			p.drawLine(c - QPointF(3., 0.), c + QPointF(3., 0.));
		}
		if (_control == TitleControl::Maximize) {
			p.drawLine(c - QPointF(0., 3.), c + QPointF(0., 3.));
		}
	}
	void onStateChanged(State was, StateChangeSource source) override {
		update();
	}

private:
	const TitleControl _control = TitleControl::Close;

};

} // namespace

void SetMacTitleButtons(bool enabled) {
	MacButtons = enabled;
}

bool MacTitleButtons() {
	return MacButtons;
}

'@
Add-Edit $title "`t`tconst style::WindowTitle &st) {`n`tconst auto make = [&](" "`t`tconst style::WindowTitle &st) {`n`tif (MacButtons) {`n`t`treturn object_ptr<TrafficLight>(parent, control, st.height);`n`t}`n`tconst auto make = [&]("
Add-Edit "$ui\platform\win\ui_window_title_win.cpp" "std::shared_ptr<TitleControlsLayout> TitleControlsLayout::Create() {`n" @'
std::shared_ptr<TitleControlsLayout> TitleControlsLayout::Create() {
	if (MacTitleButtons()) {
		return std::shared_ptr<TitleControlsLayout>(new TitleControlsLayout({
			.left = {
				TitleControls::Control::Close,
				TitleControls::Control::Minimize,
				TitleControls::Control::Maximize,
			}
		}));
	}

'@
Add-Edit "$t\lib_ui\fonts\fonts.qrc" '    <file>GoogleSansItalic.ttf</file>' "    <file>GoogleSansItalic.ttf</file>`n    <file>Inter-Regular.ttf</file>`n    <file>Inter-SemiBold.ttf</file>"
Add-Edit "$ui\style\style_core_font.cpp" "`tQFont::insertSubstitution(u`"Google Sans`"_q, u`"Vazirmatn UI NL`"_q);`n" "`tQFont::insertSubstitution(u`"Google Sans`"_q, u`"Vazirmatn UI NL`"_q);`n`tQFont::insertSubstitution(u`"Inter`"_q, u`"Vazirmatn UI NL`"_q);`n"

# No Last.fm, no badges of FAgram.
$cardsProfile = "$s\fa\ui\md3\fa_profile_cards.cpp"
Add-Sweep $cardsProfile '#include "fa/lastfm/[^\n]*\n' '' 4
Add-Edit $cardsProfile 'Fa::LastFm::StripBioTag(value.text)' 'value.text'
Add-Sweep $cardsProfile '(?s)::Ui::VerticalBlocks::Part MakeLastFmCard\(.*?\n\}\n' '' 1
Add-Sweep "$s\fa\ui\md3\fa_profile_cards.h" '(?s)\[\[nodiscard\]\] ::Ui::VerticalBlocks::Part MakeLastFmCard\(.*?\);\n' '' 1
Add-Sweep "$s\info\profile\info_profile_actions.cpp" '\t+_blocks\.add\(FAUi::MakeLastFmCard\([^\n]*\n' '' 1
$registry = "$s\fa\features\badges\badge_registry.cpp"
Add-Include $registry 'fa/features/badges/badge_registry.h' '#include "fa/veil/veil_people.h"'
Add-Sweep $registry '(?s)_fagramDevelopers\(\{\n.*?\n\}\)' '_fagramDevelopers({ Veil::kOwnerId })' 1
Add-Sweep $registry '(?s)_fagramOfficialChannels\(\{\n.*?\n\}\)' '_fagramOfficialChannels()' 1
Add-Sweep $registry '(?s)_fagramSupporters\(\{\n.*?\n\}\)' '_fagramSupporters({ Veil::kAdminId })' 1
$helpers = "$s\fa\features\badges\badge_helpers.cpp"
Add-Edit $helpers 'formatPopup(fatr::fa_fagram_developer_popup(fatr::now))' 'formatPopup(fatr::veil_badge_owner(fatr::now))'
Add-Edit $helpers 'formatPopup(fatr::fa_fagram_supporter_popup(fatr::now))' 'formatPopup(fatr::veil_badge_admin(fatr::now))'
$badge = "$s\info\profile\info_profile_badge.cpp"
Add-Include $badge 'info/profile/info_profile_badge.h' '#include "fa/veil/veil_brand.h"'
Add-Edit $badge "`t`tconst auto icon = (_content.badge == BadgeType::FAgramOfficial)`n`t`t`t? &st::infoFAgramOfficialBadge`n`t`t`t: &st::infoFAgramSupporterBadge;`n" "`t`tconst auto owner = (_content.badge == BadgeType::FAgramOfficial);`n`t`tconst auto size = Veil::BadgeSize(owner);`n"
Add-Edit $badge "`t`t_view->resize(icon->width() + skip, icon->height());" "`t`t_view->resize(size.width() + skip, size.height());"
Add-Edit $badge "`t`t`tif (_overrideSt) {`n`t`t`t`ticon->paint(p, skip, 0, badge->width(), _overrideSt->premiumFg->c);`n`t`t`t} else {`n`t`t`t`ticon->paint(p, skip, 0, badge->width());`n`t`t`t}" "`t`t`tVeil::PaintBadge(`n`t`t`t`tp,`n`t`t`t`tQRectF(QPointF(skip, 0.), QSizeF(size)),`n`t`t`t`towner);"

# Encrypted chats.
$api = "$s\apiwrap.cpp"
Add-Edit $api "`tconst auto history = message.action.history;`n`tconst auto peer = history->peer;`n`tconst auto &textWithTags = message.textWithTags;`n" "`tif (Veil::Crypt::SendSealed(message)) {`n`t`treturn;`n`t}`n`n`tconst auto history = message.action.history;`n`tconst auto peer = history->peer;`n`tconst auto &textWithTags = message.textWithTags;`n"
Add-Edit $api "void ApiWrap::saveDraftToCloudDelayed(not_null<Data::Thread*> thread) {`n" "void ApiWrap::saveDraftToCloudDelayed(not_null<Data::Thread*> thread) {`n`tif (Veil::Crypt::Enabled(thread->owningHistory()->peer)) {`n`t`treturn;`n`t}`n"
# Drafts are saved on the server as they are.
Add-Sweep $api '(mtpRequestId ApiWrap::savePreparedDraftToCloud\([^{]*\{\n)' "`$1`tif (Veil::Crypt::Enabled(thread->owningHistory()->peer)) {`n`t`treturn 0;`n`t}`n" 1
$refuse = "`$1`tif (Veil::Crypt::RefusesMedia(action.history->peer)) {`n`t`treturn;`n`t}`n"
Add-Sweep $api '(void ApiWrap::(?:sendFiles|sendFile|editMedia|sendVoiceMessage)\([^{]*\{\n)' $refuse 4
Add-Edit $api "`t`tSendAction action) {`n`tExpects(page != nullptr);`n" "`t`tSendAction action) {`n`tExpects(page != nullptr);`n`n`tif (Veil::Crypt::RefusesMedia(action.history->peer)) {`n`t`treturn;`n`t}`n"
Add-Include "$s\api\api_editing.cpp" 'api/api_editing.h' $crypt
Add-Edit "$s\api\api_editing.cpp" "`tconst auto text = textWithEntities.text;`n`tconst auto sentEntities = EntitiesToMTP(`n`t`tsession,`n`t`ttextWithEntities.entities,`n`t`tConvertOption::SkipLocal);`n`tconst auto media = item->media();`n" "`tconst auto sealed = Veil::Crypt::SealEdit(item, textWithEntities);`n`tconst auto text = sealed.text;`n`tconst auto sentEntities = EntitiesToMTP(`n`t`tsession,`n`t`tsealed.entities,`n`t`tConvertOption::SkipLocal);`n`tconst auto media = item->media();`n"
Add-Edit "$s\history\history_item.cpp" "#include `"fa/settings/fa_settings.h`"`n" "#include `"fa/settings/fa_settings.h`"`n$crypt`n"
Add-Edit "$s\history\history_item.cpp" "void HistoryItem::setText(TextWithEntities textWithEntities) {`n" @'
void HistoryItem::veilMarkDeleted() {
	const auto mark = QString::fromUtf8("\xF0\x9F\x97\x91 "); // U+1F5D1.
	if (_text.text.startsWith(mark)) {
		return;
	}
	auto text = _text;
	for (auto &entity : text.entities) {
		entity.shiftRight(int(mark.size()));
	}
	text.text = mark + text.text;
	setTextValue(std::move(text), true);
	invalidateChatListEntry();
}

void HistoryItem::veilRefreshText() {
	if (Veil::Crypt::IsSealed(_text.text)) {
		setText(base::take(_text));
		_history->owner().requestItemTextRefresh(this);
		invalidateChatListEntry();
	}
}

void HistoryItem::setText(TextWithEntities textWithEntities) {
	textWithEntities = Veil::Crypt::Open(this, std::move(textWithEntities));

'@
Add-Edit "$s\history\history_item.h" "`t[[nodiscard]] const TextWithEntities &originalText() const;`n" "`t[[nodiscard]] const TextWithEntities &originalText() const;`n`n`t// Opens a sealed text after the key of the chat has changed.`n`tvoid veilRefreshText();`n`n`t// The other side has deleted it, the option to keep such ones is on.`n`tvoid veilMarkDeleted();`n"
$preview = "$s\history\view\controls\history_view_webpage_processor.cpp"
Add-Edit $preview "#include `"fa/settings/fa_settings.h`"`n" "#include `"fa/settings/fa_settings.h`"`n$crypt`n"
Add-Edit $preview "`t`t&& _history->peer->amRestricted(ChatRestriction::EmbedLinks);`n" "`t`t&& (_history->peer->amRestricted(ChatRestriction::EmbedLinks)`n`t`t`t|| Veil::Crypt::Enabled(_history->peer));`n"
Add-Include "$s\ui\controls\compose_ai_button_factory.cpp" 'ui/controls/compose_ai_button_factory.h' $crypt
Add-Sweep "$s\ui\controls\compose_ai_button_factory.cpp" '(bool HasEnoughLinesForAi\([^{]*\{\n)' "`$1`tif (Veil::Crypt::HasAny()) {`n`t`treturn false;`n`t}`n" 1
$peerMenu = "$s\window\window_peer_menu.cpp"
Add-Edit $peerMenu "#include `"fa/utils/telegram_helpers.h`"`n" "#include `"fa/utils/telegram_helpers.h`"`n$plugins`n$crypt`n$ai`n#include `"fa_lang_auto.h`"`n"
Add-Edit $peerMenu "void Filler::fillHistoryActions() {`n`taddToggleMuteSubmenu(true);`n" @'
void Filler::fillHistoryActions() {
	addToggleMuteSubmenu(true);
	if (_peer && !_peer->isBroadcast() && !_peer->isSelf()) {
		const auto controller = _controller;
		const auto peer = not_null<PeerData*>(_peer);
		_addAction(fatr::veil_crypt_menu(fatr::now), [=] {
			Veil::Crypt::ShowBox(controller, peer);
		}, &st::menuIconLock);
	}
	if (_peer && !Veil::Crypt::Enabled(_peer)) {
		const auto controller = _controller;
		const auto peer = _peer;
		_addAction(fatr::veil_ai(fatr::now), [=] {
			Veil::Ai::Show(controller, peer);
		}, &st::menuIconBot);
	}
	if (_peer) {
		Veil::Plugins::FillChatMenu(_addAction, _peer);
	}

'@

# Plugins in the menu and .plugin files in chats.
Add-Edit "$s\window\window_main_menu.cpp" "#include `"fa/ui/md3/fa_nav_drawer.h`"`n" "#include `"fa/ui/md3/fa_nav_drawer.h`"`n$plugins`n$ai`n#include `"fa_lang_auto.h`"`n"
Add-Edit "$s\window\window_main_menu.cpp" "`taddAction(`n`t`ttr::lng_menu_settings(),`n" "`taddAction(`n`t`tfatr::veil_ai(),`n`t`t{ &st::menuIconBot }`n`t)->setClickedCallback([=] {`n`t`tVeil::Ai::Show(controller);`n`t});`n`tfor (const auto &item : Veil::Plugins::DrawerItems()) {`n`t`taddAction(`n`t`t`trpl::single(item.text),`n`t`t`t{ &st::menuIconCustomize }`n`t`t)->setClickedCallback(item.clicked);`n`t}`n`taddAction(`n`t`ttr::lng_menu_settings(),`n"
$open = "$s\data\data_document_resolver.cpp"
Add-Edit $open "#include `"fa/settings/fa_settings.h`"`n" "#include `"fa/settings/fa_settings.h`"`n$plugins`n"
Add-Edit $open "`tif (document->isFaConfig() && media->loaded(true)) {`n" @'
	if (controller
		&& document->filename().endsWith(u".plugin"_q, Qt::CaseInsensitive)
		&& media->loaded(true)) {
		auto bytes = media->bytes();
		if (bytes.isEmpty() && !location.isEmpty() && location.accessEnable()) {
			auto f = QFile(location.name());
			if (f.open(QIODevice::ReadOnly)) {
				bytes = f.readAll();
			}
			location.accessDisable();
		}
		if (!bytes.isEmpty()) {
			Veil::Plugins::Install(controller, bytes);
			return;
		}
	}
	if (document->isFaConfig() && media->loaded(true)) {

'@

# Tor has to be there before the accounts connect.
Add-Edit "$s\core\application.cpp" "`trefreshGlobalProxy(); // Depends on app settings being read.`n" "`trefreshGlobalProxy(); // Depends on app settings being read.`n`tVeil::Tor::Start();`n`tVeil::Demo::Prepare();`n"
Add-Edit "$s\core\application.cpp" "`t_private->proxyRotation = nullptr;`n`t_domain->finish();`n" "`t_private->proxyRotation = nullptr;`n`t_domain->finish();`n`tVeil::Tor::Stop();`n"

# Speed and energy.
$power = '#include "fa/veil/veil_power.h"'
$download = "$s\storage\download_manager_mtproto.cpp"
Add-Include $download 'storage/download_manager_mtproto.h' $power
Add-Edit $download "constexpr auto kStartWaitedInSession = 4 * kDownloadPartSize;`n" ''
Add-Edit $download "constexpr auto kStartSessionsCount = 1;`n" ''
Add-Sweep $download '\bkStartWaitedInSession\b' '(Veil::DownloadStartParts() * kDownloadPartSize)' 1
Add-Sweep $download '\bkStartSessionsCount\b' 'Veil::DownloadStartSessions()' 3
Add-Include "$s\storage\file_upload.cpp" 'storage/file_upload.h' $power
Add-Edit "$s\storage\file_upload.cpp" 'callOnce(kUploadRequestInterval)' 'callOnce(Veil::UploadInterval())'
Add-Edit "$s\core\application.cpp" "`t`tif (playing) {`n`t`t`tMTP::details::pause();" "`t`tif (Veil::InstantNetwork()) {`n`t`t`treturn;`n`t`t} else if (playing) {`n`t`t`tMTP::details::pause();"
Add-Edit "$s\core\application.cpp" "`tstyle::ShortAnimationPlaying(`n" "`tVeil::StartEnergy(appDeactivatedValue(), _lifetime);`n`tVeil::StartCaptureGuard(_lifetime);`n`n`tstyle::ShortAnimationPlaying(`n"
Add-Edit "$s\ui\power_saving.h" "`treturn ForceAll() || (Current() & flag);`n" "`t// Partial saving in Veilgram: everything decorative.`n`tif (FASettings::FASettings::getInstance().energyMode() == 1`n`t`t&& flag != kAnimations`n`t`t&& flag != kCalls) {`n`t`treturn true;`n`t}`n`treturn ForceAll() || (Current() & flag);`n"
Add-Edit "$s\ui\power_saving.h" "[[nodiscard]] rpl::producer<> Changes();`n" "[[nodiscard]] rpl::producer<> Changes();`nvoid Refresh();`n"
Add-Edit "$s\ui\power_saving.cpp" "rpl::producer<> Changes() {`n" "void Refresh() {`n`tEvents.fire({});`n}`n`nrpl::producer<> Changes() {`n"

# Muted words and screen recording.
$item = "$s\history\history_item.cpp"
Add-Include $item 'history/history_item.h' '#include "fa/veil/veil_privacy.h"'
Add-Edit $item "const auto textWithEntities = isBlocked ? _blockMsg : _originalMsg;`n`t`t`tsetText(textWithEntities);" "const auto textWithEntities = isBlocked`n`t`t`t`t? _blockMsg`n`t`t`t`t: out()`n`t`t`t`t? _originalMsg`n`t`t`t`t: Veil::CoverMutedWords(_originalMsg);`n`t`t`tsetText(textWithEntities);"
Add-Edit $item "const auto textWithEntities = isBlocked ? _blockMsg : _originalMsg;`n`t`t`tsetText(_media" "const auto textWithEntities = isBlocked`n`t`t`t`t? _blockMsg`n`t`t`t`t: out()`n`t`t`t`t? _originalMsg`n`t`t`t`t: Veil::CoverMutedWords(_originalMsg);`n`t`t`tsetText(_media"
Add-Include "$s\core\application.cpp" 'core/application.h' '#include "fa/veil/veil_privacy.h"'

# Messages deleted by the other side.
Add-Edit "$s\data\data_session.cpp" "#include `"fa/settings/fa_settings.h`"`n" "#include `"fa/settings/fa_settings.h`"`n$power`n"
Add-Edit "$s\data\data_session.cpp" "`t`tif (list && i != list->end()) {`n`t`t`tconst auto history = i->second->history();`n`t`t`ttoDestroy" "`t`tif (list && i != list->end()) {`n`t`t`tif (Veil::KeepsDeleted(i->second)) {`n`t`t`t`tcontinue;`n`t`t`t}`n`t`t`tconst auto history = i->second->history();`n`t`t`ttoDestroy"
Add-Edit "$s\data\data_session.cpp" "`t`tif (const auto item = nonChannelMessage(messageId.v)) {`n`t`t`tconst auto history = item->history();`n`t`t`ttoDestroy" "`t`tif (const auto item = nonChannelMessage(messageId.v)) {`n`t`t`tif (Veil::KeepsDeleted(item)) {`n`t`t`t`tcontinue;`n`t`t`t}`n`t`t`tconst auto history = item->history();`n`t`t`ttoDestroy"
Add-Edit "$t\Resources\qrc\telegram\telegram.qrc" '<file alias="ru.json">../../langs/fa/ru.json</file>' "<file alias=`"ru.json`">../../langs/fa/ru.json</file>`n    <file alias=`"be.json`">../../langs/fa/be.json</file>"

# Cards behind the rows of every settings page in the Material style.
$buttons = "$ui\widgets\buttons"
Add-Edit "$buttons.h" "#include <cstddef>`n#include <memory>`n" "#include <QtGui/QPainterPath>`n`n#include <cstddef>`n#include <memory>`n#include <optional>`n"
Add-Edit "$buttons.h" "class ToggleView;`n`nclass LinkButton : public AbstractButton {" "class ToggleView;`n`n// The shape of a row that stands on a card painted by its page, in the`n// coordinates of the row. Empty: the row paints its own background.`nvoid SetRowShapeMethod(`n`tFn<std::optional<QPainterPath>(const QWidget*)> method);`n`nclass LinkButton : public AbstractButton {"
Add-Edit "$buttons.cpp" "namespace Ui {`nnamespace {`n`n[[nodiscard]] bool IsInsideCard(" "namespace Ui {`nnamespace {`n`nFn<std::optional<QPainterPath>(const QWidget*)> RowShapeMethod;`n`n[[nodiscard]] std::optional<QPainterPath> RowShape(const QWidget *row) {`n`treturn RowShapeMethod ? RowShapeMethod(row) : std::nullopt;`n}`n`n[[nodiscard]] bool IsInsideCard("
Add-Edit "$buttons.cpp" "SettingsButton::~SettingsButton() = default;`n" "SettingsButton::~SettingsButton() = default;`n`nvoid SetRowShapeMethod(`n`t`tFn<std::optional<QPainterPath>(const QWidget*)> method) {`n`tRowShapeMethod = std::move(method);`n}`n"
Add-Edit "$buttons.cpp" "`tif (IsInsideCard(this)) {`n`t`treturn;`n`t}`n`tconst auto color = over ? _st.textBgOver : _st.textBg;`n" "`tif (IsInsideCard(this)) {`n`t`treturn;`n`t} else if (const auto shape = RowShape(this)) {`n`t`tif (over) {`n`t`t`tPainterHighQualityEnabler hq(p);`n`t`t`tp.fillPath(*shape, _st.textBgOver->b);`n`t`t}`n`t`treturn;`n`t}`n`tconst auto color = over ? _st.textBgOver : _st.textBg;`n"
Add-Edit "$buttons.cpp" "`treturn RippleAnimation::RectMask(size());`n}`n`nvoid SettingsButton::paintText(" "`tif (const auto shape = RowShape(this)) {`n`t`treturn RippleAnimation::MaskByDrawer(size(), false, [&](QPainter &p) {`n`t`t`tPainterHighQualityEnabler hq(p);`n`t`t`tp.fillPath(*shape, Qt::white);`n`t`t});`n`t}`n`treturn RippleAnimation::RectMask(size());`n}`n`nvoid SettingsButton::paintText("
$divider = "$ui\widgets\box_content_divider"
Add-Edit "$divider.h" "class BoxContentDivider : public Ui::RpWidget {" "// The divider keeps its place but is not painted.`nvoid SetDividerHiddenMethod(Fn<bool(const QWidget*)> method);`n`nclass BoxContentDivider : public Ui::RpWidget {"
Add-Edit "$divider.cpp" "namespace Ui {`n`nBoxContentDivider::BoxContentDivider(" "namespace Ui {`nnamespace {`n`nFn<bool(const QWidget*)> HiddenMethod;`n`n} // namespace`n`nvoid SetDividerHiddenMethod(Fn<bool(const QWidget*)> method) {`n`tHiddenMethod = std::move(method);`n}`n`nBoxContentDivider::BoxContentDivider("
Add-Edit "$divider.cpp" "`tQPainter p(this);`n`n`tp.fillRect(e->rect(), _st.bg);`n" "`tif (HiddenMethod && HiddenMethod(this)) {`n`t`treturn;`n`t}`n`tQPainter p(this);`n`n`tp.fillRect(e->rect(), _st.bg);`n"
$check = "$ui\widgets\checkbox"
Add-Edit "$check.h" "class ToggleView : public AbstractCheckView {" "// Paints simple switches instead of the usual ones.`nvoid SetTogglePaintMethod(`n`tFn<void(QPainter&, const QRectF&, float64)> method);`n`nclass ToggleView : public AbstractCheckView {"
Add-Edit "$check.cpp" "void ToggleView::setStyle(const style::Toggle &st) {`n" "static Fn<void(QPainter&, const QRectF&, float64)> TogglePaintMethod;`n`nvoid SetTogglePaintMethod(`n`t`tFn<void(QPainter&, const QRectF&, float64)> method) {`n`tTogglePaintMethod = std::move(method);`n}`n`nvoid ToggleView::setStyle(const style::Toggle &st) {`n"
Add-Edit "$check.cpp" "`tleft += _st->border;`n`ttop += _st->border;`n`n`tPainterHighQualityEnabler hq(p);`n`tauto toggled = currentAnimationValue();`n" "`tif (TogglePaintMethod && !_locked && !_st->xsize) {`n`t`tconst auto size = getSize();`n`t`tconst auto rect = style::rtlrect(`n`t`t`tleft,`n`t`t`ttop,`n`t`t`tsize.width(),`n`t`t`tsize.height(),`n`t`t`touterWidth);`n`t`tTogglePaintMethod(p, QRectF(rect), currentAnimationValue());`n`t`treturn;`n`t}`n`tleft += _st->border;`n`ttop += _st->border;`n`n`tPainterHighQualityEnabler hq(p);`n`tauto toggled = currentAnimationValue();`n"
$common = "$s\settings\settings_common.cpp"
Add-Include $common 'settings/settings_common.h' '#include "fa/veil/veil_cards.h"'
Add-Edit $common ": _controller(controller) {`n}`n`nAbstractSection::~AbstractSection() = default;" ": _controller(controller) {`n`tVeil::SetupSectionCards(this);`n}`n`nAbstractSection::~AbstractSection() = default;"
Add-Edit "$s\core\application.cpp" "`tFAIcons::InitIconPack();`n" "`tFAIcons::InitIconPack();`n`tVeil::StartCards();`n"

# Our own icons: the drawings are replaced, the places stay.
$iconCore = "$ui\style\style_core_icon"
Add-Edit "$iconCore.h" "#include <vector>`n`nnamespace style {" "#include <QtCore/QByteArray>`n`n#include <vector>`n`nnamespace style {"
Add-Edit "$iconCore.h" "`t~MonoIcon() {`n`t}`n" "`t~MonoIcon() {`n`t}`n`n`t[[nodiscard]] const IconMask *mask() const {`n`t`treturn _mask;`n`t}`n"
Add-Edit "$iconCore.h" "`tint width() const;`n`tint height() const;`n`nprivate:`n`tvoid created();`n" "`tint width() const;`n`tint height() const;`n`n`t[[nodiscard]] const IconMask *singleMask() const {`n`t`treturn (_parts.size() == 1) ? _parts.front().mask() : nullptr;`n`t}`n`nprivate:`n`tvoid created();`n"
Add-Edit "$iconCore.h" "`tIcon withPalette(const style::palette &palette) const;`n" "`tIcon withPalette(const style::palette &palette) const;`n`n`t[[nodiscard]] const IconMask *singleMask() const {`n`t`treturn _data ? _data->singleMask() : nullptr;`n`t}`n"
Add-Edit "$iconCore.h" "void SetUseIconOverride(bool use);`n" "void SetUseIconOverride(bool use);`n`n// Another drawing for every icon made from the same file.`nvoid OverrideIconMask(const Icon &icon, QByteArray data);`n"
Add-Edit "$iconCore.cpp" "bool UseIconOverride = false;`n" "bool UseIconOverride = false;`nbase::flat_map<const IconMask*, QByteArray> RuntimeMasks;`n"
Add-Edit "$iconCore.cpp" "const uchar *IconMask::data() const {`n" "void OverrideIconMask(const Icon &icon, QByteArray data) {`n`tif (const auto mask = icon.singleMask()) {`n`t`tRuntimeMasks[mask] = std::move(data);`n`t}`n}`n`nconst uchar *IconMask::data() const {`n`tif (const auto i = RuntimeMasks.find(this); i != end(RuntimeMasks)) {`n`t`treturn reinterpret_cast<const uchar*>(i->second.constData());`n`t}`n"
Add-Edit "$iconCore.cpp" "int IconMask::size() const {`n" "int IconMask::size() const {`n`tif (const auto i = RuntimeMasks.find(this); i != end(RuntimeMasks)) {`n`t`treturn int(i->second.size());`n`t}`n"

# The QR code of the login.
$brand = '#include "fa/veil/veil_brand.h"'
$qr = "$s\intro\intro_qr.cpp"
Add-Include $qr 'intro/intro_qr.h' $brand
Add-Edit $qr "`t`tp.drawImage(QRect(QPoint(), qr.size()), qr);`n`t}`n`treturn result;" "`t`tp.drawImage(QRect(QPoint(), qr.size()), qr);`n`t}`n`treturn Veil::ColorizeQr(std::move(result));"
Add-Edit $qr 'return QColor(87, 101, 26);' 'return QColor(0x5b, 0x3d, 0xf0);'
Add-Edit $qr "`t`tconst auto radius = st::introQrBackgroundRadius;`n" ''
Add-Edit $qr "`t`tp.setBrush(Qt::white);`n`t`tp.drawRoundedRect(`n`t`t`tqr.marginsAdded({ skip, skip, skip, skip }),`n`t`t`tradius,`n`t`t`tradius);" "`t`tVeil::PaintQrCard(p, qr.marginsAdded({ skip, skip, skip, skip }));"
Add-Edit $qr "`t`tp.setBrush(QrActiveColor());`n`t`tp.setPen(Qt::NoPen);`n`t`tp.drawEllipse(QRect(QPoint(), size));`n`t`tst::introQrPlane.paintInCenter(p, QRect(QPoint(), size));" "`t`tVeil::PaintLogo(p, QRectF(QPointF(), QSizeF(size)), true);"

# Our sessions in the list of devices.
$sessions = "$s\settings\sections\settings_active_sessions.cpp"
Add-Include $sessions 'settings/sections/settings_active_sessions.h' $brand, '#include "config.h"'
Add-Edit $sessions "`tOther,`n};`n`nclass Row;" "`tOther,`n`tVeilgram,`n};`n`nclass Row;"
Add-Edit $sessions "`tconst auto apiId = entry.apiId;`n" "`tconst auto apiId = entry.apiId;`n`tif (apiId == int(ApiId)) {`n`t`treturn DeviceType::Veilgram;`n`t}`n"
Add-Edit $sessions "`t`tcase DeviceType::Other:`n`t`t`treturn { st::historyPeer4UserpicBg" "`t`tcase DeviceType::Other:`n`t`tcase DeviceType::Veilgram:`n`t`t`treturn { st::historyPeer4UserpicBg"
Add-Edit $sessions "`tcase DeviceType::Other: return st::sessionIconOther;`n" "`tcase DeviceType::Other: return st::sessionIconOther;`n`tcase DeviceType::Veilgram: return st::sessionIconOther;`n"
Add-Edit $sessions "`tif (IconBigForType(type)) {`n`t`treturn nullptr;" "`tif (type == DeviceType::Veilgram || IconBigForType(type)) {`n`t`treturn nullptr;"
Add-Edit $sessions "`tIconForType(type).paintInCenter(p, rect);`n`tp.end();" "`tif (type == DeviceType::Veilgram) {`n`t`tVeil::PaintLogo(p, QRectF(rect), true);`n`t} else {`n`t`tIconForType(type).paintInCenter(p, rect);`n`t}`n`tp.end();"
Add-Edit $sessions "`tif (const auto icon = IconBigForType(type)) {`n`t`ticon->paintInCenter(p, rect);" "`tif (type == DeviceType::Veilgram) {`n`t`tVeil::PaintLogo(p, QRectF(rect), true);`n`t} else if (const auto icon = IconBigForType(type)) {`n`t`ticon->paintInCenter(p, rect);"
$auths = "$s\api\api_authorizations.cpp"
Add-Include $auths 'api/api_authorizations.h' '#include "config.h"'
Add-Edit $auths "`tconst auto appName = isDesktop`n`t`t? u`"FAgram Desktop%1`"_q" "`tconst auto appName = (apiId == int(ApiId))`n`t`t? u`"Veilgram`"_q`n`t`t: isDesktop`n`t`t? u`"Telegram Desktop%1`"_q"
$private = "$s\mtproto\session_private.cpp"
Add-Edit $private '#include "mtproto/session_private.h"' "#include `"mtproto/session_private.h`"`n`n#include `"fa/veil/veil_drawings.h`""
Add-Sweep $private '(?s)\[\[nodiscard\]\] QString ComputeAppVersion\(\) \{\n.*?\n\}\n' "[[nodiscard]] QString ComputeAppVersion() {`n`treturn QString::fromLatin1(Veil::kVersion);`n}`n" 1

# The panel: what only the owner sees in their own profile.
$panel = '#include "fa/veil/veil_panel.h"'
$values = "$s\info\profile\info_profile_values.cpp"
Add-Include $values 'info/profile/info_profile_values.h' $panel
Add-Edit $values "`t`t`tUpdateFlag::PhoneNumber) | rpl::to_empty`n`t) | rpl::map([=] {`n`t`treturn tr::marked(Ui::FormatPhone(user->phone()));" "`t`t`tUpdateFlag::PhoneNumber) | rpl::to_empty,`n`t`tVeil::Panel::PhoneChanges()`n`t) | rpl::map([=] {`n`t`treturn tr::marked(Veil::Panel::Phone(`n`t`t`tuser,`n`t`t`tUi::FormatPhone(user->phone())));"
Add-Edit "$s\info\profile\info_profile_actions.cpp" "`t`t_blocks.add(makePersonalChannel(user));`n`t`t_blocks.addSeparator();`n" "`t`t_blocks.add(Veil::Panel::MakeProfileCard(user, _blocks.layout()));`n`t`t_blocks.add(makePersonalChannel(user));`n`t`t_blocks.addSeparator();`n"
Add-Include "$s\info\profile\info_profile_actions.cpp" 'info/profile/info_profile_actions.h' $panel

# Shared settings never carry anything personal, in both directions.
$store = "$s\fa\settings\fa_settings.cpp"
Add-Edit $store "QByteArray FASettings::exportSettingsJson() const {`n`tconst auto doc = QJsonDocument(saveToJson());" "[[nodiscard]] static QJsonObject WithoutPrivate(QJsonObject object) {`n`tfor (const auto key : {`n`t`t`t`"veil_device_invented`",`n`t`t`t`"veil_device_name`",`n`t`t`t`"veil_device_system`",`n`t`t`t`"veil_device_language`",`n`t`t`t`"veil_device_timezone`",`n`t`t`t`"veil_tor`",`n`t`t`t`"veil_tor_bridges`",`n`t`t`t`"veil_tor_country`",`n`t`t`t`"veil_allowed_domains`",`n`t`t`t`"veil_muted_words`",`n`t`t`t`"veil_enabled_plugins`",`n`t`t`t`"veil_panel_phone`",`n`t`t`t`"veil_panel_items`",`n`t`t}) {`n`t`tobject.remove(QLatin1String(key));`n`t}`n`treturn object;`n}`n`nQByteArray FASettings::exportSettingsJson() const {`n`tconst auto doc = QJsonDocument(WithoutPrivate(saveToJson()));"
Add-Edit $store "`tif (doc.isObject()) {`n`t`tloadFromJson(doc.object());`n`t`tvalidate();`n`t`tsave();`n`t`treturn true;" "`tif (doc.isObject()) {`n`t`tloadFromJson(WithoutPrivate(doc.object()));`n`t`tvalidate();`n`t`tsave();`n`t`treturn true;"

# Build files.
Add-Sweep $cmake ' +fa/lastfm/[^\n]*\n' '' 7
Add-Sweep $cmake ' +fa/settings_menu/sections/fa_lastfm\.(cpp|h)\n' '' 2
Add-Edit $cmake 'PROPERTIES OUTPUT_NAME fagram)' 'PROPERTIES OUTPUT_NAME Veilgram)'
# The common properties are set after the ones for Windows and would bring the old name back.
Add-Edit $cmake 'OUTPUT_NAME ${output_name}' 'OUTPUT_NAME Veilgram'
Add-Edit $cmake "    fa/settings_menu/fa_settings_menu.cpp`n" ("    fa/settings_menu/fa_settings_menu.cpp`n    fa/settings/veil_settings.h`n    fa/veil/veil_bundled.h`n    fa/veil/veil_drawings.h`n" + (-join (Get-ChildItem "$own\src\fa\veil" -File | Sort-Object Name | ForEach-Object { "    fa/veil/$($_.Name)`n" })))
Add-Sweep "$s\boxes\about_box.cpp" 'https://github\.com/fagramdesktop/fadesktop(/blob/master/LICENSE)?' $homePage 2
Add-Edit "$s\core\application.cpp" 'https://fagramdesktop.github.io/fadesktop/changelog/' "$homePage/releases"

# The name in every place where it can be seen: called after the edits above.
function Rename-App($files) {
	$paths = @{}
	foreach ($f in $files.Keys) { $paths[[IO.Path]::GetFullPath($f)] = $f }
	$count = 0
	$sources = Get-ChildItem $s -Recurse -File -Include *.cpp, *.h | Where-Object FullName -notmatch '\\(linux|mac|test|_other|lastfm)\\'
	$texts = @(Get-ChildItem "$t\Resources\langs" -Recurse -File -Include *.strings, *.json) + @(Get-Item "$t\Resources\winrc\Telegram.rc")
	foreach ($file in @($sources) + $texts) {
		$f = $paths[$file.FullName] ?? $file.FullName
		$text = $files[$f] ?? (Read-Text $f)
		if (-not $text.Contains('FAgram')) { continue }
		$new = [regex]::Replace($text, '"[^"\n]*FAgram[^"\n]*"', {
			param($m)
			$m.Value.Replace('https://t.me/FAgramDesktop', $homePage).Replace('https://t.me/FAgramChat/11', "$homePage/issues").Replace('FAgram Desktop', 'Veilgram').Replace('FAgramDesktop', 'Veilgram').Replace('FAgram4ik', 'Veilgram').Replace('FAgram', 'Veilgram')
		})
		if ($new -ne $text) { $files[$f] = $new; $count++ }
	}
	"renamed in $count files"
}
