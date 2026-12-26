"""The few names of org.telegram.messenger that have a meaning on desktop."""
from tl import MessageObject


class _Names:
    def __getattr__(self, name):
        if name.startswith("__"):
            raise AttributeError(name)
        return 0


class R:
    raw = drawable = string = _Names()


class UserConfig:
    selectedAccount = 0