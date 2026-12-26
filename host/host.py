"""Runs exteraGram plugins for Veilgram.

The app starts one such process for all the plugins. If a plugin hangs or
crashes, only this process is restarted, the app keeps working.
"""
import dataclasses
import heapq
import importlib.machinery
import importlib.util
import itertools
import json
import logging
import os
import queue
import subprocess
import sys
import threading
import time
import traceback

import bridge

SDK_VERSION = "1.4.5.0"

plugins_dir = os.getcwd()
language = "en"
plugins = {}
_tasks = queue.Queue()
_delayed = []
_order = itertools.count()
_main = threading.current_thread()
_pages = {}


def guarded(fn):
    def run():
        try:
            fn()
        except Exception:
            traceback.print_exc()
    return run


def run_on_main(fn, delay=0):
    _tasks.put((time.monotonic() + max(delay, 0) / 1000, next(_order), guarded(fn)))


class _Handler(logging.Handler):
    def emit(self, record):
        bridge.post({"t": "log", "level": record.levelname.lower(), "id": record.name.removeprefix("plugin."),
                     "text": self.format(record)[:4000]})


def _fail(plugin_id, error=None):
    text = "".join(traceback.format_exception(error)) if error else traceback.format_exc()
    bridge.post({"t": "error", "id": plugin_id, "text": text[-4000:]})


def _load(message):
    import base_plugin
    plugin_id, path = message["id"], message["path"]
    _unload(plugin_id)
    name = "veil_plugin_" + plugin_id.replace("-", "_")
    try:
        loader = importlib.machinery.SourceFileLoader(name, path)
        spec = importlib.util.spec_from_file_location(name, path, loader=loader)
        module = importlib.util.module_from_spec(spec)
        sys.modules[name] = module
        spec.loader.exec_module(module)
        # __module__ can't be compared with the name: plugins redefine __name__.
        found = [value for value in vars(module).values()
                 if isinstance(value, type) and issubclass(value, base_plugin.BasePlugin)
                 and value.__module__ != "base_plugin"]
        if not found:
            raise TypeError("no class inherits from BasePlugin")
        plugin = found[-1].__new__(found[-1])
        base_plugin.BasePlugin.__init__(plugin)
        plugin.id = plugin_id
        for key in ("name", "description", "author", "version", "icon"):
            setattr(plugin, key, getattr(module, f"__{key}__", getattr(plugin, key)))
        plugin._settings = dict(message.get("settings") or {})
        plugin.logger = base_plugin.PluginLogger(logging.getLogger("plugin." + plugin_id), {})
        if found[-1].__init__ is not base_plugin.BasePlugin.__init__:
            settings, logger = plugin._settings, plugin.logger
            plugin.__init__()
            plugin.id, plugin._settings, plugin.logger = plugin_id, settings, logger
        plugins[plugin_id] = plugin
        plugin.on_plugin_load()
        plugin._publish()
        has_settings = type(plugin).create_settings is not base_plugin.BasePlugin.create_settings
        bridge.post({"t": "loaded", "id": plugin_id, "settings": has_settings})
    except BaseException as error:
        plugins.pop(plugin_id, None)
        _fail(plugin_id, error)


def _unload(plugin_id):
    plugin = plugins.pop(plugin_id, None)
    if not plugin:
        return
    try:
        plugin.on_plugin_unload()
    except Exception:
        _fail(plugin_id)
    sys.modules.pop("veil_plugin_" + plugin_id.replace("-", "_"), None)
    for key in [k for k in _pages if k[0] == plugin_id]:
        del _pages[key]


def _send_hook(data):
    from base_plugin import HookStrategy
    import tl
    params = tl.SendMessageParams(data)
    changed = False
    order = sorted((p for p in plugins.values() if p._send_hook is not None), key=lambda p: -p._send_hook)
    for plugin in order:
        bridge.post({"t": "busy", "id": plugin.id})
        try:
            result = plugin.on_send_message_hook(data.get("account", 0), params)
        except Exception:
            _fail(plugin.id)
            continue
        strategy = getattr(result, "strategy", HookStrategy.DEFAULT)
        if strategy == HookStrategy.CANCEL:
            return {"cancel": True}
        if strategy in (HookStrategy.MODIFY, HookStrategy.MODIFY_FINAL):
            params = result.params or params
            changed = True
            if strategy == HookStrategy.MODIFY_FINAL:
                break
    if not changed:
        return {}
    entities = params.entities if params.message != data.get("text") else data.get("entities")
    return {"text": str(params.message or ""),
            "entities": [e for e in entities or [] if isinstance(e, dict)]}


def _request_hook(data):
    """Only for the requests the app asks about: typing, online, read."""
    from base_plugin import HookStrategy
    import tl
    name = data["name"]
    request = tl.TLObject(name, **data.get("fields", {}))
    for plugin in list(plugins.values()):
        if plugin._listens(name) is None:
            continue
        bridge.post({"t": "busy", "id": plugin.id})
        try:
            result = plugin.pre_request_hook(name, data.get("account", 0), request)
        except Exception:
            _fail(plugin.id)
            continue
        strategy = getattr(result, "strategy", HookStrategy.DEFAULT)
        if strategy == HookStrategy.CANCEL:
            return {"cancel": True}
        if strategy in (HookStrategy.MODIFY, HookStrategy.MODIFY_FINAL):
            request = result.request or request
    if name == "TL_account_updateStatus":
        return {"offline": bool(getattr(request, "offline", False))}
    return {}


def _new_message(data):
    import tl
    message = tl.MessageObject(data)
    name = "TL_updateNewMessage" if data.get("dialog_kind") in ("user", "bot", "chat") else "TL_updateNewChannelMessage"
    update = tl.TLObject(name, message=message.messageOwner, pts=0, pts_count=0)
    updates = tl.TLObject("TL_updates", updates=[update], users=[], chats=[])
    for plugin in list(plugins.values()):
        for hook, method, value in ((name, plugin.on_update_hook, update),
                                    ("TL_updates", plugin.on_updates_hook, updates)):
            if plugin._listens(hook) is None:
                continue
            try:
                method(hook, data.get("account", 0), value)
            except Exception:
                _fail(plugin.id)


def _menu_click(message):
    import tl
    plugin = plugins.get(message["id"])
    item = plugin and plugin._menu.get(message["item"])
    if not item:
        return
    data = message.get("context") or {}
    context = {"account": data.get("account", 0), "dialog_id": data.get("dialog_id", 0),
               "fragment": None, "context": None}
    if data.get("message"):
        context["message"] = tl.MessageObject(data["message"])
        context["groupedMessages"] = None
    if data.get("user"):
        context["user"] = tl.make_user(data["user"])
        context["userId"] = data["user"]["id"]
    if data.get("chat"):
        context["chat"] = tl.make_chat(data["chat"])
        context["chatId"] = abs(data["chat"]["id"])
    try:
        item.on_click(context)
    except Exception:
        _fail(plugin.id)


def _row(row, plugin):
    kind = type(row).__name__
    if kind == "Custom" or not dataclasses.is_dataclass(row):
        return None
    result = {"kind": kind.lower()}
    for field in dataclasses.fields(row):
        value = getattr(row, field.name)
        if value is None or callable(value):
            continue
        result[field.name] = value
    if kind in ("Switch", "Selector", "Input", "EditText"):
        result["value"] = plugin.get_setting(row.key, row.default)
        result.pop("default", None)
    if kind == "Text":
        result["clickable"] = bool(row.on_click or row.create_sub_fragment)
        result["sub"] = bool(row.create_sub_fragment)
    return result


def _settings(message):
    plugin = plugins.get(message["id"])
    if not plugin:
        return
    path = tuple(message.get("path") or [])
    try:
        rows = plugin.create_settings() or []
        for index in path:
            rows = rows[index].create_sub_fragment() or []
        _pages[plugin.id, path] = rows
        shown = [(i, _row(row, plugin)) for i, row in enumerate(rows)]
        bridge.post({"t": "page", "id": plugin.id, "path": list(path),
                     "rows": [dict(row, index=i) for i, row in shown if row]})
    except Exception:
        _fail(plugin.id)


def _changed(message):
    plugin = plugins.get(message["id"])
    rows = _pages.get((message["id"], tuple(message.get("path") or [])), [])
    if not plugin or message["index"] >= len(rows):
        return
    row = rows[message["index"]]
    try:
        if "value" in message:
            plugin.set_setting(row.key, message["value"])
            if row.on_change:
                row.on_change(message["value"])
        elif getattr(row, "on_click", None):
            row.on_click(None)
    except Exception:
        _fail(plugin.id)


def _install(message):
    """pip for __requirements__, away from the main thread."""
    target = os.path.join(plugins_dir, ".libs")

    def run():
        done = subprocess.run(
            [sys.executable, "-X", "utf8", "-m", "pip", "install", "--disable-pip-version-check", "--no-input",
             "--only-binary=:all:", "--upgrade", "--target", target, *message["packages"]],
            capture_output=True, text=True, encoding="utf-8", errors="replace", stdin=subprocess.DEVNULL,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
        importlib.invalidate_caches()
        text = "" if done.returncode == 0 else (done.stderr or done.stdout)[-2000:]
        bridge.post({"t": "installed", "id": message["id"], "error": text})

    threading.Thread(target=run, daemon=True).start()


def _app_event(message):
    from base_plugin import AppEvent
    for plugin in list(plugins.values()):
        try:
            plugin.on_app_event(AppEvent[message["name"]])
        except Exception:
            _fail(plugin.id)


def _box_event(message):
    from ui import alert
    box = alert.shown.get(message["box"])
    if box:
        box._event(message["kind"], message.get("which", 0))


_calls = {"send": _send_hook, "request": _request_hook, "ping": lambda data: {"sdk": SDK_VERSION}}
_events = {
    "load": _load, "unload": lambda m: _unload(m["id"]), "message": lambda m: _new_message(m["a"]),
    "menu": _menu_click, "settings": _settings, "changed": _changed, "install": _install,
    "app": _app_event, "box": _box_event,
}


def _dispatch(message):
    kind = message["t"]
    if kind == "call":
        answer = {}
        try:
            answer = _calls[message["k"]](message.get("a") or {})
        except Exception:
            traceback.print_exc()
        bridge.post({"t": "ret", "n": message["n"], "r": answer})
    elif kind in _events:
        _events[kind](message)


def _read():
    for line in sys.stdin.buffer:
        try:
            message = json.loads(line)
        except ValueError:
            continue
        if message["t"] == "done":
            bridge.answered(message["n"], message.get("r"))
        elif message["t"] == "quit":
            break
        else:
            # A flood of new messages must not delay what the user does.
            urgent = message["t"] != "message"
            _tasks.put((0 if urgent else time.monotonic(), next(_order), lambda m=message: _dispatch(m)))
    _tasks.put((0, next(_order), None))


def main():
    global plugins_dir, language
    sys.modules["host"] = sys.modules[__name__]
    options = json.loads(sys.argv[1]) if len(sys.argv) > 1 else {}
    plugins_dir = options.get("folder") or plugins_dir
    language = options.get("language") or language
    sys.path.append(os.path.join(plugins_dir, ".libs"))
    bridge.capture_output()
    root = logging.getLogger()
    root.addHandler(_Handler())
    root.setLevel(logging.INFO)
    threading.Thread(target=_read, daemon=True).start()
    bridge.post({"t": "ready", "sdk": SDK_VERSION})

    while True:
        wait = max(_delayed[0][0] - time.monotonic(), 0) if _delayed else None
        try:
            heapq.heappush(_delayed, _tasks.get(timeout=wait))
            while True:
                heapq.heappush(_delayed, _tasks.get_nowait())
        except queue.Empty:
            pass
        if not _delayed or _delayed[0][0] > time.monotonic():
            continue
        task = heapq.heappop(_delayed)[2]
        if task is None:
            break
        guarded(task)()
    _app_event({"name": "STOP"})
    for plugin_id in list(plugins):
        _unload(plugin_id)