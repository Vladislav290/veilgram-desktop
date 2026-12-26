"""Objects that look like the ones exteraGram plugins get on Android."""


class TLObject:
    def __init__(self, tl_name="TLObject", /, **fields):
        self.__dict__["_tl"] = tl_name
        self.__dict__.update(fields)

    def __getattr__(self, name):
        if name.startswith("__"):
            raise AttributeError(name)
        raise AttributeError(f"{self._tl} has no field '{name}' on desktop")

    def __repr__(self):
        fields = {k: v for k, v in self.__dict__.items() if k != "_tl"}
        return f"{self._tl}({fields})"

    def getClass(self):
        return self

    def getSimpleName(self):
        return self._tl


def make_peer(dialog_id, kind):
    if kind in ("user", "bot"):
        return TLObject("TL_peerUser", user_id=dialog_id, chat_id=0, channel_id=0)
    if kind == "chat":
        return TLObject("TL_peerChat", chat_id=-dialog_id, user_id=0, channel_id=0)
    return TLObject("TL_peerChannel", channel_id=-dialog_id, user_id=0, chat_id=0)


def make_user(data):
    if not data:
        return None
    return TLObject(
        "TL_user", id=data["id"], first_name=data.get("first_name", ""),
        last_name=data.get("last_name", ""), username=data.get("username", ""),
        bot=bool(data.get("bot")), self=bool(data.get("self")),
        premium=bool(data.get("premium")), phone=None)


def make_chat(data):
    if not data:
        return None
    return TLObject(
        "TL_channel" if data.get("kind") != "chat" else "TL_chat",
        id=abs(data["id"]), title=data.get("title", ""),
        username=data.get("username", ""),
        megagroup=data.get("kind") == "megagroup",
        broadcast=data.get("kind") == "channel")


class MessageObject:
    """The part of org.telegram.messenger.MessageObject that makes sense here."""

    def __init__(self, data):
        self._data = data
        sender_kind = data.get("sender_kind", "user")
        reply = data.get("reply_to")
        self.currentAccount = data.get("account", 0)
        self.messageText = data.get("text", "")
        self.caption = data.get("text", "") if data.get("media") else None
        self.messageOwner = TLObject(
            "TL_message", id=data["id"], message=data.get("text", ""),
            date=data.get("date", 0), out=bool(data.get("out")),
            dialog_id=data["dialog_id"],
            peer_id=make_peer(data["dialog_id"], data.get("dialog_kind", "user")),
            from_id=make_peer(data.get("sender_id", 0), sender_kind),
            reply_to=TLObject("TL_messageReplyHeader", reply_to_msg_id=reply) if reply else None,
            media=TLObject("MessageMedia") if data.get("media") else None,
            entities=data.get("entities", []))

    def getId(self):
        return self._data["id"]

    def getDialogId(self):
        return self._data["dialog_id"]

    def getSenderId(self):
        return self._data.get("sender_id", 0)

    def getFromChatId(self):
        return self._data.get("sender_id", 0)

    def getReplyMsgId(self):
        return self._data.get("reply_to") or 0

    def isOut(self):
        return bool(self._data.get("out"))

    isOutOwner = isOut

    def isReply(self):
        return bool(self._data.get("reply_to"))

    def isMediaEmpty(self):
        return not self._data.get("media")

    def getDocumentName(self):
        return self._data.get("file_name", "")

    def __repr__(self):
        return f"MessageObject(id={self.getId()}, dialog={self.getDialogId()}, text={self.messageText!r})"


class SendMessageParams:
    """What on_send_message_hook gets and may change."""

    def __init__(self, data):
        self.message = data.get("text", "")
        self.peer = data["dialog_id"]
        self.caption = None
        self.entities = data.get("entities") or []
        self.replyToMsg = None
        self.replyToMsgId = data.get("reply_to") or 0
        self.notify = not data.get("silent")
        self.scheduleDate = data.get("schedule") or 0
        self.searchLinks = True