"""ui.bulletin of exteraGram: bulletins become toasts."""
import threading

import bridge


def _show(text):
    bridge.do("toast", text=str(text))


class BulletinHelper:
    DURATION_SHORT = 1500
    DURATION_LONG = 2750
    DURATION_PROLONG = 5000

    @classmethod
    def show_info(cls, message, fragment=None):
        _show(message)

    show_error = show_info
    show_success = show_info

    @classmethod
    def show_simple(cls, text, icon_res_id=0, fragment=None):
        _show(text)

    @classmethod
    def show_two_line(cls, title, subtitle, icon_res_id=0, fragment=None):
        _show(f"{title}\n{subtitle}")

    @classmethod
    def show_with_button(cls, text, icon_res_id=0, button_text="OK", on_click=None, fragment=None, duration=5000):
        from ui.alert import AlertDialogBuilder
        box = AlertDialogBuilder(None).set_message(text)
        box.set_positive_button(button_text, lambda b, w: on_click and on_click())
        box.show()

    @classmethod
    def show_undo(cls, text, on_undo, on_action=None, subtitle=None, fragment=None):
        import host
        timer = threading.Timer(5, lambda: on_action and host.run_on_main(on_action))
        timer.daemon = True

        def undo(box, which):
            timer.cancel()
            on_undo()

        from ui.alert import AlertDialogBuilder
        message = f"{text}\n{subtitle}" if subtitle else text
        AlertDialogBuilder(None).set_message(message).set_positive_button("Undo", undo).show()
        timer.start()

    @classmethod
    def show_copied_to_clipboard(cls, message=None, fragment=None):
        _show(message or "Copied")

    @classmethod
    def show_link_copied(cls, is_private_link_info=False, fragment=None):
        _show("Link copied")

    @classmethod
    def show_file_saved_to_gallery(cls, is_video=False, amount=1, fragment=None):
        _show("Saved")

    @classmethod
    def show_file_saved_to_downloads(cls, file_type_enum_name="UNKNOWN", amount=1, fragment=None):
        _show("Saved")