#!/usr/bin/env python3
"""Extract wire serialization for ReadPacket_*::Read functions.
Direction: load from buffer (rax), store into object (rcx+off).
Returns ordered (objOffset, wireWidth) list."""
import re
import json

DIS = r"C:\serverside_re\channelchatting\analysis\disasm_readable.txt"
OUT = r"C:\serverside_re\channelchatting\analysis\wire_layouts_read.json"

bodies = {}
cur = None
buf = []
func_label_re = re.compile(r"^(public|private|protected): bool __cdecl (ReadPacket_\w+)::Read\(unsigned char const \* __ptr64\) __ptr64:")
with open(DIS, encoding="utf-8", errors="replace") as f:
    for line in f:
        line = line.rstrip()
        m = func_label_re.match(line)
        if m:
            if cur:
                bodies[cur] = buf
            cur = m.group(2)
            buf = []
            continue
        if cur:
            if re.match(r"^(public|private|protected): ", line):
                bodies[cur] = buf
                cur = None
                continue
            im = re.match(r"\s*([0-9A-F]{16}):(.*)", line)
            if im:
                buf.append((int(im.group(1), 16), im.group(2).strip()))

print(f"{len(bodies)} Read functions found")

# Convention A (header): load movzx e..,[rax] (buffer=rax); store [rcx+off] (object)
# Convention B (payload): load mov(zx) e..,[rcx] (buffer=rcx); store [rax+off] (object=rax)
store_re = re.compile(r"mov\s+(word|dword|qword|byte) ptr \[rcx(\+([0-9A-F]+)h?)?\],")
storeB_re = re.compile(r"mov\s+(word|dword|qword|byte) ptr \[rax(\+([0-9A-F]+)h?)?\],")
load_re = re.compile(r"movzx\s+\w+,(word|byte) ptr \[rax(?:\+([0-9A-F]+)h?)?\]")
load2_re = re.compile(r"mov\s+\w+,(dword|qword) ptr \[rax(?:\+([0-9A-F]+)h?)?\]")
loadB_re = re.compile(r"movzx\s+\w+,(word|byte) ptr \[rcx(?:\+([0-9A-F]+)h?)?\]")
loadB2_re = re.compile(r"mov\s+\w+,(dword|qword) ptr \[rcx(?:\+([0-9A-F]+)h?)?\]")
mem_re = re.compile(r"call\s+(memmove|memcpy|malloc|wcslen|strlen)")
count_re = re.compile(r"movzx\s+\w+,word ptr \[rax(?:\+([0-9A-F]+)h?)?\]")

results = {}
for name, ins in bodies.items():
    seq = []
    pending = None
    for va, txt in ins:
        m = load_re.search(txt)
        if m:
            pending = 2 if m.group(1) == "word" else 1
            continue
        m = load2_re.search(txt)
        if m:
            pending = 4 if m.group(1) == "dword" else 8
            continue
        m = loadB_re.search(txt)
        if m:
            pending = 2 if m.group(1) == "word" else 1
            continue
        m = loadB2_re.search(txt)
        if m:
            pending = 4 if m.group(1) == "dword" else 8
            continue
        m = store_re.search(txt)
        if m:
            off = int(m.group(3), 16) if m.group(3) else 0
            width = {"word": 2, "dword": 4, "qword": 8, "byte": 1}[m.group(1)]
            seq.append((off, pending if pending else width))
            pending = None
            continue
        m = storeB_re.search(txt)
        if m:
            off = int(m.group(3), 16) if m.group(3) else 0
            width = {"word": 2, "dword": 4, "qword": 8, "byte": 1}[m.group(1)]
            seq.append((off, pending if pending else width))
            pending = None
            continue
        m = mem_re.search(txt)
        if m and m.group(1) in ("memmove", "memcpy"):
            if seq and isinstance(seq[-1][1], int):
                seq.append((seq[-1][0], "varstr"))
            else:
                seq.append((-1, "varstr"))
            continue
    # dedupe consecutive identical offsets
    results[name] = seq

with open(OUT, "w") as f:
    json.dump(results, f, indent=1)
print("wrote", OUT, len(results))
for k in sorted(results)[:6]:
    print(k, results[k])
