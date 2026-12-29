#!/usr/bin/env python3
"""One-time import step: add the buffer size to all swprintf/vswprintf calls:
swprintf( a, ... ) -> swprintf( a, lengthof( a ), ... )
Where "a" is only a pointer the compiler reports an error; those were fixed by hand."""
import pathlib, re

TOKEN = re.compile(r'//[^\n]*|/\*.*?\*/|L?"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|\bv?swprintf\s*\(', re.S)

def first_argument(text, pos):
    """End position of the argument starting at pos."""
    depth = 0
    while True:
        c = text[pos]
        if c in "([": depth += 1
        elif c in ")]":
            if depth == 0: return None
            depth -= 1
        elif c == "," and depth == 0: return pos
        elif c in "\"';": return None
        pos += 1

total = 0
for path in sorted(p for r in ("ja2", "Standard_Gaming_Platform") for p in pathlib.Path(r).rglob("*")):
    if path.suffix.lower() not in (".c", ".h") or path.name.startswith("Compat."):
        continue
    with open(path, encoding="utf-8", newline="") as f:
        text = f.read()
    out, last = [], 0
    for m in TOKEN.finditer(text):
        if "swprintf" not in m[0] or m[0][0] in "/\"'L":
            continue
        end = first_argument(text, m.end())
        if end is None:
            print("check by hand:", path, text.count("\n", 0, m.start()) + 1)
            continue
        out += [text[last:end], f", lengthof( {text[m.end():end].strip()} )"]
        last = end
        total += 1
    if out:
        with open(path, "w", encoding="utf-8", newline="") as f:
            f.write("".join(out) + text[last:])
print(total, "calls changed")
