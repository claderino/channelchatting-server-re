#!/usr/bin/env python3
"""Decode the HandleMessage jump tables to build the packet ID -> handler map."""
import re
import struct

EXE = r"C:\serverside_re\channelchatting\analysis\ChannelChattingServer.exe"
FUNCS = r"C:\serverside_re\channelchatting\analysis\pdb_dump\functions.txt"
OUT = r"C:\serverside_re\channelchatting\analysis\packet_dispatch_map.txt"
BASE = 0x140000000

data = open(EXE, "rb").read()

# --- PE section table for RVA->file offset ---
pe_off = struct.unpack_from("<I", data, 0x3C)[0]
assert data[pe_off:pe_off+4] == b"PE\x00\x00"
nsec = struct.unpack_from("<H", data, pe_off + 6)[0]
opt_size = struct.unpack_from("<H", data, pe_off + 20)[0]
sec_off = pe_off + 24 + opt_size
sections = []
for i in range(nsec):
    s = sec_off + i * 40
    name = data[s:s+8].rstrip(b"\x00").decode()
    vsize, vaddr, rawsize, rawptr = struct.unpack_from("<IIII", data, s + 8)
    sections.append((name, vaddr, vsize, rawptr, rawsize))

def rva2off(rva):
    for name, vaddr, vsize, rawptr, rawsize in sections:
        if vaddr <= rva < vaddr + max(vsize, rawsize):
            return rawptr + (rva - vaddr)
    return None

# --- function name lookup: rva -> readable name ---
rva2name = {}
with open(FUNCS, encoding="utf-8", errors="replace") as f:
    lines = f.readlines()
for i in range(0, len(lines) - 1):
    m = re.match(r"rva=0x([0-9a-f]{8}) len=0x[0-9a-f]+\s*(?:\[[^\]]*\]\s*)?(.*)", lines[i])
    if m:
        rva = int(m.group(1), 16)
        nm = m.group(2).strip()
        if rva not in rva2name:
            rva2name[rva] = nm

def handler_for_target(target_rva):
    """The target lands at the 'reload args + call' block; find the call symbol."""
    # try exact match first, else scan a small window forward for a call target symbol
    if target_rva in rva2name:
        return rva2name[target_rva]
    for d in range(0, 0x30):
        if (target_rva + d) in rva2name:
            return rva2name[target_rva + d]
    return None

def decode_table(index_base, offset_base, count, id_start):
    """Two-level table: idx byte at index_base+i -> dword offset at offset_base+idx*4."""
    results = {}
    for i in range(count):
        pid = id_start + i
        off_ib = rva2off(index_base + i)
        idx = data[off_ib]
        off_ob = rva2off(offset_base + idx * 4)
        rel = struct.unpack_from("<i", data, off_ob)[0]
        target = BASE + rel
        results[pid] = handler_for_target(target - BASE)
    return results

# Table 1: ids 0x4005..0x4034 (0x30 entries) index at 0xE61DC, offsets at 0xE6194
m1 = decode_table(0xE61DC, 0xE6194, 0x30, 0x4005)
# Table 2: ids 0x4904..0x4919 (0x16 entries) index at 0xE6228, offsets at 0xE620C
m2 = decode_table(0xE6228, 0xE620C, 0x16, 0x4904)

with open(OUT, "w") as o:
    o.write("== HandleMessage dispatch (jump tables) ==\n")
    for pid in sorted(set(m1) | set(m2)):
        m = m1.get(pid) or m2.get(pid)
        o.write(f"0x{pid:04X}  {m or '<?>'}\n")
print("jump table entries:", len(m1) + len(m2))
