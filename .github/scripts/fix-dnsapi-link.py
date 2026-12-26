import sys

# Qt's static Qt6Network on Windows uses the DNS API (qdnslookup_win.cpp and
# qhostinfo_win.cpp) and lists dnsapi among its system libraries, but FAgram
# links the Qt .lib files directly, so dnsapi.lib never reaches the linker and
# fagram.exe fails with unresolved DnsFree, DnsQuery_W,
# DnsWriteQuestionToBuffer_W and DnsExtractRecordsFromMessage_W.
# This adds dnsapi to the MSVC link libraries of Telegram in the cloned tree.
# CRLF and LF line endings are both kept as they are.

ANCHOR = b"        delayimp"
ADDED = b"        dnsapi"




path = sys.argv[1]
with open(path, "rb") as f:
    data = f.read()
lines = data.split(b"\n")


def bare(line):
    return line.rstrip(b"\r")


hits = [i for i, l in enumerate(lines) if bare(l) == ANCHOR]
if any(bare(l) == ADDED for l in lines):
    print("dnsapi is already linked")
    sys.exit(0)
if len(hits) != 1:
    print("::error::Unexpected CMakeLists.txt: the delayimp link line was not found exactly once")
    sys.exit(1)
i = hits[0]
eol = b"\r" if lines[i].endswith(b"\r") else b""
lines.insert(i + 1, ADDED + eol)
with open(path, "wb") as f:
    f.write(b"\n".join(lines))
print("Added dnsapi to the link libraries of Telegram")
