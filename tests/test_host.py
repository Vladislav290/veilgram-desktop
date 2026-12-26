"""Plays the app: starts the plugin host and talks to it. Run with any Python 3.12+:
python tests/test_host.py [python.exe that runs the host]"""
import json
import os
import pathlib
import queue
import subprocess
import sys
import tempfile
import threading
import time

ROOT = pathlib.Path(__file__).resolve().parent.parent
PYTHON = sys.argv[1] if len(sys.argv) > 1 else sys.executable


class App:
    def __init__(self, folder):
        self.lines, self.seen, self.number = queue.Queue(), [], 0
        self.process = subprocess.Popen(
            [PYTHON, "-X", "utf8", str(ROOT / "host" / "main.py"), json.dumps({"folder": folder, "language": "ru"})],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        threading.Thread(target=self.read, daemon=True).start()
        self.wait(lambda m: m["t"] == "ready")

    def read(self):
        for line in self.process.stdout:
            self.lines.put(json.loads(line))

    def post(self, **message):
        self.process.stdin.write(json.dumps(message).encode() + b"\n")
        self.process.stdin.flush()

    def wait(self, match, timeout=5):
        end = time.monotonic() + timeout
        while True:
            try:
                message = self.lines.get(timeout=max(end - time.monotonic(), 0.01))
            except queue.Empty:
                raise TimeoutError("last: " + json.dumps(self.seen[-6:], ensure_ascii=False)) from None
            self.seen.append(message)
            if message["t"] == "do" and "n" in message:
                answer = {"me": {"id": 777, "first_name": "Me"}}.get(message["op"])
                self.post(t="done", n=message["n"], r=answer)
            if match(message):
                return message

    def call(self, kind, **args):
        self.number += 1
        self.post(t="call", n=self.number, k=kind, a=args)
        return self.wait(lambda m: m["t"] == "ret" and m["n"] == self.number)["r"]

    def load(self, path, **settings):
        self.post(t="load", id=pathlib.Path(path).stem, path=str(path), settings=settings)
        return self.wait(lambda m: m["t"] in ("loaded", "error"))

    def op(self, name):
        return self.wait(lambda m: m["t"] == "do" and m["op"] == name)["a"]


def plugin(folder, name, code):
    path = pathlib.Path(folder) / f"{name}.plugin"
    path.write_text(code, encoding="utf-8")
    return path


DOCS_EXAMPLE = '''
from typing import Any, List
from base_plugin import BasePlugin, HookResult, HookStrategy
from ui.settings import Header, Input, Text
__id__ = "hello_world"
__name__ = "Hello World"
class HelloWorldPlugin(BasePlugin):
    def on_plugin_load(self):
        self.add_on_send_message_hook()
        self.logger.info("loaded")
    def create_settings(self) -> List[Any]:
        return [Header(text="Hello"), Input(key="template", text="T", default="Hello, {name}!"),
                Text(text="More", create_sub_fragment=lambda: [Header(text="Inside")])]
    def on_send_message_hook(self, account: int, params: Any) -> HookResult:
        if not params.message.startswith(".hello"):
            return HookResult()
        params.message = self.get_setting("template", "Hello, {name}!").format(name=params.message[7:])
        return HookResult(strategy=HookStrategy.MODIFY, params=params)
'''

GHOST = '''
from base_plugin import BasePlugin, HookResult, HookStrategy
__id__ = "ghost"
__name__ = "Ghost"
class Ghost(BasePlugin):
    def on_plugin_load(self):
        self.add_hook("TL_messages_setTyping")
        self.add_hook("TL_account_updateStatus")
    def pre_request_hook(self, name, account, request):
        if name == "TL_account_updateStatus":
            request.offline = True
            return HookResult(strategy=HookStrategy.MODIFY, request=request)
        return HookResult(strategy=HookStrategy.CANCEL)
'''


def main():
    folder = tempfile.mkdtemp()
    app = App(folder)
    message = {"id": 5, "dialog_id": 42, "dialog_kind": "user", "sender_id": 42, "sender_kind": "user", "text": "привет", "date": 1}

    first = app.load(plugin(folder, "hello_world", DOCS_EXAMPLE))
    assert first.get("settings"), first
    assert app.call("send", text="обычный", dialog_id=1) == {}
    assert app.call("send", text=".hello Аня", dialog_id=1)["text"] == "Hello, Аня!"
    app.post(t="settings", id="hello_world", path=[])
    rows = app.wait(lambda m: m["t"] == "page")["rows"]
    assert [r["kind"] for r in rows] == ["header", "input", "text"] and rows[1]["value"] == "Hello, {name}!" and rows[2]["clickable"]
    app.post(t="changed", id="hello_world", path=[], index=1, value="Hi {name}")
    assert app.op("settings")["values"] == {"template": "Hi {name}"}
    assert app.call("send", text=".hello Bob", dialog_id=1)["text"] == "Hi Bob"
    app.post(t="settings", id="hello_world", path=[2])
    assert app.wait(lambda m: m["t"] == "page")["rows"][0]["text"] == "Inside"
    app.post(t="unload", id="hello_world")
    assert app.call("send", text=".hello Bob", dialog_id=1) == {}

    app.load(plugin(folder, "ghost", GHOST))
    assert app.call("request", name="TL_messages_setTyping") == {"cancel": True}
    assert app.call("request", name="TL_account_updateStatus", fields={"offline": False}) == {"offline": True}

    broken = app.load(plugin(folder, "android", "from org.telegram.ui.ActionBar import Theme\n"))
    assert broken["t"] == "error" and "org.telegram.ui" in broken["text"], broken
    assert app.load(plugin(folder, "syntax", "def (:\n"))["t"] == "error"
    app.load(plugin(folder, "raises", "from base_plugin import *\nclass A(BasePlugin):\n def on_plugin_load(self): self.add_on_send_message_hook()\n def on_send_message_hook(self, a, p): print('x'); 1/0\n"))
    assert app.call("send", text="не теряется", dialog_id=1) == {}
    assert any(m["t"] == "error" and m["id"] == "raises" and "ZeroDivision" in m["text"] for m in app.seen)
    app.post(t="unload", id="raises")

    for name in ("away", "typograf", "snippets", "remind"):
        assert app.load(ROOT / "plugins" / f"{name}.plugin")["t"] == "loaded", app.seen[-1]
    assert app.call("send", text='он сказал "да" - и ушёл .', dialog_id=1)["text"] == "он сказал «да» — и ушёл."
    assert app.call("send", text='код `a - b`', dialog_id=1) == {}
    assert app.call("send", text=".away", dialog_id=1) == {"cancel": True}
    app.post(t="message", a=message)
    assert app.op("send") | {"text": ""} == {"dialog_id": 42, "text": "", "entities": [], "reply_to": 5, "silent": False, "schedule": 0}
    app.post(t="message", a=message)
    assert app.call("ping")["sdk"]
    assert sum(m["t"] == "do" and m["op"] == "send" for m in app.seen) == 1
    assert app.call("send", text=".save тест длинный текст", dialog_id=1) == {"cancel": True}
    assert app.call("send", text=".s тест", dialog_id=1)["text"] == "длинный текст"
    menu = [m["a"] for m in app.seen if m["t"] == "do" and m["op"] == "hooks" and m["a"]["id"] == "snippets"][-1]["menu"]
    app.post(t="menu", id="snippets", item=menu[0]["id"], context={"dialog_id": 42, "message": message})
    assert app.op("settings")["values"]["list"]["t1"] == "привет"
    assert app.call("send", text=".remind 1s чай", dialog_id=1) == {"cancel": True}
    reminder = app.wait(lambda m: m["t"] == "do" and m["op"] == "send" and "чай" in m["a"]["text"], 9)["a"]
    assert reminder["dialog_id"] == 777

    app.load(pathlib.Path(__file__).parent.parent / "plugins" / "cleanlinks.plugin")
    for before, after in {
        "смотри https://youtu.be/abc?si=XYZ&t=10.": "смотри https://youtu.be/abc?t=10.",
        "https://shop.ru/a?id=5&utm_source=tg&utm_medium=x": "https://shop.ru/a?id=5",
        "https://x.com/a/status/1?s=20&t=abc": "https://x.com/a/status/1",
    }.items():
        assert app.call("send", text=before, dialog_id=1)["text"] == after, before
    for same in ("https://shop.ru/a?id=5&q=%D1%8F", "https://notx.com/?s=1&t=2", "без ссылок"):
        assert app.call("send", text=same, dialog_id=1).get("text", same) == same, same
    app.load(plugin(folder, "tools", '''
from base_plugin import *
from client_utils import send_text, send_document, run_on_queue
from android_utils import run_on_ui_thread, copy_to_clipboard
from ui.alert import AlertDialogBuilder
from java.util import Locale
class T(BasePlugin):
    def on_plugin_load(self):
        send_text(1, "**жир** 😀 [ссылка](https://a.b) `x*y`", parse_mode="Markdown")
        send_text(1, "<b>a&amp;b</b><br><a href='https://c.d'>z</a>", parse_mode="HTML")
        b = AlertDialogBuilder(None).set_title(Locale.getDefault().getLanguage())
        b.set_positive_button("OK", lambda box, which: (copy_to_clipboard("ok"), box.dismiss())); b.show()
        run_on_queue(lambda: run_on_ui_thread(lambda: copy_to_clipboard("thread")))
'''))
    sent = [m["a"] for m in app.seen if m["t"] == "do" and m["op"] == "send"][-2:]
    assert sent[0]["text"] == "жир 😀 ссылка x*y", sent[0]
    assert [(e["type"], e["offset"], e["length"]) for e in sent[0]["entities"]] == [("bold", 0, 3), ("text_link", 7, 6), ("code", 14, 3)], sent[0]
    assert sent[1]["text"] == "a&b\nz" and sent[1]["entities"][1]["url"] == "https://c.d"
    box = [m["a"] for m in app.seen if m["t"] == "do" and m["op"] == "box"][-1]
    assert box["title"] == "ru" and box["buttons"][0]["text"] == "OK"
    if not any(m["t"] == "do" and m["op"] == "copy" for m in app.seen):
        assert app.op("copy")["text"] == "thread"
    app.post(t="box", box=box["box"], kind="button", which=-1)
    assert app.op("copy")["text"] == "ok"
    app.post(t="quit")
    assert app.process.wait(5) == 0
    print("all good,", len(app.seen), "messages")


main()