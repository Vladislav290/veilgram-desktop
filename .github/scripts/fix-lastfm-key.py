import os
import sys

# FAgram's Telegram/CMakeLists.txt always passes
# TDESKTOP_LASTFM_API_KEY=<value> as a compile definition. When no Last.fm key
# is given the value is empty, yet the macro is still defined, so
# fa/lastfm/fa_lastfm_config.h takes the "#if defined" branch and
# QT_STRINGIFY(TDESKTOP_LASTFM_API_KEY) gets no argument, which MSVC rejects.
# Removing the definition while the key is empty makes the header use its
# "#else" branch (DefaultLastFmApiKey = ""), which is the intended result.
# The Windows checkout may have CRLF line endings, so they are preserved.

LINE = b"    TDESKTOP_LASTFM_API_KEY=" + bytes([0x24, 0x7B]) + b"TDESKTOP_LASTFM_API_KEY" + bytes([0x7D])

path = sys.argv[1]
key = os.environ.get("TDESKTOP_LASTFM_API_KEY") or os.environ.get("LASTFM_API_KEY") or ""
if key.strip():
    print("A Last.fm key is set, leaving CMakeLists.txt unchanged")
    sys.exit(0)

with open(path, "rb") as f:
    data = f.read()
lines = data.split(b"\n")
hits = [i for i, l in enumerate(lines) if l.rstrip(b"\r") == LINE]
if not hits and LINE.strip() not in data:
    print("CMakeLists.txt already has no empty Last.fm key definition")
    sys.exit(0)
if len(hits) != 1:
    print("::error::Unexpected CMakeLists.txt: the Last.fm key definition was not found exactly once")
    sys.exit(1)
del lines[hits[0]]
with open(path, "wb") as f:
    f.write(b"\n".join(lines))
print("Removed the empty TDESKTOP_LASTFM_API_KEY compile definition")
