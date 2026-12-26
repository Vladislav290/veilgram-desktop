"""Talks to the app: one JSON object per line, stdin in, stdout out."""
import itertools
import json
import os
import sys
import threading

_out = os.fdopen(os.dup(1), "w", encoding="utf-8", newline="\n", buffering=1)
_lock = threading.Lock()
_ids = itertools.count(1)
_waiting = {}
_timeout = 10


def post(message):
    line = json.dumps(message, ensure_ascii=False, default=str)
    with _lock:
        _out.write(line + "\n")
        _out.flush()


def do(op, **args):
    """Asks the app to do something and does not wait."""
    post({"t": "do", "op": op, "a": args})


def ask(op, **args):
    """Asks the app and waits for the answer."""
    number = next(_ids)
    event = threading.Event()
    slot = _waiting[number] = [event, None]
    post({"t": "do", "n": number, "op": op, "a": args})
    try:
        if not event.wait(_timeout):
            raise TimeoutError(f"the app did not answer: {op}")
    finally:
        _waiting.pop(number, None)
    answer = slot[1]
    if isinstance(answer, dict) and answer.get("error"):
        raise RuntimeError(answer["error"])
    return answer


def answered(number, value):
    slot = _waiting.get(number)
    if slot:
        slot[1] = value
        slot[0].set()


class _Log:
    encoding = "utf-8"

    def __init__(self, level):
        self.level = level
        self.rest = ""

    def write(self, text):
        self.rest += str(text)
        *lines, self.rest = self.rest.split("\n")
        for line in lines:
            if line.strip():
                post({"t": "log", "level": self.level, "text": line[:4000]})
        return len(text)

    def flush(self):
        pass

    def isatty(self):
        return False


def capture_output():
    # A print() inside a plugin must not break the protocol.
    null = os.open(os.devnull, os.O_WRONLY)
    os.dup2(null, 1)
    sys.stdout = _Log("info")
    sys.stderr = _Log("error")