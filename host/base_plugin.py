"""base_plugin of exteraGram, for the desktop."""
import dataclasses
import enum
import logging
import uuid
from typing import Any, Callable, Dict, List, Optional

import bridge


class HookStrategy(enum.Enum):
    DEFAULT = "DEFAULT"
    CANCEL = "CANCEL"
    MODIFY = "MODIFY"
    MODIFY_FINAL = "MODIFY_FINAL"


class AppEvent(enum.Enum):
    START = "START"
    STOP = "STOP"
    PAUSE = "PAUSE"
    RESUME = "RESUME"


class MenuItemType(enum.Enum):
    MESSAGE_CONTEXT_MENU = "message"
    DRAWER_MENU = "drawer"
    MAIN_MENU = "drawer_main"
    CHAT_ACTION_MENU = "chat"
    PROFILE_ACTION_MENU = "profile"


@dataclasses.dataclass
class HookResult:
    strategy: HookStrategy = HookStrategy.DEFAULT
    request: Any = None
    response: Any = None
    update: Any = None
    updates: Any = None
    params: Any = None


@dataclasses.dataclass
class MenuItemData:
    menu_type: MenuItemType
    text: str
    on_click: Callable[[Dict[str, Any]], None]
    item_id: Optional[str] = None
    icon: Optional[str] = None
    subtext: Optional[str] = None
    condition: Optional[str] = None
    priority: int = 0
    on_long_click: Optional[Callable[[Dict[str, Any]], None]] = None


class XposedHook:
    pass


class MethodHook:
    pass


class MethodReplacement:
    pass


class PluginLogger(logging.LoggerAdapter):
    def dump(self, value):
        self.debug("%r", value)


class BasePlugin:
    # Filled by the host before on_plugin_load().
    id = ""
    name = ""
    description = ""
    author = ""
    version = "1.0"
    icon = ""
    enabled = True
    error_message = None

    def __init__(self):
        self._settings = {}
        self._hooks = {}
        self._menu = {}
        self._send_hook = None
        self.logger = PluginLogger(logging.getLogger("plugin"), {})

    # To be overridden.

    def on_plugin_load(self):
        pass

    def on_plugin_unload(self):
        pass

    def on_app_event(self, event_type: AppEvent):
        pass

    def create_settings(self) -> List[Any]:
        return []

    def on_send_message_hook(self, account: int, params: Any) -> HookResult:
        return HookResult()

    def pre_request_hook(self, request_name: str, account: int, request: Any) -> HookResult:
        return HookResult()

    def post_request_hook(self, request_name: str, account: int, response: Any, error: Any) -> HookResult:
        return HookResult()

    def on_update_hook(self, update_name: str, account: int, update: Any) -> HookResult:
        return HookResult()

    def on_updates_hook(self, container_name: str, account: int, updates: Any) -> HookResult:
        return HookResult()

    # For plugins.

    def log(self, message):
        self.logger.info("%s", message)

    def getName(self):
        return self.name

    def getId(self):
        return self.id

    def add_on_send_message_hook(self, priority: int = 0):
        self._send_hook = priority
        self._publish()

    def remove_on_send_message_hook(self):
        self._send_hook = None
        self._publish()

    def add_hook(self, name: str, match_substring: bool = False, priority: int = 0):
        self._hooks[name] = (match_substring, priority)
        self._publish()

    def remove_hook(self, name: str):
        self._hooks.pop(name, None)
        self._publish()

    def _listens(self, name):
        found = [p for hook, (part, p) in self._hooks.items()
                 if hook == name or (part and hook in name)]
        return max(found) if found else None

    def add_menu_item(self, item: MenuItemData) -> str:
        item.item_id = item.item_id or uuid.uuid4().hex
        self._menu[item.item_id] = item
        self._publish()
        return item.item_id

    def remove_menu_item(self, item_id: str) -> bool:
        found = self._menu.pop(item_id, None) is not None
        self._publish()
        return found

    def get_setting(self, key: str, default: Any = None) -> Any:
        return self._settings.get(key, default)

    def set_setting(self, key: str, value: Any, reload_settings: bool = False):
        self._settings[key] = value
        self._store(reload_settings)

    def export_settings(self) -> Dict[str, Any]:
        return dict(self._settings)

    def import_settings(self, settings: Dict[str, Any], reload_settings: bool = True):
        self._settings.update(settings)
        self._store(reload_settings)

    def client(self, account: int = 0):
        import client_utils
        return client_utils

    def hook_method(self, *args, **kwargs):
        raise NotImplementedError("Java methods can be hooked only on Android")

    hook_all_methods = hook_method
    hook_all_constructors = hook_method

    def _store(self, reload_settings):
        bridge.do("settings", id=self.id, values=self._settings, reload=bool(reload_settings))

    def _publish(self):
        if not self.id:
            return
        menu = sorted(self._menu.values(), key=lambda item: -item.priority)
        bridge.do(
            "hooks", id=self.id, send=self._send_hook is not None,
            names=[[name, part] for name, (part, _) in self._hooks.items()],
            menu=[{"id": m.item_id, "type": getattr(m.menu_type, "value", str(m.menu_type)),
                   "text": m.text, "subtext": m.subtext or ""} for m in menu])