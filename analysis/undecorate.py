#!/usr/bin/env python3
"""Undecorate MSVC symbols in the disassembly using undname.exe (batched)."""
import re
import subprocess
import sys

DISASM = r"C:\serverside_re\channelchatting\analysis\disasm_raw8.txt"
OUT    = r"C:\serverside_re\channelchatting\analysis\disasm_readable.txt"
UNDNAME = r"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207\bin\Hostx64\x64\undname.exe"
BATCH = 60

data = open(DISASM, encoding="utf-8", errors="replace").read()
tokens = sorted(set(re.findall(r"\?\?[0-9A-Za-z_@$?]+|\?[A-Za-z_][0-9A-Za-z_@$?]*", data)))
# keep only ones containing '@' (real MSVC decorations)
tokens = [t for t in tokens if "@" in t]
print(f"{len(tokens)} unique decorated tokens")

mapping = {}
for i in range(0, len(tokens), BATCH):
    batch = tokens[i:i+BATCH]
    try:
        r = subprocess.run([UNDNAME] + batch, capture_output=True, text=True, timeout=60)
        out = r.stdout
        cur = None
        for line in out.splitlines():
            m = re.match(r'Undecoration of :- "(.*)"', line)
            if m:
                cur = m.group(1)
                continue
            m = re.match(r'is :- "(.*)"', line)
            if m and cur:
                mapping[cur] = m.group(1)
                cur = None
    except Exception as e:
        print("batch fail", e)
print(f"{len(mapping)} undecorated")

replaced = 0
for tok, rep in mapping.items():
    if tok in data:
        replaced += data.count(tok)
        data = data.replace(tok, rep)
print(f"replaced {replaced}")
open(OUT, "w", encoding="utf-8", errors="replace").write(data)
print("done")
