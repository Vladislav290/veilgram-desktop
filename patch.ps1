# Applies Veilgram's edits to a clean FAgram Desktop 2.6.2 tree (tdesktop 7.4.7).
# Each anchor must occur exactly once. Usage: patch.ps1 -Root <repo root>
#
# edits.ps1         styles, Tor, encrypted chats, plugins
# src               new C++ files, copied over Telegram/SourceFiles
# assets            icons, palettes, fonts
# strings.*.json    texts of the settings
# plugins           appear in the plugins folder on the first launch
param([Parameter(Mandatory)][string]$Root)
$ErrorActionPreference = 'Stop'
$own = $PSScriptRoot
$homePage = 'https://github.com/Vladislav290/veilgram-desktop'
$t = "$Root\Telegram"
$s = "$t\SourceFiles"
$mg = '#include "fa/settings/veil_settings.h"'
$veil = '#include "fa/veil/veil.h"'
$plugins = '#include "fa/veil/veil_plugins.h"'
$shield = '#include "fa/veil/veil_shield.h"'
$device = '#include "fa/veil/veil_device.h"'
$look = '#include "fa/veil/veil_look.h"'
$tor = '#include "fa/veil/veil_tor.h"'
$crypt = '#include "fa/veil/veil_crypt.h"'
$ui = "$t\lib_ui\ui"
$edits = [Collections.Generic.List[object]]::new()
function Add-Edit($file, $old, $new) { $edits.Add(@($file, $old, $new)) }
function Add-Include($file, $header, $lines) {
	Add-Edit $file "#include `"$header`"`n`n" "#include `"$header`"`n`n$($lines -join "`n")`n"
}
# Replaces every match, their number is checked.
$sweeps = [Collections.Generic.List[object]]::new()
function Add-Sweep($file, $pattern, $new, $count) { $sweeps.Add(@($file, $pattern, $new, $count)) }
function Read-Text($file) { [IO.File]::ReadAllText($file).Replace("`r`n", "`n") }

Add-Include "$s\apiwrap.cpp" 'apiwrap.h' $mg, $plugins, $crypt
Add-Include "$s\api\api_updates.cpp" 'api/api_updates.h' $mg
Add-Include "$s\api\api_send_progress.cpp" 'api/api_send_progress.h' $mg
Add-Include "$s\api\api_views.cpp" 'api/api_views.h' $mg
Add-Include "$s\api\api_read_metrics.cpp" 'api/api_read_metrics.h' $mg
Add-Include "$s\data\data_histories.cpp" 'data/data_histories.h' $mg
Add-Include "$s\data\data_stories.cpp" 'data/data_stories.h' $mg
Add-Include "$s\data\data_replies_list.cpp" 'data/data_replies_list.h' $mg
Add-Include "$s\data\data_saved_sublist.cpp" 'data/data_saved_sublist.h' $mg
Add-Include "$s\media\player\media_player_listen_tracker.cpp" 'media/player/media_player_listen_tracker.h' $mg
Add-Include "$s\calls\calls_call.cpp" 'calls/calls_call.h' $mg, $veil
Add-Include "$s\chat_helpers\emoji_interactions.cpp" 'chat_helpers/emoji_interactions.h' $mg
Add-Include "$s\core\application.cpp" 'core/application.h' $veil, $device, $plugins, $look, $tor, '#include "fa/veil/veil_brand.h"', '#include "fa/veil/veil_cards.h"', '#include "fa/veil/veil_demo.h"', '#include "fa/veil/veil_power.h"'
Add-Include "$s\core\core_settings.cpp" 'core/core_settings.h' $device
Add-Include "$s\core\current_geo_location.cpp" 'core/current_geo_location.h' $veil
Add-Include "$s\core\file_utilities.cpp" 'core/file_utilities.h' $veil
Add-Include "$s\core\click_handler_types.cpp" 'core/click_handler_types.h' $veil
Add-Include "$s\storage\file_download_web.cpp" 'storage/file_download_web.h' $veil
Add-Include "$s\storage\storage_account.cpp" 'storage/storage_account.h' $veil
Add-Include "$s\inline_bots\bot_attach_web_view.cpp" 'inline_bots/bot_attach_web_view.h' $veil, $shield
Add-Include "$s\iv\iv_instance.cpp" 'iv/iv_instance.h' $veil
Add-Include "$s\iv\markdown\iv_markdown_embed_overlay.cpp" 'iv/markdown/iv_markdown_embed_overlay.h' $veil
Add-Include "$s\ui\controls\location_picker.cpp" 'ui/controls/location_picker.h' $veil
Add-Include "$s\mtproto\mtp_instance.cpp" 'mtproto/mtp_instance.h' $device
Add-Include "$s\mtproto\session_private.cpp" 'mtproto/session_private.h' $device
Add-Include "$s\mtproto\special_config_request.cpp" 'mtproto/special_config_request.h' $veil
Add-Include "$s\lang\translate_provider.cpp" 'lang/translate_provider.h' $veil
Add-Include "$s\api\api_bot.cpp" 'api/api_bot.h' $shield
Add-Include "$s\boxes\url_auth_box.cpp" 'boxes/url_auth_box.h' $shield
Add-Include "$s\storage\localimageloader.cpp" 'storage/localimageloader.h' $mg, $shield
Add-Include "$s\main\main_session.cpp" 'main/main_session.h' $mg
Add-Include "$s\history\history_widget.cpp" 'history/history_widget.h' $mg
Add-Include "$s\history\view\controls\history_view_compose_controls.cpp" 'history/view/controls/history_view_compose_controls.h' $mg
Add-Include "$s\history\view\history_view_top_bar_widget.cpp" 'history/view/history_view_top_bar_widget.h' $mg
Add-Include "$s\window\window_main_menu.cpp" 'window/window_main_menu.h' $mg
Add-Edit "$s\fa\utils\telegram_helpers.cpp" "#include `"fa/settings/fa_settings.h`"`n" "#include `"fa/settings/fa_settings.h`"`n$mg`n"
Add-Edit "$s\fa\ui\md3\fa_cards.cpp" "#include `"fa/ui/md3/fa_slider.h`"`n" "#include `"fa/ui/md3/fa_slider.h`"`n#include `"fa/settings/fa_settings.h`"`n$look`n"
Add-Edit "$s\history\history_inner_widget.cpp" "#include `"fa/features/context_menu/fa_context_menu.h`"`n" "#include `"fa/features/context_menu/fa_context_menu.h`"`n$plugins`n"
Add-Edit "$s\history\view\history_view_context_menu.cpp" "#include `"fa/features/context_menu/fa_context_menu.h`"`n" "#include `"fa/features/context_menu/fa_context_menu.h`"`n$plugins`n"

# Read receipts.
Add-Edit "$s\data\data_histories.cpp" "`tExpects(state.willReadTill > state.sentReadTill);`n" @'
	Expects(state.willReadTill > state.sentReadTill);

	if (MG::GhostRead()) {
		state.willReadTill = 0;
		state.willReadWhen = 0;
		return;
	}
'@
Add-Edit "$s\data\data_replies_list.cpp" "`t_readRequestId = api->request(MTPmessages_ReadDiscussion(" "`tif (MG::GhostRead()) {`n`t`treturn;`n`t}`n`t_readRequestId = api->request(MTPmessages_ReadDiscussion("
Add-Edit "$s\data\data_saved_sublist.cpp" "`t_readRequestId = api->request(MTPmessages_ReadSavedHistory(" "`tif (MG::GhostRead()) {`n`t`treturn;`n`t}`n`t_readRequestId = api->request(MTPmessages_ReadSavedHistory("
Add-Edit "$s\apiwrap.cpp" "`t`tif (!item->markContentsRead(true) || !item->isRegular()) {`n`t`t`tcontinue;" "`t`tif (!item->markContentsRead(true)`n`t`t`t|| !item->isRegular()`n`t`t`t|| MgGhostSkipsContentsRead(item)) {`n`t`t`tcontinue;"
Add-Edit "$s\apiwrap.cpp" "`tif (!item->markContentsRead(true) || !item->isRegular()) {`n`t`treturn;" "`tif (!item->markContentsRead(true)`n`t`t|| !item->isRegular()`n`t`t|| MgGhostSkipsContentsRead(item)) {`n`t`treturn;"
Add-Edit "$s\apiwrap.cpp" "void ApiWrap::markContentsRead(`n`t`tconst base::flat_set<not_null<HistoryItem*>> &items) {" @'
// Self-destructing media is still reported as opened.
[[nodiscard]] static bool MgGhostSkipsContentsRead(
		not_null<HistoryItem*> item) {
	const auto media = item->media();
	return MG::GhostRead() && !(media && media->ttlSeconds());
}

void ApiWrap::markContentsRead(
		const base::flat_set<not_null<HistoryItem*>> &items) {
'@
Add-Edit "$s\api\api_views.cpp" "`t`t`tMTP_vector<MTPint>(ids),`n`t`t`tMTP_bool(true)" "`t`t`tMTP_vector<MTPint>(ids),`n`t`t`tMTP_bool(!MG::GhostRead())"

# Online.
Add-Edit "$s\api\api_updates.cpp" "`t`tif (!Core::Quitting()) {`n`t`t`t_onlineRequest = api().request(MTPaccount_UpdateStatus(`n`t`t`t`tMTP_bool(!isOnline)" "`t`tif (!Core::Quitting()) {`n`t`t`t_onlineRequest = api().request(MTPaccount_UpdateStatus(`n`t`t`t`tMTP_bool(!isOnline || MG::GhostOnline())"
Add-Edit "$s\apiwrap.cpp" "`t_sendActions.fire_copy(action);`n}" @'
	_sendActions.fire_copy(action);
	if (MG::GhostOnline()) {
		// The server marks the account online on every send.
		base::call_delayed(crl::time(1500), _session, [=] {
			if (MG::GhostOnline()) {
				request(MTPaccount_UpdateStatus(MTP_bool(true))).send();
			}
		});
	}
}
'@

# Typing.
Add-Edit "$s\api\api_send_progress.cpp" "`tif (skipRequest(key)) {" "`tif (MG::GhostTyping() || skipRequest(key)) {"
Add-Edit "$s\chat_helpers\emoji_interactions.cpp" "`t_session->api().request(MTPmessages_SetTyping(`n`t`tMTP_flags(0),`n`t`tpeer->input(),`n`t`tMTPint(), // top_msg_id`n`t`tMTP_sendMessageEmojiInteractionSeen(" "`tif (MG::GhostTyping()) {`n`t`treturn;`n`t}`n`t_session->api().request(MTPmessages_SetTyping(`n`t`tMTP_flags(0),`n`t`tpeer->input(),`n`t`tMTPint(), // top_msg_id`n`t`tMTP_sendMessageEmojiInteractionSeen("

# Stories.
Add-Edit "$s\data\data_stories.cpp" "void Stories::sendMarkAsReadRequests() {`n`t_markReadTimer.cancel();`n" "void Stories::sendMarkAsReadRequests() {`n`t_markReadTimer.cancel();`n`tif (MG::GhostStories()) {`n`t`t_markReadPending.clear();`n`t`treturn;`n`t}`n"
Add-Edit "$s\data\data_stories.cpp" "void Stories::sendIncrementViewsRequests() {`n" "void Stories::sendIncrementViewsRequests() {`n`tif (MG::GhostStories()) {`n`t`t_incrementViewsPending.clear();`n`t}`n"

# Telemetry.
Add-Edit "$s\api\api_read_metrics.cpp" "`t_pending[peer].push_back(metric);" "`tif (MG::BlockTelemetry()) {`n`t`treturn;`n`t}`n`t_pending[peer].push_back(metric);"
Add-Edit "$s\media\player\media_player_listen_tracker.cpp" "`tif (!document || duration < kReportDurationSecondsMin) {" "`tif (!document`n`t`t|| duration < kReportDurationSecondsMin`n`t`t|| MG::BlockTelemetry()) {"
Add-Edit "$s\calls\calls_call.cpp" "`t`t`tif (!debugLog.empty()) {" "`t`t`tif (!debugLog.empty() && !MG::BlockTelemetry()) {"

# FAgram asks a third-party bot about user ids it does not know. Never do that.
Add-Edit "$s\fa\utils\telegram_helpers.cpp" "void searchUser(long long userId, Main::Session *session, bool searchUserFlag, const Callback &callback) {`n`tif (!session) {" "void searchUser(long long userId, Main::Session *session, bool searchUserFlag, const Callback &callback) {`n`tif (!session || !MG::AllowLookupBot()) {"
# Third-party servers.
Add-Edit "$s\storage\file_download_web.cpp" "void webFileLoader::startLoading() {`n`tif (_finished) {`n`t`treturn;`n" @'
void webFileLoader::startLoading() {
	if (_finished) {
		return;
	} else if (Veil::BlocksMedia(_url)) {
		crl::on_main(this, [=] {
			if (!_finished) {
				loadFailed();
			}
		});
		return;

'@
Add-Edit "$s\iv\markdown\iv_markdown_embed_overlay.cpp" "`tif (!request) {`n`t`treturn false;`n`t}`n`tcloseEmbed();" @'
	if (!request) {
		return false;
	} else if (Veil::BlocksEmbed(request.url)) {
		Veil::ShowBlocked(request.url.isEmpty() ? u"embed"_q : request.url);
		return false;
	}
	closeEmbed();
'@
Add-Edit "$s\iv\iv_instance.cpp" "void Instance::showTonSite(`n`t`tconst QString &uri,`n`t`tQVariant context) {`n" @'
void Instance::showTonSite(
		const QString &uri,
		QVariant context) {
	if (Veil::BlocksEmbed(QString())) {
		Veil::ShowBlocked(uri);
		return;
	}

'@
Add-Edit "$s\core\current_geo_location.cpp" "`t`tif (!result && !token.isEmpty()) {" "`t`tif (!result && !token.isEmpty() && !Veil::BlocksMaps()) {"
Add-Edit "$s\ui\controls\location_picker.cpp" "`t`t&& !config.mapsToken.isEmpty();" "`t`t&& !config.mapsToken.isEmpty()`n`t`t&& !Veil::BlocksMaps();"
Add-Edit "$s\inline_bots\bot_attach_web_view.cpp" "void WebViewInstance::show(ShowArgs &&args) {`n" @'
void WebViewInstance::show(ShowArgs &&args) {
	if (Veil::BlocksWebApp(args.result.url)) {
		Veil::ShowBlocked(args.result.url);
		crl::on_main(this, [=] { close(); });
		return;
	}

'@
Add-Edit "$s\inline_bots\bot_attach_web_view.cpp" "`t_panelUrl = QString::fromUtf8(_button.url);`n" @'
	_panelUrl = QString::fromUtf8(_button.url);
	if (Veil::BlocksWebApp(_panelUrl)) {
		Veil::ShowBlocked(_panelUrl);
		crl::on_main(this, [=] { close(); });
		return;
	}

'@
Add-Edit "$s\lang\translate_provider.cpp" "`tif ((provider == TranslationProvider::Native)`n" @'
	if (Veil::BlocksTranslators()
		&& (provider == TranslationProvider::Google
			|| provider == TranslationProvider::Yandex)) {
		return TranslationProvider::Telegram;
	}
	if ((provider == TranslationProvider::Native)

'@
Add-Edit "$s\calls\calls_call.cpp" '.enableP2P = call.is_p2p_allowed(),' '.enableP2P = call.is_p2p_allowed() && !Veil::RelayCallsOnly(),'
Add-Edit "$s\mtproto\special_config_request.cpp" "`tranges::reverse(_attempts); // We go from last to first.`n`n`tsendNextRequest();`n" "`tranges::reverse(_attempts); // We go from last to first.`n`n`tif (!Veil::BlocksFallbackConfig()) {`n`t`tsendNextRequest();`n`t}`n"
Add-Edit "$s\storage\storage_account.cpp" "`tif (!_webviewStorageIdBots) {`n`t`tauto &token" @'
	if (!_webviewStorageIdBots) {
		if (Veil::FreshWebStorage()) {
			QDir(_databasePath + u"wvbots"_q).removeRecursively();
			_webviewStorageIdBots.token = QByteArray::fromStdString(
				Webview::GenerateStorageToken());
			writeMapDelayed();
		}
		auto &token
'@
Add-Edit "$s\storage\storage_account.cpp" "`tif (!_webviewStorageIdOther) {`n" @'
	if (!_webviewStorageIdOther) {
		if (Veil::FreshWebStorage()) {
			QDir(_databasePath + u"wvother"_q).removeRecursively();
			_webviewStorageIdOther.token = QByteArray();
		}

'@
Add-Edit "$s\core\core_settings.cpp" "`treturn custom.isEmpty() ? Platform::DeviceModelPretty() : custom;" "`treturn !custom.isEmpty()`n`t`t? custom`n`t`t: Veil::Device::Model(Platform::DeviceModelPretty());"

# What the app says about the computer when it connects.
Add-Edit "$s\core\application.cpp" "`tQCoreApplication::instance()->installTranslator(_translator.get());`n" "`tQCoreApplication::instance()->installTranslator(_translator.get());`n`tVeil::Device::Start(_lifetime);`n"
Add-Edit "$s\mtproto\mtp_instance.cpp" "`t`t? _deviceModelDefault`n" "`t`t? Veil::Device::Model(_deviceModelDefault)`n"
Add-Edit "$s\mtproto\mtp_instance.cpp" "`treturn _systemVersion;`n" "`treturn Veil::Device::System(_systemVersion);`n"
Add-Edit "$s\mtproto\mtp_instance.cpp" "`treturn Lang::GetInstance().systemLangCode();`n" "`treturn Veil::Device::Language(`n`t`tLang::GetInstance().systemLangCode());`n"
Add-Edit "$s\mtproto\mtp_instance.cpp" "`t`t`treInitConnection(mainDcId());`n`t`t}`n`t}, _lifetime);`n" "`t`t`treInitConnection(mainDcId());`n`t`t}`n`t}, _lifetime);`n`tVeil::Device::Changes(`n`t) | rpl::on_next([=] {`n`t`tif (hasMainDcId()) {`n`t`t`treInitConnection(mainDcId());`n`t`t}`n`t}, _lifetime);`n"
Add-Edit "$s\mtproto\session_private.cpp" "`t`t`tMTP_jsonNumber(MTP_double(rounded))));" "`t`t`tMTP_jsonNumber(MTP_double(Veil::Device::Timezone(rounded)))));"

# What lookup bots collect: the phone number and the data inside pictures.
Add-Edit "$s\api\api_bot.cpp" "`tcase ButtonType::RequestPhone: {`n" "`tcase ButtonType::RequestPhone: {`n`t`tif (Veil::Shield::RefusesPhone()) {`n`t`t`tbreak;`n`t`t}`n"
Add-Edit "$s\inline_bots\bot_attach_web_view.cpp" "void WebViewInstance::botSharePhone(Fn<void(bool shared)> callback) {`n" "void WebViewInstance::botSharePhone(Fn<void(bool shared)> callback) {`n`tif (Veil::Shield::RefusesPhone()) {`n`t`tcallback(false);`n`t`treturn;`n`t}`n"
Add-Edit "$s\boxes\url_auth_box.cpp" 'if (!requestPhone) {' 'if (!requestPhone || Veil::Shield::RefusesPhone()) {'
Add-Edit "$s\storage\localimageloader.cpp" "`t_result->temporaryPath = _temporaryPath;`n" @"
	_result->temporaryPath = _temporaryPath;
	if (MG::Options().stripMetadata() && !_animationJob) {
		if (_information) {
			if (const auto image = std::get_if<
					Ui::PreparedFileInformation::Image>(
						&_information->media)) {
				auto clean = Veil::Shield::WithoutMetadata(image->bytes);
				if (!clean.isEmpty()) {
					image->bytes = std::move(clean);
				}
			}
		}
		auto clean = Veil::Shield::WithoutMetadata(_filepath, _content);
		if (!clean.isEmpty()) {
			if (_displayName.isEmpty() && !_filepath.isEmpty()) {
				_displayName = QFileInfo(_filepath).fileName();
			}
			_filepath = QString();
			_content = std::move(clean);
			if (!_information) {
				_information = readMediaInformation(
					Core::MimeTypeForData(_content).name());
			}
		}
	}

"@

# Third-party links.
Add-Edit "$s\core\file_utilities.cpp" "void OpenUrlWithOwnAutoLogin(const QString &url) {`n`tcrl::on_main([=] {`n`t`tUi::PreventDelayedActivation();`n`t`tPlatform::File::UnsafeOpenUrl(url);`n`t});`n}" @'
void OpenUrlWithOwnAutoLogin(const QString &url) {
	Veil::OpenLink(url, [=] {
		crl::on_main([=] {
			Ui::PreventDelayedActivation();
			Platform::File::UnsafeOpenUrl(url);
		});
	});
}
'@
Add-Edit "$s\core\click_handler_types.cpp" "`t`tconst auto isEmail = UrlClickHandler::IsEmail(url);`n" @'
		const auto isEmail = UrlClickHandler::IsEmail(url);
		if (!isEmail && Veil::BlocksLink(url)) {
			Veil::ShowBlocked(url);
			return;
		}

'@
Add-Edit "$s\core\click_handler_types.cpp" "`t`t`t`t`t.confirmed = [=](Fn<void()> hide) { hide(); open(); },`n`t`t`t`t`t.confirmText = tr::lng_open_link()," @'
					.confirmed = [=](Fn<void()> hide) {
						hide();
						Veil::AllowNextLink();
						open();
					},
					.confirmText = tr::lng_open_link(),
'@

# Up to 10000 selected messages. The server takes 100 at once.
Add-Edit "$s\config.h" "`tMaxSelectedItems = 100,`n" "`tMaxSelectedItems = 10000,`n"
$music = "$s\boxes\music_attach_box.cpp"
Add-Edit $music 'int _selectedLimit = MaxSelectedItems;' 'int _selectedLimit = 100;'
Add-Edit $music 'section->list()->setSelectedLimit(MaxSelectedItems);' 'section->list()->setSelectedLimit(100);'
Add-Edit $music 'globalSearch->setSelectedLimit(MaxSelectedItems);' 'globalSearch->setSelectedLimit(100);'
Add-Edit $music 'MaxSelectedItems - int(state->selection.size())' '100 - int(state->selection.size())'
Add-Edit "$s\history\history_item_helpers.cpp" "std::vector<ForwardRange> CollectForwardRanges(`n" @'
// The server takes at most 100 messages at once. Albums stay in one piece.
[[nodiscard]] static bool ForwardRangeIsFull(
		const ForwardRange &range,
		not_null<HistoryItem*> next) {
	constexpr auto kLimit = 100;
	constexpr auto kAlbumLimit = 10;
	const auto size = int(range.items.size());
	if (size <= kLimit - kAlbumLimit) {
		return false;
	}
	const auto group = next->groupId();
	return (size >= kLimit)
		|| group.empty()
		|| (group.value != range.items.back()->groupId().value);
}

std::vector<ForwardRange> CollectForwardRanges(

'@
Add-Edit "$s\history\history_item_helpers.cpp" "`t`t`t|| result.back().fromEphemeral != fromEphemeral) {" "`t`t`t|| result.back().fromEphemeral != fromEphemeral`n`t`t`t|| ForwardRangeIsFull(result.back(), item)) {"
Add-Edit "$s\data\data_histories.cpp" "`t`tconst QVector<MTPint> &ids,`n`t`tbool revoke) {`n" @'
		const QVector<MTPint> &ids,
		bool revoke) {
	constexpr auto kLimit = 100;
	if (ids.size() > kLimit) {
		for (auto from = 0; from < int(ids.size()); from += kLimit) {
			deleteMessages(history, ids.mid(from, kLimit), revoke);
		}
		return;
	}

'@

# Plugins.
Add-Edit "$s\apiwrap.cpp" "`t`tstd::optional<MsgId> localMessageId) {`n`tconst auto history = message.action.history;`n" "`t`tstd::optional<MsgId> localMessageId) {`n`tif (!Veil::Plugins::FilterOutgoing(message)) {`n`t`treturn;`n`t}`n`n`tconst auto history = message.action.history;`n"
Add-Edit "$s\history\history_inner_widget.cpp" "`tif (_menu->empty()) {`n`t`t_menu = nullptr;`n`t`treturn;`n`t}`n`tusing namespace HistoryView::Reactions;`n" "`tVeil::Plugins::FillMessageMenu(_menu.get(), leaderOrSelf);`n`tif (_menu->empty()) {`n`t`t_menu = nullptr;`n`t`treturn;`n`t}`n`tusing namespace HistoryView::Reactions;`n"
Add-Edit "$s\history\view\history_view_context_menu.cpp" "`tFA::Features::ContextMenu::AddReplyInPrivate(result.get(), request, list);`n" "`tFA::Features::ContextMenu::AddReplyInPrivate(result.get(), request, list);`n`tVeil::Plugins::FillMessageMenu(result, item);`n"
Add-Edit "$s\core\application.cpp" "`n`tstartMediaView();`n" "`n`tstartMediaView();`n`tVeil::ApplyPresetTheme();`n`tVeil::Plugins::Start();`n`tVeil::Demo::Start();`n"
Add-Edit "$s\core\application.cpp" "`t_windowStack.clear();`n`tsetLastActiveWindow(nullptr);`n" "`tVeil::Plugins::Stop();`n`t_windowStack.clear();`n`tsetLastActiveWindow(nullptr);`n"

# Speed.
Add-Edit "$s\core\application.cpp" "`t`tsettings().ignoreBatterySavingValue()`n`t) | rpl::on_next([=](bool saving, bool ignore) {`n`t`tPowerSaving::SetForceAll(saving && !ignore);`n" "`t`tsettings().ignoreBatterySavingValue(),`n`t`tFASettings::FASettings::getInstance().energyModeValue()`n`t) | rpl::on_next([=](bool saving, bool ignore, int energy) {`n`t`tPowerSaving::SetForceAll((energy == int(Veil::Energy::Full))`n`t`t`t|| (saving && !ignore));`n"
Add-Edit "$s\core\core_settings.h" "#else // Q_OS_MACOS`n`tbool _hardwareAcceleratedVideo = false;" "#else // Q_OS_MACOS`n`tbool _hardwareAcceleratedVideo = true;"
Add-Edit "$s\history\history_widget.cpp" "constexpr auto kMessagesPerPage = 50;`n" "constexpr auto kMessagesPerPage = 100;`n"
Add-Edit "$s\history\history_widget.cpp" 'constexpr auto kPreloadHeightsCount = 3;' 'constexpr auto kPreloadHeightsCount = 5;'

# Look.
Add-Edit "$s\core\application.cpp" "`tstyle::StartManager(cScale());`n" "`tstyle::StartManager(cScale());`n`tVeil::ApplyIcons();`n`tVeil::ApplyLook();`n"
Add-Edit "$s\fa\ui\md3\fa_cards.cpp" "`t`tfloat64 smallRadius) {`n`tconst auto rtl =" "`t`tfloat64 smallRadius) {`n`tlargeRadius *= FASettings::FASettings::getInstance().cardRadius() / 24.;`n`tsmallRadius = Veil::CardInnerRadius(smallRadius, largeRadius);`n`tconst auto rtl ="
Add-Edit "$s\main\main_session.cpp" "`treturn supportMode() || premiumPossible();" "`treturn !MG::Options().hidePremiumBadges()`n`t`t&& (supportMode() || premiumPossible());"
Add-Edit "$s\history\history_widget.cpp" "`tconst auto has = user`n`t`t&& _canSendMessages`n" "`tconst auto has = user`n`t`t&& !MG::Options().hideGiftButton()`n`t`t&& _canSendMessages`n"
Add-Edit "$s\history\view\controls\history_view_compose_controls.cpp" "`tconst auto has = _regularWindow`n`t`t&& user`n" "`tconst auto has = _regularWindow`n`t`t&& !MG::Options().hideGiftButton()`n`t`t&& user`n"
$bar = "$s\history\view\history_view_top_bar_widget.cpp"
Add-Edit $bar '_recentActions->setVisible(showRecentActions);' '_recentActions->setVisible(showRecentActions && !MG::Options().hideTopBarAdmin());'
Add-Edit $bar '_admins->setVisible(showAdmins);' '_admins->setVisible(showAdmins && !MG::Options().hideTopBarAdmin());'
$menu = "$s\window\window_main_menu.cpp"
Add-Edit $menu "`t`t_menu->add(`n`t`t`tFA::Ui::CreateNavDrawerButton(`n`t`t`t`t_menu,`n`t`t`t`ttr::lng_menu_my_profile()," "`t`tif (MG::Options().menuProfile()) _menu->add(`n`t`t`tFA::Ui::CreateNavDrawerButton(`n`t`t`t`t_menu,`n`t`t`t`ttr::lng_menu_my_profile(),"
Add-Edit $menu "`t`tSetupMenuBots(_menu, controller);`n" "`t`tif (MG::Options().menuBots()) {`n`t`t`tSetupMenuBots(_menu, controller);`n`t`t}`n"
Add-Edit $menu "`t`tAddMyChannelsBox(addAction(`n`t`t`ttr::lng_create_group_title()," "`t`tif (MG::Options().menuCreate()) AddMyChannelsBox(addAction(`n`t`t`ttr::lng_create_group_title(),"
Add-Edit $menu "`t`tAddMyChannelsBox(addAction(`n`t`t`ttr::lng_create_channel_title()," "`t`tif (MG::Options().menuCreate()) AddMyChannelsBox(addAction(`n`t`t`ttr::lng_create_channel_title(),"
Add-Edit $menu "`t`taddAction(`n`t`t`ttr::lng_menu_contacts()," "`t`tif (MG::Options().menuContacts()) addAction(`n`t`t`ttr::lng_menu_contacts(),"
Add-Edit $menu "`t`taddAction(`n`t`t`ttr::lng_menu_calls()," "`t`tif (MG::Options().menuCalls()) addAction(`n`t`t`ttr::lng_menu_calls(),"
Add-Edit $menu "`t`taddAction(`n`t`t`ttr::lng_saved_messages()," "`t`tif (MG::Options().menuSaved()) addAction(`n`t`t`ttr::lng_saved_messages(),"
Add-Edit $menu "`t`t`treturn session->appConfig().walletAvailable();" "`t`t`treturn MG::Options().menuWallet()`n`t`t`t`t&& session->appConfig().walletAvailable();"

# FAgram's update server would replace this build with FAgram itself.
Add-Edit "$s\core\update_checker.cpp" 'bool UpdaterIsDisabled = false;' 'bool UpdaterIsDisabled = true;'
Add-Edit "$s\core\update_checker.cpp" "`t_timer.cancel();`n`tif (!cAutoUpdate()`n" "`t_timer.cancel();`n`tif (UpdaterDisabled()`n`t`t|| !cAutoUpdate()`n"
Add-Edit "$s\fa\settings_menu\sections\fa_general.cpp" @'
		FA::Ui::AddCardDivider(privacyCard);

		const auto autoUpdateRow = FA::Ui::AddCardToggle(
			privacyCard,
			fatr::fa_disable_auto_update(),
			fatr::fa_disable_auto_update_desc(),
			settings.disableAutoUpdateValue(),
			[&settings](bool enabled) {
				settings.setDisableAutoUpdate(enabled);
				cSetAutoUpdate(!enabled);
				Local::writeSettings();
				Core::UpdateChecker checker;
				if (enabled) {
					checker.stop();
				} else if (cAutoUpdate()) {
					checker.start();
				}
			});
		Settings::FADeepLinkMenu::AttachSettingsContextMenu(
			autoUpdateRow, u"fa/general/disable-auto-update"_q, controller);

'@ ''
Add-Edit "$s\fa\settings\fa_settings_builder.cpp" @'
	builder.add(nullptr, [] {
		return SearchEntry{
			.id = u"fa/general/disable-auto-update"_q,
			.title = fatr::fa_disable_auto_update(fatr::now),
			.keywords = { u"update"_q, u"updates"_q, u"ota"_q, u"auto"_q, u"disable"_q },
			.icon = { &st::menuIconShowAll },
		};
	});

'@ ''

# Settings storage: name, type, default value.
$options = @(
	@('ghostRead', 'bool', 'false'),
	@('ghostOnline', 'bool', 'false'),
	@('ghostTyping', 'bool', 'false'),
	@('ghostStories', 'bool', 'false'),
	@('blockTelemetry', 'bool', 'true'),
	@('blockMedia', 'bool', 'true'),
	@('blockEmbeds', 'bool', 'true'),
	@('blockWebApps', 'bool', 'false'),
	@('blockTranslators', 'bool', 'true'),
	@('blockFallbackConfig', 'bool', 'false'),
	@('relayCalls', 'bool', 'true'),
	@('freshWebStorage', 'bool', 'false'),
	@('deviceInvented', 'bool', 'false'),
	@('deviceName', 'QString', 'QString()'),
	@('deviceSystem', 'QString', 'QString()'),
	@('deviceLanguage', 'QString', 'QString()'),
	@('deviceTimezone', 'QString', 'QString()'),
	@('blockPhoneSharing', 'bool', 'true'),
	@('stripMetadata', 'bool', 'true'),
	@('energyMode', 'int', '1'),
	@('transferBoost', 'int', '1'),
	@('keepDeleted', 'bool', 'false'),
	@('hideFromCapture', 'bool', 'false'),
	@('mutedWords', 'QString', 'QString()'),
	@('hidePremiumBadges', 'bool', 'true'),
	@('hideGiftButton', 'bool', 'true'),
	@('hideTopBarAdmin', 'bool', 'true'),
	@('menuProfile', 'bool', 'true'),
	@('menuBots', 'bool', 'true'),
	@('menuCreate', 'bool', 'true'),
	@('menuContacts', 'bool', 'true'),
	@('menuCalls', 'bool', 'true'),
	@('menuSaved', 'bool', 'true'),
	@('menuWallet', 'bool', 'false'),
	@('linkMode', 'int', '1'),
	@('messageTextSize', 'int', '13'),
	@('bubbleRadius', 'int', '8'),
	@('cardRadius', 'int', '8'),
	@('listDensity', 'int', '1'),
	@('allowedDomains', 'QString', 'QString()'),
	@('enabledPlugins', 'QString', 'QString()'),
	@('preset', 'int', '0'),
	@('presetTheme', 'int', '-1'),
	@('palette', 'int', '0'),
	@('tor', 'bool', 'false'),
	@('torTransport', 'int', '0'),
	@('torBridges', 'QString', 'QString()'),
	@('torCountry', 'QString', 'QString()'),
	@('iconPack', 'int', '1'),
	@('panelPhone', 'QString', 'QString()'),
	@('panelItems', 'QString', 'QString()')
)
$readers = @{ bool = 'toBool'; int = 'toInt'; QString = 'toString' }
$h = "$s\fa\settings\fa_settings.h"
$c = "$s\fa\settings\fa_settings.cpp"
$getters = $setters = $values = $variables = $loads = $saves = $bodies = ''
foreach ($o in $options) {
	$name, $type, $default = $o
	$set = 'set' + $name.Substring(0, 1).ToUpperInvariant() + $name.Substring(1)
	$key = 'veil_' + [regex]::Replace($name, '[A-Z]', { '_' + $args[0].Value.ToLowerInvariant() })
	$getters += "`t[[nodiscard]] $type $name() const { return _$name.current(); }`n"
	$setters += "`tvoid $set($type val);`n"
	$values += "`t[[nodiscard]] rpl::producer<$type> ${name}Value() const { return _$name.value(); }`n"
	$variables += "`trpl::variable<$type> _$name = $default;`n"
	$loads += "`t_$name = obj.contains(`"$key`") ? obj[`"$key`"].$($readers[$type])() : _$name.current();`n"
	$saves += "`tobj[`"$key`"] = _$name.current();`n"
	$bodies += "void FASettings::$set($type val) {`n`tif (_$name.current() == val) return;`n`t_$name = val;`n`tsave();`n}`n`n"
}
$old = "`t[[nodiscard]] int translationProvider() const { return _translationProvider.current(); }`n"
Add-Edit $h $old ($old + $getters)
$old = "`tvoid setTranslationProvider(int val);`n"
Add-Edit $h $old ($old + $setters)
$old = "`t[[nodiscard]] rpl::producer<int> translationProviderValue() const { return _translationProvider.value(); }`n"
Add-Edit $h $old ($old + $values)
$old = "`trpl::variable<int> _translationProvider = static_cast<int>(TranslationProvider::Telegram);`n"
Add-Edit $h $old ($old + $variables)
$old = "`t_translationProvider = obj.contains("
Add-Edit $c $old ($loads + $old)
$old = "`tobj[`"translation_provider`"] = _translationProvider.current();`n"
Add-Edit $c $old ($old + $saves)
$old = 'void FASettings::setTranslationProvider(int val) {'
Add-Edit $c $old ($bodies + $old)
$old = "`tvalidateRange(_translationProvider, 0, 3, static_cast<int>(TranslationProvider::Telegram));`n"
Add-Edit $c $old ($old + "`tvalidateRange(_linkMode, 0, 2, 1);`n`tvalidateRange(_messageTextSize, 12, 18, 13);`n`tvalidateRange(_bubbleRadius, 6, 16, 8);`n`tvalidateRange(_cardRadius, 0, 28, 8);`n`tvalidateRange(_preset, 0, 2, 0);`n`tvalidateRange(_palette, 0, 5, 0);`n`tvalidateRange(_energyMode, 0, 2, 1);`n`tvalidateRange(_transferBoost, 0, 2, 1);`n`tvalidateRange(_torTransport, 0, 3, 0);`n`tvalidateRange(_iconPack, 0, 3, 1);`n`tvalidateRange(_listDensity, 0, 2, 1);`n")

# FAgram's own settings with other defaults.
Add-Edit $h '_disableAutoUpdate = false;' '_disableAutoUpdate = true;'
Add-Edit $h '_disablePremiumAnimation = false;' '_disablePremiumAnimation = true;'
Add-Edit $h '_disableGreetingSticker = false;' '_disableGreetingSticker = true;'

# Strings. A key missing from a language file would be shown as is, so every file gets them.
$langs = @(Get-ChildItem "$t\Resources\langs\fa" -Filter *.json)
if (-not $langs) { throw 'language files not found, is the submodule checked out?' }
# There is no Belarusian upstream: our texts are Belarusian, the rest is Russian.
$be = "$t\Resources\langs\fa\be.json"
if (-not (Test-Path $be)) {
	Copy-Item "$t\Resources\langs\fa\ru.json" $be
	$langs = @(Get-ChildItem "$t\Resources\langs\fa" -Filter *.json)
}
$texts = @{}
foreach ($n in 'en', 'ru', 'uk', 'be', 'de', 'es', 'fr') {
	$lines = (Read-Text "$own\strings.$n.json").Trim().TrimStart('{').TrimEnd('}').Trim("`n")
	$texts[$n] = $lines.TrimEnd() + ",`n"
}
foreach ($l in $langs) {
	$title = [regex]::Match((Read-Text $l.FullName), '(?m)^    "fa_client_preferences": ".*",$').Value
	if (-not $title) { throw "no fa_client_preferences in $($l.Name)" }
	$text = if ($texts[$l.BaseName]) { $texts[$l.BaseName] } else { $texts.en }
	Add-Edit $l.FullName $title ($text + $title.Replace('FAgram', 'Veilgram'))
}

# Own identity, so that it can sit next to FAgram and Telegram Desktop.
Add-Edit "$s\core\version.h" '{bce922fb-9080-4f17-b79a-6d7ecfc98e00}' '{8E3B6C54-2F0D-4C1A-9B7E-61D4A0C5F392}'
Add-Edit "$s\core\version.h" '"Telegram Win (Unofficial)"_cs' '"Veilgram MD3 Win (Unofficial)"_cs'
Add-Edit "$s\core\version.h" '"FAgram Desktop"_cs' '"Veilgram"_cs'
Add-Edit "$s\platform\win\windows_app_user_model_id.cpp" 'L"Telegram.TelegramDesktop";' 'L"Veilgram.VeilgramDesktop";'


$cmake = "$t\CMakeLists.txt"
. "$PSScriptRoot\edits.ps1"

# Check everything first, write only if all the anchors are in place.
$files = @{}
$problems = [Collections.Generic.List[string]]::new()
foreach ($e in $edits) {
	$f, $old, $new = $e
	if (-not $files.ContainsKey($f)) { $files[$f] = Read-Text $f }
	$old = $old.Replace("`r`n", "`n"); $new = $new.Replace("`r`n", "`n")
	$n = $files[$f].Split([string[]]@($old), 'None').Count - 1
	if ($n -ne 1) { $problems.Add("$n matches in ${f}: $($old.Substring(0, [Math]::Min(100, $old.Length)))"); continue }
	$files[$f] = $files[$f].Replace($old, $new)
}

foreach ($e in $sweeps) {
	$f, $pattern, $new, $count = $e
	if (-not $files.ContainsKey($f)) { $files[$f] = Read-Text $f }
	$n = [regex]::Matches($files[$f], $pattern).Count
	if ($n -ne $count) { $problems.Add("$n matches instead of $count in ${f}: $pattern"); continue }
	$files[$f] = [regex]::Replace($files[$f], $pattern, $new)
}
if ($problems.Count) { throw ($problems -join "`n") }
Rename-App $files

foreach ($f in $files.Keys) { [IO.File]::WriteAllText($f, $files[$f]) }
Copy-Item "$own\src\*" $s -Recurse -Force
Copy-Item "$own\assets\art\*" "$t\Resources\art" -Force
Copy-Item "$own\assets\themes\*" "$t\Resources" -Force
Copy-Item "$own\assets\fonts\*.ttf" "$t\lib_ui\fonts" -Force

# MSVC does not take long string literals, so they are cut into pieces.
function Get-Literal($text) {
	$pieces = [Collections.Generic.List[string]]::new()
	$piece = ''
	foreach ($line in $text.TrimEnd("`n").Split("`n")) {
		if ([Text.Encoding]::UTF8.GetByteCount($piece + $line) -gt 8000) { $pieces.Add($piece); $piece = '' }
		$piece += "$line`n"
	}
	$pieces.Add($piece)
	($pieces | ForEach-Object { "R`"veil($_)veil`"" }) -join "`n"
}
$items = Get-ChildItem "$own\plugins" -Filter *.plugin | ForEach-Object { "`t{ `"$($_.Name)`", $(Get-Literal (Read-Text $_.FullName)) },`n" }
$code = "// Generated by patch.ps1.`n#pragma once`n`nnamespace Veil::Plugins {`n`nstruct Bundled {`n`tconst char *name = nullptr;`n`tconst char *code = nullptr;`n};`n`ninline constexpr Bundled kBundled[] = {`n" + (-join $items) + "};`n`n} // namespace Veil::Plugins`n"
[IO.File]::WriteAllText("$s\fa\veil\veil_bundled.h", $code)

# The version, the logo and the icons.
$version = (Read-Text "$own\VERSION").Trim()
if ($version -notmatch '^\d+(\.\d+)+$') { throw "bad version: $version" }
$drawings = foreach ($line in (Read-Text "$own\assets\icons\veil.txt").Split("`n")) {
	if (-not $line -or $line.StartsWith('#')) { continue }
	$name, $size, $body = $line.Split('|', 3)
	"`t{ &st::$name, $size, R`"veil($body)veil`" }, \`n"
}
$code = "// Generated by patch.ps1.`n#pragma once`n`nnamespace Veil {`n`ninline constexpr auto kVersion = `"$version`";`ninline constexpr auto kLogoSquare = R`"veil($((Read-Text "$own\brand\veilgram.svg").Trim()))veil`";`ninline constexpr auto kLogoRound = R`"veil($((Read-Text "$own\brand\veilgram-round.svg").Trim()))veil`";`n`n} // namespace Veil`n`n// style::icon, size, drawing.`n#define VEIL_ICON_DRAWINGS \`n" + (-join $drawings) + "`n"
[IO.File]::WriteAllText("$s\fa\veil\veil_drawings.h", $code)
"applied $($edits.Count + $sweeps.Count) edits to $($files.Count) files"
