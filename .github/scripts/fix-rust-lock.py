import sys

# Patches the cloned FAgram prepare.py so that the generated tdesktop_rust crate
# is built from the pinned Cargo.toml and Cargo.lock in this repository (cargo
# allows a yanked crate that is already in the lock file). Only the Windows
# commands of the tdesktop_rust stage change. The files are read from the
# veilgram-desktop checkout at %GITHUB_WORKSPACE%\veil, which no prepare stage
# deletes.
BS = "\\"
SRC = '"%GITHUB_WORKSPACE%' + BS + BS + 'veil' + BS + BS + '.github' + BS + BS + 'tdesktop-rust' + BS + BS
OLD = (
    "    cargo add --path .." + BS + BS + "tlottie --features c-api\n"
    "    cargo add --path .." + BS + BS + "wallet-engine\n"
    "    cargo rustc --lib --release ^\n"
).encode()
NEW = (
    "    copy /Y " + SRC + "Cargo.toml\" .\n"
    "    copy /Y " + SRC + "Cargo.lock\" .\n"
    "    cargo rustc --locked --lib --release ^\n"
).encode()

path = sys.argv[1]
with open(path, "rb") as f:
    data = f.read()
if data.count(NEW) == 1 and data.count(OLD) == 0:
    print("prepare.py already patched")
    sys.exit(0)
if data.count(OLD) != 1:
    print("::error::Unexpected prepare.py: the tdesktop_rust commands were not found exactly once")
    sys.exit(1)
with open(path, "wb") as f:
    f.write(data.replace(OLD, NEW))
print("prepare.py patched")
