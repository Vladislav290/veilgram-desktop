"""ui.alert of exteraGram: dialogs become the app's own boxes."""
import itertools

import bridge

_ids = itertools.count(1)
shown = {}


class AlertDialogBuilder:
    ALERT_TYPE_MESSAGE = 0
    ALERT_TYPE_LOADING = 2
    ALERT_TYPE_SPINNER = 3
    BUTTON_POSITIVE = -1
    BUTTON_NEGATIVE = -2
    BUTTON_NEUTRAL = -3

    def __init__(self, context=None, progress_style=0, resources_provider=None):
        self._id = 0
        self._style = progress_style
        self._title = ""
        self._message = ""
        self._items = []
        self._on_item = None
        self._buttons = {}
        self._red = set()
        self._on_dismiss = None
        self._on_cancel = None

    def set_title(self, title):
        self._title = str(title)
        return self

    def set_message(self, message):
        self._message = str(message)
        return self

    def set_items(self, items, listener=None, icons=None):
        self._items = [str(item) for item in items]
        self._on_item = listener
        return self

    def set_positive_button(self, text, listener=None):
        self._buttons[self.BUTTON_POSITIVE] = (str(text), listener)
        return self

    def set_negative_button(self, text, listener=None):
        self._buttons[self.BUTTON_NEGATIVE] = (str(text), listener)
        return self

    def set_neutral_button(self, text, listener=None):
        self._buttons[self.BUTTON_NEUTRAL] = (str(text), listener)
        return self

    def make_button_red(self, button_type):
        self._red.add(button_type)
        return self

    def set_on_dismiss_listener(self, listener=None):
        self._on_dismiss = listener
        return self

    def set_on_cancel_listener(self, listener=None):
        self._on_cancel = listener
        return self

    set_on_back_button_listener = set_on_cancel_listener

    def _nothing(self, *args, **kwargs):
        return self

    # Only decoration, or impossible without Android views.
    set_view = set_message_text_view_clickable = set_top_image = _nothing
    set_top_drawable = set_top_animation = set_dim_enabled = _nothing
    set_dialog_button_color_key = set_blurred_background = _nothing
    set_cancelable = set_canceled_on_touch_outside = set_progress = _nothing

    def create(self):
        return self

    def show(self):
        self._id = next(_ids)
        shown[self._id] = self
        bridge.do(
            "box", box=self._id, title=self._title, message=self._message,
            items=self._items, loading=self._style != self.ALERT_TYPE_MESSAGE,
            buttons=[{"id": key, "text": text, "red": key in self._red}
                     for key, (text, _) in self._buttons.items()])
        return self

    def dismiss(self):
        if shown.pop(self._id, None):
            bridge.do("box_close", box=self._id)
            if self._on_dismiss:
                self._on_dismiss(self)

    def get_dialog(self):
        return self if self._id in shown else None

    def get_button(self, button_type):
        return None

    def _event(self, kind, which):
        if kind == "closed":
            if shown.pop(self._id, None):
                for listener in (self._on_cancel, self._on_dismiss):
                    if listener:
                        listener(self, -1) if listener is self._on_cancel else listener(self)
            return
        listener = self._on_item if kind == "item" else self._buttons.get(which, ("", None))[1]
        if listener:
            listener(self, which)
        else:
            self.dismiss()