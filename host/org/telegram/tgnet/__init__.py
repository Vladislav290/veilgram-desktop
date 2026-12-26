import tl


class _TLRPC:
    def __getattr__(self, name):
        if name.startswith("__"):
            raise AttributeError(name)
        return lambda **fields: tl.TLObject(name, **fields)


TLRPC = _TLRPC()