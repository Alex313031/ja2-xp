#!/usr/bin/env python3
"""One-time import step: convert the legacy encoded source files to UTF-8.
Every converted file is checked to give the original bytes when converted back."""
import pathlib

SPECIAL = {
    "_RussianText.c": "cp1251",
    "_PolishText.c": "cp1250",
    "Font_Control.c": "big5",  # name of a Chinese Windows font
}

for path in sorted(p for p in pathlib.Path(".").rglob("*") if p.suffix.lower() in (".c", ".h", ".cpp", ".rc")):
    data = path.read_bytes()
    if data.isascii():
        continue
    encoding = SPECIAL.get(path.name, "cp1252")
    text = data.decode(encoding)
    assert text.encode(encoding) == data, path
    path.write_bytes(text.encode("utf-8"))
    print(f"{encoding:7} {path}")
