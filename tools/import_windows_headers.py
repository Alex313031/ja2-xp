#!/usr/bin/env python3
"""One-time import step: remove includes of Windows headers and deleted files."""
import pathlib, re
GONE = """windows windowsx mmsystem crtdbg ddeml direct io tchar process share conio dbt zmouse mbstring
ddraw dsound objbase iostream initguid Mss SMACK RAD VtuneApi Install RegInst DbMan DirectX_Common
ExceptionHandling flic Compression ZLIB dsutil Win_Util WinFont""".split()
gone = re.compile(r'^[ \t]*#[ \t]*include[ \t]*["<](?:%s)\.h[">][^\n]*\n' % "|".join(GONE), re.M | re.I)
rename = [(re.compile(r'(#[ \t]*include[ \t]*)["<]memory\.h[">]'), r'\1<string.h>'),
          (re.compile(r'(#[ \t]*include[ \t]*)["<]malloc\.h[">]'), r'\1<stdlib.h>')]
n = 0
for root in ("ja2", "Standard_Gaming_Platform"):
    for p in pathlib.Path(root).rglob("*"):
        if p.suffix.lower() not in (".c", ".h"): continue
        with open(p, encoding="utf-8", newline="") as f: s = f.read()
        t, k = gone.subn("", s)
        for a, b in rename: t = a.sub(b, t)
        n += k
        if t != s:
            with open(p, "w", encoding="utf-8", newline="") as f: f.write(t)
print(n, "includes removed")
