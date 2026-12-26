"""android_utils of exteraGram, for the desktop."""
import bridge
import host


def log(data):
    print(data)


def run_on_ui_thread(func, delay=0):
    host.run_on_main(func, delay)


def copy_to_clipboard(text):
    bridge.do("copy", text=str(text))


class R:
    def __init__(self, fn):
        self.run = fn

    def __call__(self):
        return self.run()


class OnClickListener:
    def __init__(self, fn):
        self.onClick = fn


class OnLongClickListener:
    def __init__(self, fn):
        self.onLongClick = fn