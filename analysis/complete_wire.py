#!/usr/bin/env python3
"""Complete wire_layouts.json: for ICF-folded Write functions (missing from disasm),
find their surviving twin via map-file RVAs."""
import re
import json

MAP = r"C:\serverside_re\channelchatting\analysis\ChannelChattingServer.map"
DIS = r"C:\serverside_re\channelchatting\analysis\disasm_readable.txt"
WL = r"C:\serverside_re\channelchatting\analysis\wire_layouts.json"
UDTS = r"C:\serverside_re\channelchatting\analysis\pdb_dump\udts.txt"

wl = json.load(open(WL))

# 1) map: function -> section offset (first occurrence = canonical)
msoff = {}   # "Write@<Class>@..." -> "0001:00026640"
for line in open(MAP, encoding="utf-8", errors="replace"):
    m = re.match(r"\s*0001:([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{16})\s", line)
    if m:
        off, deco, rva = m.group(1), m.group(2), int(m.group(3), 16)
        cm = re.search(r"\?Write@(WritePacket_\w+)@", deco)
        if cm:
            msoff.setdefault(cm.group(1), rva)

# 2) surviving function label -> rva (from disasm labels "public: bool __cdecl X::Write(...):" + next line address)
survivor_rva = {}
cur = None
for line in open(DIS, encoding="utf-8", errors="replace"):
    m = re.match(r"^(public|private|protected): bool __cdecl (WritePacket_\w+)::Write\(unsigned char \* __ptr64\) __ptr64:", line)
    if m:
        cur = m.group(2)
        continue
    if cur:
        am = re.match(r"\s*([0-9A-F]{16}):", line)
        if am:
            survivor_rva[cur] = int(am.group(1), 16) - 0x140000000
            cur = None

# 3) rva -> surviving name
rva2survivor = {v: k for k, v in survivor_rva.items()}

# 4) all WritePacket classes
classes = []
for m in re.finditer(r"^class (WritePacket_\w+) \{", open(UDTS, encoding="utf-8", errors="replace").read(), re.M):
    classes.append(m.group(1))

added = 0
for c in classes:
    if c in wl:
        continue
    rva = msoff.get(c)
    if rva and rva > 0x140000000:
        rva -= 0x140000000
    twin = rva2survivor.get(rva)
    if twin and twin in wl and twin != c:
        wl[c] = wl[twin]
        print(f"{c}  ==folded==>  {twin}")
        added += 1
    else:
        print(f"{c}  NO TWIN (rva={hex(rva) if rva else None})")

json.dump(wl, open(WL, "w"), indent=1)
print(f"added {added}; total {len(wl)}")
