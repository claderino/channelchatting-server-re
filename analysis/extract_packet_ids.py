#!/usr/bin/env python3
"""Extract packet IDs from Write*/Read* packet constructors in the disassembly.
Pattern: constructor label, then 'mov dword ptr [rax+4], IMM' sets _type.
Also extract GetLength() constants and header comments.
"""
import re

DISASM = r"C:\serverside_re\channelchatting\analysis\disasm_readable.txt"
OUT = r"C:\serverside_re\channelchatting\analysis\packet_ids.txt"

ctor_re = re.compile(r"^public: __cdecl (Write|Read)Packet_(\w+)::(Write|Read)Packet_(\w+)\(void\) __ptr64:")
imm_re = re.compile(r"mov\s+dword ptr \[rax\+4\],([0-9A-F]+)(h?)\s*$")

results = {}
with open(DISASM, encoding="utf-8", errors="replace") as f:
    cur = None
    window = 0
    for line in f:
        m = ctor_re.match(line)
        if m:
            cur = (m.group(1), m.group(2))
            window = 40
            continue
        if cur and window > 0:
            window -= 1
            mi = imm_re.search(line)
            if mi:
                # "4808h" is hex; "6" / "07" (no h) is decimal in dumpbin output
                txt = mi.group(1)
                pid = int(txt, 16) if mi.group(2) == "h" else int(txt, 10)
                key = f"{cur[0]}Packet_{cur[1]}"
                if key not in results:
                    results[key] = pid
                cur = None
        elif cur and window == 0:
            cur = None

with open(OUT, "w") as o:
    for k in sorted(results, key=lambda x: (results[x], x)):
        o.write(f"0x{results[k]:04X}  {k}\n")
print(f"{len(results)} packet ids extracted")
