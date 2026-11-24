#!/usr/bin/env python3
"""Extract ASCII and UTF-16LE strings from the PE with their RVAs,
so disasm references like lea rdx,[1401328B8h] can be resolved."""
import re
import struct

EXE = r"C:\serverside_re\channelchatting\analysis\ChannelChattingServer.exe"
OUT = r"C:\serverside_re\channelchatting\analysis\strings_with_rva.txt"
BASE = 0x140000000

data = open(EXE, "rb").read()
pe_off = struct.unpack_from("<I", data, 0x3C)[0]
nsec = struct.unpack_from("<H", data, pe_off + 6)[0]
opt_size = struct.unpack_from("<H", data, pe_off + 20)[0]
sec_off = pe_off + 24 + opt_size
secs = []
for i in range(nsec):
    s = sec_off + i * 40
    name = data[s:s+8].rstrip(b"\x00").decode()
    vsize, vaddr, rawsize, rawptr = struct.unpack_from("<IIII", data, s + 8)
    secs.append((name, vaddr, vsize, rawptr, rawsize))

def off2rva(off):
    for name, vaddr, vsize, rawptr, rawsize in secs:
        if rawptr <= off < rawptr + rawsize:
            return vaddr + (off - rawptr)
    return None

ascii_re = re.compile(rb"[\x20-\x7e]{6,}")
utf16_re = re.compile(rb"(?:[\x20-\x7e]\x00){4,}")

out = open(OUT, "w", encoding="utf-8", errors="replace")
out.write("; RVA  TYPE  TEXT\n")

# ASCII strings
for m in ascii_re.finditer(data):
    rva = off2rva(m.start())
    if rva is None:
        continue
    txt = m.group().decode("ascii")
    out.write(f"0x{rva:08X}  A  {txt}\n")

# UTF-16LE strings
for m in utf16_re.finditer(data):
    rva = off2rva(m.start())
    if rva is None:
        continue
    txt = m.group().decode("utf-16-le")
    out.write(f"0x{rva:08X}  W  {txt}\n")

out.close()
print("done")
