#!/usr/bin/env python3
"""Extract the authoritative wire serialization order for every packet by
parsing the disassembly of WritePacket_*::Write functions.

Pattern (compiled /O2 MSVC):
  mov rax,[rsp+58h]   ; buffer ptr
  mov rcx,[rsp+50h]   ; packet object ptr
  mov (zx) e..,[rcx+off]  ; load field
  mov [rax],..        ; store to buffer (size = store width)
  add rax,N; mov [rsp+58h],rax   ; advance buffer

Strings (_P_String/_P_StringA/_P_Binary/_P_VarArray) appear as:
  movzx eax,word ptr [rcx+off]  ; count
  ... malloc / memmove / wcslen patterns, or operator[] loops

Output: per packet, ordered list of (objOffset, wireWidth) + var-array markers.
"""
import re
import json

DIS = r"C:\serverside_re\channelchatting\analysis\disasm_readable.txt"
OUT = r"C:\serverside_re\channelchatting\analysis\wire_layouts.json"

# collect function bodies: label -> list of (va, text)
bodies = {}
cur = None
buf = []
func_label_re = re.compile(r"^(public|private|protected): bool __cdecl (WritePacket_\w+)::Write\(unsigned char \* __ptr64\) __ptr64:")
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

print(f"{len(bodies)} Write functions found")

store_re = re.compile(r"mov\s+(word|dword|qword|byte) ptr \[rax(?:\+([0-9A-F]+)h)?\],([a-z]+)")
load16_re = re.compile(r"movzx\s+\w+,(word|byte) ptr \[rcx(\+([0-9A-F]+)h?)?\]")
load_re = re.compile(r"mov\s+\w+,(dword|qword) ptr \[rcx(\+([0-9A-F]+)h?)?\]")
count_re = re.compile(r"movzx\s+\w+,(?:dword )?word ptr \[rcx(\+([0-9A-F]+)h?)?\]")
mem_re = re.compile(r"call\s+(memmove|memcpy|wcslen|strlen|malloc|_P_VarArray<[^>]+>::operator\[\]|\.operator\[\])")
loop_add_re = re.compile(r"add\s+e\w+,(1|2)\b")

results = {}
for name, ins in bodies.items():
    seq = []
    pending_off = None
    pending_size = None
    for va, txt in ins:
        m = load16_re.search(txt)
        if m:
            pending_off = int(m.group(3), 16) if m.group(3) else 0
            pending_size = 2 if m.group(1) == "word" else 1
            continue
        m = load_re.search(txt)
        if m:
            pending_off = int(m.group(3), 16) if m.group(3) else 0
            pending_size = 4 if m.group(1) == "dword" else 8
            continue
        m = count_re.search(txt)
        if m:
            pending_off = int(m.group(2), 16) if m.group(2) else 0
            pending_size = "count"
            continue
        m = store_re.search(txt)
        if m:
            width = {"word": 2, "dword": 4, "qword": 8, "byte": 1}[m.group(1)]
            off = pending_off
            if off is None:
                # store without a tracked load; try [rcx+off] appeared with other reg
                off = -1
            seq.append((off, pending_size if pending_size == "count" else width))
            pending_off = None
            pending_size = None
            continue
        m = mem_re.search(txt)
        if m:
            fn = m.group(1)
            if fn in ("memmove", "memcpy"):
                # dynamic copy: string/binary/array payload
                if seq and seq[-1][1] == "count":
                    seq[-1] = (seq[-1][0], "varstr")
                else:
                    seq.append((-1, "varstr"))
            elif fn == "malloc":
                continue
            elif "operator[]" in fn:
                elem = re.search(r"_P_VarArray<([^>]+)>", fn)
                tn = elem.group(1) if elem else "?"
                seq.append(("arr", tn))
            continue
    results[name] = seq

with open(OUT, "w") as f:
    json.dump(results, f, indent=1)
print("wrote", OUT)
for k in sorted(results)[:5]:
    print(k, results[k])


