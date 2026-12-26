"""Only java.util.Locale, plugins use it to choose their language."""


def _missing(*args, **kwargs):
    raise NotImplementedError("Java exists only on Android")


jclass = dynamic_proxy = static_proxy = jarray = _missing