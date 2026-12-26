"""ui.settings of exteraGram, for the desktop."""
import dataclasses
from typing import Any, Callable, List, Optional


@dataclasses.dataclass
class Header:
    text: str


@dataclasses.dataclass
class Divider:
    text: Optional[str] = None


@dataclasses.dataclass
class Switch:
    key: str
    text: str
    default: bool = False
    subtext: Optional[str] = None
    icon: Optional[str] = None
    on_change: Optional[Callable] = None
    on_long_click: Optional[Callable] = None
    link_alias: Optional[str] = None


@dataclasses.dataclass
class Selector:
    key: str
    text: str
    default: int = 0
    items: List[str] = dataclasses.field(default_factory=list)
    icon: Optional[str] = None
    on_change: Optional[Callable] = None
    on_long_click: Optional[Callable] = None
    link_alias: Optional[str] = None


@dataclasses.dataclass
class Input:
    key: str
    text: str
    default: str = ""
    subtext: Optional[str] = None
    icon: Optional[str] = None
    on_change: Optional[Callable] = None
    on_long_click: Optional[Callable] = None
    link_alias: Optional[str] = None


@dataclasses.dataclass
class EditText:
    key: str
    hint: str = ""
    default: str = ""
    multiline: bool = False
    max_length: int = 0
    mask: Optional[str] = None
    on_change: Optional[Callable] = None


@dataclasses.dataclass
class Text:
    text: str
    subtext: Optional[str] = None
    icon: Optional[str] = None
    accent: bool = False
    red: bool = False
    on_click: Optional[Callable] = None
    on_long_click: Optional[Callable] = None
    create_sub_fragment: Optional[Callable[[], List[Any]]] = None
    link_alias: Optional[str] = None


@dataclasses.dataclass
class Custom:
    """Android views can't be shown here, such rows are skipped."""
    item: Any = None
    view: Any = None
    factory: Any = None
    factory_args: Any = None
    on_click: Optional[Callable] = None
    on_long_click: Optional[Callable] = None
    create_sub_fragment: Optional[Callable] = None
    link_alias: Optional[str] = None


class SimpleSettingFactory:
    def __init__(self, *args, **kwargs):
        self.instance = self
        self.java = self

    def __call__(self, *args, **kwargs):
        return Custom(factory=self, factory_args=args)

    def release(self):
        pass