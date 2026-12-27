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
Add-Sweep "$s\fa\features\badges\badge_registry.cpp" '(?s)\(\{\n.*?\n\}\)' '()' 3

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

# Build files.
Add-Sweep $cmake ' +fa/lastfm/[^\n]*\n' '' 7
Add-Sweep $cmake ' +fa/settings_menu/sections/fa_lastfm\.(cpp|h)\n' '' 2
Add-Edit $cmake 'PROPERTIES OUTPUT_NAME fagram)' 'PROPERTIES OUTPUT_NAME Veilgram)'
# The common properties are set after the ones for Windows and would bring the old name back.
Add-Edit $cmake 'OUTPUT_NAME ${output_name}' 'OUTPUT_NAME Veilgram'
Add-Edit $cmake "    fa/settings_menu/fa_settings_menu.cpp`n" ("    fa/settings_menu/fa_settings_menu.cpp`n    fa/settings/veil_settings.h`n    fa/veil/veil_bundled.h`n" + (-join (Get-ChildItem "$own\src\fa\veil" -File | Sort-Object Name | ForEach-Object { "    fa/veil/$($_.Name)`n" })))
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
