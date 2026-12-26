"""client_utils of exteraGram, for the desktop."""
import os
import threading

import bridge
import host
import markdown_utils
import tl

STAGE_QUEUE = "stageQueue"
GLOBAL_QUEUE = "globalQueue"
CACHE_CLEAR_QUEUE = "cacheClearQueue"
SEARCH_QUEUE = "searchQueue"
PHONE_BOOK_QUEUE = "phoneBookQueue"
THEME_QUEUE = "themeQueue"
EXTERNAL_NETWORK_QUEUE = "externalNetworkQueue"
PLUGINS_QUEUE = "pluginsQueue"


def run_on_queue(fn, queue=PLUGINS_QUEUE, delay=0):
    timer = threading.Timer(delay / 1000, host.guarded(fn))
    timer.daemon = True
    timer.start()


def get_queue_by_name(name):
    return None


def _prepared(text, parse_mode):
    if not parse_mode:
        return text or "", []
    mode = parse_mode.lower()
    if mode == "html":
        return markdown_utils.parse_html(text or "")
    if mode == "markdown":
        return markdown_utils.parse_markdown(text or "")
    raise ValueError(f"unknown parse_mode: {parse_mode}")


def _message_id(value):
    return value.getId() if isinstance(value, tl.MessageObject) else int(value or 0)


def send_text(peer_id, text, parse_mode=None, replyToMsg=None, account=None, **kwargs):
    text, entities = _prepared(text, parse_mode)
    bridge.do(
        "send", dialog_id=int(peer_id), text=text, entities=entities,
        reply_to=_message_id(replyToMsg or kwargs.get("reply_to")),
        silent=not kwargs.get("notify", True), schedule=int(kwargs.get("scheduleDate") or 0))


def _send_file(kind, peer_id, path, caption, parse_mode, replyToMsg):
    path = os.path.abspath(os.fspath(path))
    if not os.path.isfile(path):
        raise FileNotFoundError(path)
    text, entities = _prepared(caption, parse_mode)
    bridge.do("send_file", kind=kind, dialog_id=int(peer_id), path=path, text=text,
              entities=entities, reply_to=_message_id(replyToMsg))


def send_photo(peer_id, path, caption=None, high_quality=False, parse_mode=None, replyToMsg=None, **kwargs):
    _send_file("photo", peer_id, path, caption, parse_mode, replyToMsg)


def send_document(peer_id, path, caption=None, parse_mode=None, replyToMsg=None, **kwargs):
    _send_file("file", peer_id, path, caption, parse_mode, replyToMsg)


def send_video(peer_id, path, caption=None, parse_mode=None, replyToMsg=None, **kwargs):
    _send_file("photo", peer_id, path, caption, parse_mode, replyToMsg)


def send_audio(peer_id, path, caption=None, parse_mode=None, replyToMsg=None, **kwargs):
    _send_file("file", peer_id, path, caption, parse_mode, replyToMsg)


def send_message(params, parse_mode=None, account=None):
    get = params.get if isinstance(params, dict) else lambda k, d=None: getattr(params, k, d)
    if get("path"):
        return send_document(get("peer"), get("path"), get("caption") or get("message"), parse_mode)
    send_text(get("peer"), get("message") or get("caption") or "", parse_mode, get("replyToMsg"),
              notify=get("notify", True) is not False, scheduleDate=get("scheduleDate") or 0)


def edit_message(message_obj, text=None, file_path=None, with_spoiler=False, parse_mode=None, **kwargs):
    if file_path:
        raise NotImplementedError("replacing a file is not supported on desktop")
    text, entities = _prepared(text, parse_mode)
    bridge.do("edit", dialog_id=message_obj.getDialogId(), message_id=message_obj.getId(),
              text=text, entities=entities)


def delete_messages(peer_id, message_ids, for_everyone=True):
    bridge.do("delete", dialog_id=int(peer_id), ids=[_message_id(m) for m in message_ids],
              everyone=bool(for_everyone))


def send_request(request, fn=None, account=None):
    raise NotImplementedError("raw Telegram requests work only on Android")


class _Fragment:
    def getParentActivity(self):
        return self

    def getContext(self):
        return self

    def getDialogId(self):
        return (bridge.ask("current") or {}).get("id", 0)


def get_last_fragment():
    return _Fragment()


class _UserConfig:
    selectedAccount = 0

    def getCurrentUser(self):
        return tl.make_user(bridge.ask("me"))

    def getClientUserId(self):
        user = self.getCurrentUser()
        return user.id if user else 0

    @property
    def clientUserId(self):
        return self.getClientUserId()


def get_user_config(account=0):
    return _UserConfig()


class _Messages:
    def getUser(self, user_id):
        return tl.make_user(bridge.ask("user", id=int(user_id)))

    def getChat(self, chat_id):
        return tl.make_chat(bridge.ask("chat", id=-abs(int(chat_id))))


def get_messages_controller(account=0):
    return _Messages()


def _android_only(name):
    def missing(*args, **kwargs):
        raise NotImplementedError(f"{name} exists only on Android")
    return missing


for _name in (
        "get_account_instance", "get_contacts_controller", "get_media_data_controller",
        "get_connections_manager", "get_location_controller", "get_notifications_controller",
        "get_messages_storage", "get_send_messages_helper", "get_file_loader",
        "get_secret_chat_helper", "get_download_controller", "get_notifications_settings",
        "get_notification_center", "get_media_controller"):
    globals()[_name] = _android_only(_name)


class NotificationCenterDelegate:
    pass