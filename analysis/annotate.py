#!/usr/bin/env python3
"""Annotate dumpbin disassembly with function names from the PDB dump."""
import re
import sys

DISASM = r"C:\serverside_re\channelchatting\analysis\disasm_raw.txt"
FUNCS  = r"C:\serverside_re\channelchatting\analysis\pdb_dump\functions.txt"
OUT    = r"C:\serverside_re\channelchatting\analysis\disasm_annotated.txt"
IMAGE_BASE = 0x140000000

# Build rva -> name map (first occurrence wins; multi-rva symbols are comdat folds)
rva_map = {}
with open(FUNCS, encoding="utf-8", errors="replace") as f:
    for line in f:
        m = re.match(r"rva=0x([0-9a-f]{8}) len=0x([0-9a-f]+) (.*)", line)
        if m:
            rva = int(m.group(1), 16)
            rest = m.group(3).strip()
            # rest is "undecorated-or-name"; next line is decorated
            if rva not in rva_map and rest:
                rva_map[rva] = rest

print(f"{len(rva_map)} symbols")

# Merge info: which rvas are covered by another symbol (folded). We keep all.
out = open(OUT, "w", encoding="utf-8", errors="replace")
count = 0
addr_re = re.compile(r"^\s*([0-9A-F]{16}):")
with open(DISASM, encoding="utf-8", errors="replace") as f:
    for line in f:
        m = addr_re.match(line)
        if m:
            va = int(m.group(1), 16)
            rva = va - IMAGE_BASE
            name = rva_map.get(rva)
            if name:
                out.write(f"\n; === FUNC rva=0x{rva:08x} === {name}\n")
                count += 1
        out.write(line)
out.close()
print(f"annotated {count} function starts")
