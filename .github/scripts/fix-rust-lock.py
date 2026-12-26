import sys

# Patches the cloned FAgram prepare.py so that the generated tdesktop_rust crate
# is built from the pinned Cargo.toml and Cargo.lock in this repository (cargo
# allows a yanked crate that is already in the lock file). Only the Windows
# commands of the tdesktop_rust stage change. The files are read from the
# veilgram-desktop checkout at %GITHUB_WORKSPACE%\veil, which no prepare stage
# deletes. The Windows checkout of FAgram has CRLF line endings (text=auto),
# the repository copy has LF, so both are accepted and the file keeps its own.
BS = "\\"
SRC = '"%GITHUB_WORKSPACE%' + BS + BS + 'veil' + BS + BS + '.github' + BS + BS + 'tdesktop-rust' + BS + BS
OLD = [
    "    cargo add --path .." + BS + BS + "tlottie --features c-api",
    "    cargo add --path .." + BS + BS + "wallet-engine",
    "    cargo rustc --lib --release ^",
]
NEW = [
    "    copy /Y " + SRC + 'Cargo.toml" .',
    "    copy /Y " + SRC + 'Cargo.lock" .',
    "    cargo rustc --locked --lib --release ^",
]


def block(lines, eol):
    return eol.join(lines).encode() + eol.encode()


path = sys.argv[1]
with open(path, "rb") as f:
    data = f.read()

eols = ["\r\n", "\n"]
patched = [eol for eol in eols if data.count(block(NEW, eol)) == 1]
original = [(eol, data.count(block(OLD, eol))) for eol in eols]
original = [(eol, n) for eol, n in original if n]

if len(patched) == 1 and not original:
    print("prepare.py already patched")
    sys.exit(0)
if patched or len(original) != 1 or original[0][1] != 1:
    print("::error::Unexpected prepare.py: the tdesktop_rust commands were not found exactly once")
    sys.exit(1)
eol = original[0][0]
with open(path, "wb") as f:
    f.write(data.replace(block(OLD, eol), block(NEW, eol)))
print("prepare.py patched (%s line endings)" % ("CRLF" if eol == "\r\n" else "LF"))
