#!/usr/bin/env python3
"""Build packet ID -> handler map by parsing HandleMessage disasm + jump tables."""
import re
import struct

EXE = r"C:\serverside_re\channelchatting\analysis\ChannelChattingServer.exe"
DIS = r"C:\serverside_re\channelchatting\analysis\disasm_readable.txt"
OUT = r"C:\serverside_re\channelchatting\analysis\packet_dispatch_map.txt"
BASE = 0x140000000

# 1) collect HandleMessage body: from its label to the next 'public:' label
in_func = False
body = {}   # va -> line text (only instruction lines)
targets = []  # (packet_id, target_va)
for line in open(DIS, encoding="utf-8", errors="replace"):
    if line.startswith("private: int __cdecl ChattingPacketParserHandler::HandleMessage("):
        in_func = True
        continue
    if in_func and re.match(r"^(public|private|protected|bool|void|int|class|struct|[A-Za-z_].*::__)", line.strip()) and line.strip().endswith(".__ptr64:") and "HandleMessage" not in line:
        break
    m = re.match(r"\s*([0-9A-F]{16}):(.*)", line.rstrip())
    if in_func and m:
        va = int(m.group(1), 16)
        body[va] = m.group(2)

vas = sorted(body)

def first_call_after(va):
    for v in vas:
        if v >= va:
            cm = re.search(r"call\s+(.*)$", body[v])
            if cm:
                return cm.group(1).strip()
    return None

# 2) direct comparisons: cmp dword ptr [rsp+28h],IMM ; je TARGET
result = {}
lines_seq = list(vas)
for i, v in enumerate(lines_seq):
    m = re.search(r"cmp\s+dword ptr \[rsp\+28h\],([0-9A-F]+)h", body[v])
    if m:
        pid = int(m.group(1), 16)
        # find following je/jne within next few instrs
        for w in lines_seq[i+1:i+4]:
            jm = re.search(r"j(e|ne)\s+([0-9A-F]{16})", body[w])
            if jm:
                tgt = int(jm.group(2), 16)
                if jm.group(1) == "e":
                    result[pid] = first_call_after(tgt)
                break

# 3) jump tables
data = open(EXE, "rb").read()
pe_off = struct.unpack_from("<I", data, 0x3C)[0]
nsec = struct.unpack_from("<H", data, pe_off + 6)[0]
opt_size = struct.unpack_from("<H", data, pe_off + 20)[0]
sec_off = pe_off + 24 + opt_size
sections = []
for i in range(nsec):
    s = sec_off + i * 40
    vsize, vaddr, rawsize, rawptr = struct.unpack_from("<IIII", data, s + 8)
    sections.append((vaddr, vsize, rawptr, rawsize))

def rva2off(rva):
    for vaddr, vsize, rawptr, rawsize in sections:
        if vaddr <= rva < vaddr + max(vsize, rawsize):
            return rawptr + (rva - vaddr)
    return None

def decode_table(index_base, offset_base, count, id_start):
    for i in range(count):
        pid = id_start + i
        idx = data[rva2off(index_base + i)]
        rel = struct.unpack_from("<i", data, rva2off(offset_base + idx * 4))[0]
        tgt = BASE + rel
        result[pid] = first_call_after(tgt)

decode_table(0xE61DC, 0xE6194, 0x30, 0x4005)
decode_table(0xE6228, 0xE620C, 0x16, 0x4904)

def short(name):
    if not name:
        return "<?>"
    m = re.search(r"(Recv_[A-Za-z0-9_]+)\(", name)
    return m.group(1) if m else name[:90]

with open(OUT, "w") as o:
    for pid in sorted(result):
        o.write(f"0x{pid:04X}  {short(result[pid])}\n")
print(f"{len(result)} dispatch entries")
