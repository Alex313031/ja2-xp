#!/usr/bin/env python3
"""One-time import step: make #include lines match the real file names
(upper/lower case, '_' instead of spaces, '/' instead of '\\')."""
import collections, pathlib, re

ROOTS = ("ja2", "Standard_Gaming_Platform")
files = [p for r in ROOTS for p in pathlib.Path(r).rglob("*") if p.is_file()]
by_name = collections.defaultdict(list)
for p in files:
    by_name[p.name.lower()].append(p)

pattern = re.compile(rb'^([ \t]*#[ \t]*include[ \t]*)(["<])([^">\r\n]+)([">])', re.M)
changed = 0
unknown = collections.defaultdict(set)
ambiguous = collections.defaultdict(set)

for path in files:
    if path.suffix.lower() not in (".c", ".h", ".cpp", ".rc"):
        continue

    def fix(m):
        global changed
        name = m[3].decode().strip().replace("\\", "/").replace(" ", "_")
        base = name.rsplit("/", 1)[-1]
        if name.lower().startswith("sys/") or base.lower() in ("stdio.h", "string.h", "windows.h"):
            new = m[1] + m[2] + name.lower().encode() + m[4]  # system headers
            changed += new != m[0]
            return new
        found = by_name.get(base.lower())
        if not found:
            unknown[m[2].decode() + m[3].decode()].add(path.name)
            return m[0]
        here = [p for p in found if p.parent == path.parent]
        if len({p.name for p in found}) > 1 and not here:
            ambiguous[base].add(path.name)
        real = (here or found)[0].name
        prefix = ""  # directories are on the include path
        new = m[1] + m[2] + (prefix + real).encode() + m[4]
        changed += new != m[0]
        return new

    data = path.read_bytes()
    new = pattern.sub(fix, data)
    if new != data:
        path.write_bytes(new)

print(changed, "include lines changed")
print("not found:", *(f"{k}  <- {sorted(v)[:4]}" for k, v in sorted(unknown.items())), sep="\n  ")
print("ambiguous:", dict(ambiguous))
print("duplicate names:", {k: [str(p) for p in v] for k, v in by_name.items() if len(v) > 1})
