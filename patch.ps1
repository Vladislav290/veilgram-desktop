# Applies the fork's edits to a clean Mercurygram Desktop v7.5.3.3 tree.
# Each anchor must occur exactly once. Usage: patch.ps1 [-Root <repo root>]
param([string]$Root = "$PSScriptRoot\..\src")
$ErrorActionPreference = 'Stop'
$t = "$Root\Telegram"
$s = "$t\SourceFiles"
$inc = '#include "core/mg_settings.h"'
$edits = [Collections.Generic.List[object]]::new()
function Add-Edit($file, $old, $new) { $edits.Add(@($file, $old, $new)) }
function Add-Include($file, $own) { Add-Edit $file "#include `"$own`"`n`n" "#include `"$own`"`n`n$inc`n" }

Add-Include "$s\api\api_updates.cpp" 'api/api_updates.h'
Add-Include "$s\api\api_send_progress.cpp" 'api/api_send_progress.h'
Add-Include "$s\api\api_encrypted_chats.cpp" 'api/api_encrypted_chats.h'
Add-Include "$s\api\api_views.cpp" 'api/api_views.h'
Add-Include "$s\api\api_feed_events.cpp" 'api/api_feed_events.h'
Add-Include "$s\api\api_read_metrics.cpp" 'api/api_read_metrics.h'
Add-Include "$s\data\data_histories.cpp" 'data/data_histories.h'
Add-Include "$s\data\data_stories.cpp" 'data/data_stories.h'
Add-Include "$s\data\data_replies_list.cpp" 'data/data_replies_list.h'
Add-Include "$s\data\data_saved_sublist.cpp" 'data/data_saved_sublist.h'
Add-Include "$s\media\player\media_player_listen_tracker.cpp" 'media/player/media_player_listen_tracker.h'
Add-Include "$s\calls\calls_call.cpp" 'calls/calls_call.h'
Add-Include "$s\chat_helpers\emoji_interactions.cpp" 'chat_helpers/emoji_interactions.h'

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
Add-Edit "$s\api\api_encrypted_chats.cpp" "`t`tlast = tillDate;`n`t`t_mtp.request(MTPmessages_ReadEncryptedHistory(`n`t`t`tinputChat(chat),`n`t`t`tMTP_int(tillDate)`n`t`t)).send();`n" @'
		last = tillDate;
		// With a self-destruct timer the partner's side has to start it too.
		if (!MG::GhostRead() || chat->ttl()) {
			_mtp.request(MTPmessages_ReadEncryptedHistory(
				inputChat(chat),
				MTP_int(tillDate)
			)).send();
		}

'@
Add-Edit "$s\apiwrap.cpp" "`t`t} else if (!item->isRegular()) {`n`t`t`tcontinue;`n`t`t}`n`t`tif (const auto channel = item->history()->peer->asChannel()) {`n`t`t`tchannelMarkedIds" @'
		} else if (!item->isRegular() || MgGhostSkipsContentsRead(item)) {
			continue;
		}
		if (const auto channel = item->history()->peer->asChannel()) {
			channelMarkedIds
'@
Add-Edit "$s\apiwrap.cpp" "`t} else if (!item->isRegular()) {`n`t`treturn;`n`t}`n`tconst auto ids = MTP_vector<MTPint>(1, MTP_int(item->id));" "`t} else if (!item->isRegular() || MgGhostSkipsContentsRead(item)) {`n`t`treturn;`n`t}`n`tconst auto ids = MTP_vector<MTPint>(1, MTP_int(item->id));"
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
Add-Edit "$s\api\api_feed_events.cpp" "void FeedEvents::send() {`n`tif (_requestId) {`n`t`treturn;`n" "void FeedEvents::send() {`n`tif (_requestId) {`n`t`treturn;`n`t} else if (MG::BlockTelemetry()) {`n`t`t_pending.clear();`n`t`tsave();`n`t`treturn;`n"
Add-Edit "$s\api\api_read_metrics.cpp" "`t_pending[peer].push_back(metric);" "`tif (MG::BlockTelemetry()) {`n`t`treturn;`n`t}`n`t_pending[peer].push_back(metric);"
Add-Edit "$s\media\player\media_player_listen_tracker.cpp" "`tif (!document || duration < kReportDurationSecondsMin) {" "`tif (!document`n`t`t|| duration < kReportDurationSecondsMin`n`t`t|| MG::BlockTelemetry()) {"
Add-Edit "$s\calls\calls_call.cpp" "`t`t`tif (!debugLog.empty()) {" "`t`t`tif (!debugLog.empty() && !MG::BlockTelemetry()) {"

# Settings.
$names = @('GhostRead', 'GhostOnline', 'GhostTyping', 'GhostStories', 'BlockTelemetry')
$decl = ($names | ForEach-Object { "[[nodiscard]] bool $_();`nvoid Set$_(bool value);`n[[nodiscard]] rpl::producer<bool> ${_}Value();`n" }) -join "`n"
Add-Edit "$s\core\mg_settings.h" "[[nodiscard]] bool ShowPeerId();" "// Fork: ghost mode and telemetry.`n$decl`n[[nodiscard]] bool ShowPeerId();"
Add-Edit "$s\core\mg_settings.cpp" "MG_BOOL_SETTING(ShowPeerId, `"mg-show-peer-id`")" @'
MG_BOOL_SETTING(GhostRead, "mg-ghost-read")
MG_BOOL_SETTING(GhostOnline, "mg-ghost-online")
MG_BOOL_SETTING(GhostTyping, "mg-ghost-typing")
MG_BOOL_SETTING(GhostStories, "mg-ghost-stories")
MG_SETTING(bool, BlockTelemetry, "mg-block-telemetry", true)
MG_BOOL_SETTING(ShowPeerId, "mg-show-peer-id")
'@
$rows = @(
	@('ghost_read', 'GhostRead', 'u"read"_q, u"receipts"_q'),
	@('ghost_online', 'GhostOnline', 'u"online"_q, u"status"_q'),
	@('ghost_typing', 'GhostTyping', 'u"typing"_q'),
	@('ghost_stories', 'GhostStories', 'u"stories"_q'),
	@('block_telemetry', 'BlockTelemetry', 'u"telemetry"_q, u"privacy"_q')
)
$body = ($rows | ForEach-Object { "`tAddBoolToggle(`n`t`tbuilder,`n`t`tu`"mercurygram/$($_[0])`"_q,`n`t`ttr::lng_mg_$($_[0])(),`n`t`t{ u`"ghost`"_q, $($_[2]) },`n`t`tMG::$($_[1]),`n`t`tMG::Set$($_[1]));" }) -join "`n"
Add-Edit "$s\settings\sections\settings_mercurygram.cpp" "void BuildGeneralSection(SectionBuilder &builder) {`n`tbuilder.addSkip();" "void BuildGhostSection(SectionBuilder &builder) {`n`tbuilder.addSkip();`n`tbuilder.addSubsectionTitle(tr::lng_mg_ghost());`n`n$body`n`n`tbuilder.addSkip(st::settingsCheckboxesSkip);`n`tbuilder.addDividerText(tr::lng_mg_ghost_about());`n}`n`nvoid BuildGeneralSection(SectionBuilder &builder) {`n`tbuilder.addSkip();"
Add-Edit "$s\settings\sections\settings_mercurygram.cpp" "`tBuildGeneralSection(builder);`n" "`tBuildGhostSection(builder);`n`tBuildGeneralSection(builder);`n"

$en = @'
"lng_mg_ghost" = "Ghost mode";
"lng_mg_ghost_read" = "Don't send read receipts";
"lng_mg_ghost_online" = "Don't show online";
"lng_mg_ghost_typing" = "Don't show typing";
"lng_mg_ghost_stories" = "View stories silently";
"lng_mg_block_telemetry" = "Block telemetry";
"lng_mg_ghost_about" = "Chats stay unread on your other devices. Sending a message may show you online for a second. Self-destructing messages are still reported as opened.";
'@
$ru = @'
"lng_mg_ghost" = "Режим призрака";
"lng_mg_ghost_read" = "Не отмечать прочитанным";
"lng_mg_ghost_online" = "Скрывать «в сети»";
"lng_mg_ghost_typing" = "Скрывать «печатает»";
"lng_mg_ghost_stories" = "Смотреть истории незаметно";
"lng_mg_block_telemetry" = "Блокировать телеметрию";
"lng_mg_ghost_about" = "На других устройствах чаты останутся непрочитанными. После отправки сообщения «в сети» может мелькнуть на секунду. Исчезающие сообщения отмечаются открытыми как обычно.";
'@
Add-Edit "$t\Resources\langs\lang.strings" "`"lng_mg_general`" = `"General`";`n" "$en`n`"lng_mg_general`" = `"General`";`n"
Add-Edit "$t\Resources\langs\mercurygram\ru.strings" "`"lng_mg_general`" = `"Общие`";`n" "$ru`n`"lng_mg_general`" = `"Общие`";`n"

# Own identity, so that it can sit next to a Mercurygram install.
Add-Edit "$s\core\version.h" '{A16A18E5-43ED-4E02-904B-B2A4D1968459}' '{5D0C7E1B-7C0F-4B57-9C52-3E8A41F6D27A}'
Add-Edit "$s\core\version.h" '"Mercurygram Desktop"_cs' '"Veilgram Desktop"_cs'
Add-Edit "$s\core\version.h" '"Mercurygram Win (Unofficial)"_cs' '"Veilgram Win (Unofficial)"_cs'

$files = @{}
foreach ($e in $edits) {
	$f, $old, $new = $e
	if (-not $files.ContainsKey($f)) { $files[$f] = [IO.File]::ReadAllText($f).Replace("`r`n", "`n") }
	$old = $old.Replace("`r`n", "`n"); $new = $new.Replace("`r`n", "`n")
	$n = $files[$f].Split([string[]]@($old), 'None').Count - 1
	if ($n -ne 1) { throw "$n matches in ${f}: $($old.Substring(0, [Math]::Min(100, $old.Length)))" }
	$files[$f] = $files[$f].Replace($old, $new)
}
foreach ($f in $files.Keys) { [IO.File]::WriteAllText($f, $files[$f]) }
"applied $($edits.Count) edits to $($files.Count) files"
