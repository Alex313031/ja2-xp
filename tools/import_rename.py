#!/usr/bin/env python3
"""One-time import step: replace spaces by '_' in all file and directory names
and write docs/RENAMED_FILES.md. Kept as documentation of what was done."""
import subprocess

files = subprocess.run(["git", "ls-files", "-z"], check=True, capture_output=True).stdout.decode().split("\0")
renames = [(f, f.replace(" ", "_")) for f in files if " " in f]
targets = {}
for f in files:
    if f and targets.setdefault(f.replace(" ", "_").lower(), f) != f:
        raise SystemExit(f"name collision: {f}")

import os
for old, new in renames:
    os.makedirs(os.path.dirname(new) or ".", exist_ok=True)
    subprocess.run(["git", "mv", old, new], check=True)

with open("docs/RENAMED_FILES.md", "w") as out:
    out.write("# Renamed files\n\nSpaces in file and directory names became `_`. Upper/lower case is unchanged.\n\n")
    out.write("| Original | ja2-cealed |\n|---|---|\n")
    for old, new in renames:
        out.write(f"| `{old}` | `{new}` |\n")
print(len(renames), "files renamed")
