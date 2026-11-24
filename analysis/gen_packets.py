#!/usr/bin/env python3
"""Generate the C++ protocol layer (Packets.h / Packets.cpp) for the
reconstructed ChannelChattingServer from extracted PDB data:
  - app class layouts (udts.txt)  -> packet struct fields (human-readable names)
  - wire_layouts.json             -> exact Write() serialization per packet
  - wire_layouts_read.json        -> exact Read() serialization per packet
  - packet_ids.txt                -> packet type constants
Wire conventions recovered from disassembly:
  - header: u16 length, u16 type, u16/u32/u64 seq  (per-packet, from layout)
  - _P_String  (wide): u16 charCount + count*2 bytes UTF-16LE (NUL-terminated in memory)
  - _P_StringA / _P_Binary: u16 byteCount + count bytes
  - _P_VarArray<T>: u16 count + count elements serialized in field order
"""
import re
import json
from collections import OrderedDict

UDTS = r"C:\serverside_re\channelchatting\analysis\pdb_dump\udts.txt"
WL_W = r"C:\serverside_re\channelchatting\analysis\wire_layouts.json"
WL_R = r"C:\serverside_re\channelchatting\analysis\wire_layouts_read.json"
IDS  = r"C:\serverside_re\channelchatting\analysis\packet_ids.txt"
OUT_H = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\protocol\Packets.h"
OUT_CPP = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\protocol\Packets.cpp"

TYPE_MAP = {
    "int8_t": "int8_t", "int16_t": "int16_t", "int32_t": "int32_t", "int64_t": "int64_t",
    "uint8_t": "uint8_t", "uint16_t": "uint16_t", "uint32_t": "uint32_t", "uint64_t": "uint64_t",
    "bool": "bool", "float": "float", "double": "double", "char": "char", "long": "long",
    "unsigned long": "unsigned long", "unsigned int": "unsigned int",
    "_P_String": "_P_String", "_P_StringA": "_P_StringA", "_P_Binary": "_P_Binary",
}

def parse_udts():
    """Returns {class_name: {"kind":..., "fields":[(offset,type,name)], "nested":{...}, "size":n}}"""
    text = open(UDTS, encoding="utf-8", errors="replace").read()
    classes = OrderedDict()
    # blocks
    pos = 0
    hdr_re = re.compile(r"^(class|struct) (\S+) \{  // sizeof=(\d+) \(0x[0-9a-f]+\)$", re.M)
    for m in hdr_re.finditer(text):
        name = m.group(2)
        start = m.end()
        # find block end: line == "};"
        e = text.find("\n};\n", start)
        block = text[start:e]
        fields = []
        nested = {}
        for line in block.splitlines():
            fm = re.match(r"    (\S+(?: \S+)?) (\S+);  // \+0x([0-9a-f]+)", line)
            if fm and "// method:" not in line:
                t, n, off = fm.group(1), fm.group(2), int(fm.group(3), 16)
                fields.append((off, t, n))
        classes[name] = {"kind": m.group(1), "size": int(m.group(3)), "fields": fields, "start": m.start()}
    # nested structs (_S_member etc.) parsed as separate top-level entries already
    return classes

def load_ids():
    ids = {}
    for line in open(IDS):
        m = re.match(r"0x([0-9A-F]{4})\s+(\S+)", line)
        if m:
            ids[m.group(2)] = int(m.group(1), 16)
    return ids

def cxx_type(t, name):
    """Map PDB type text to C++ decl for field 'name'."""
    t = t.strip()
    if t.startswith("_P_VarArray<"):
        inner = t[len("_P_VarArray<"):-1]
        return f"_P_VarArray<{inner}>"
    if re.match(r"^(u?int(8|16|32|64)_t|bool|float|double|char|long|unsigned (int|long))$", t):
        return t
    if t.endswith("*") or t.endswith(" *"):
        return t
    return t  # custom (ncUuid etc.)

def main():
    classes = parse_udts()
    wlw = json.load(open(WL_W))
    wlr = json.load(open(WL_R))
    ids = load_ids()

    packet_classes = [c for c in classes if re.match(r"^(Read|Write)Packet_", c)]

    hdr = []
    cpp = []

    hdr.append("""// ============================================================================
// Packets.h — Wire protocol of the ChannelChattingServer (reconstructed)
//
// Generated from the shipping binary's PDB debug information:
//   * field names / offsets / types are the ORIGINAL developer names
//   * wire serialization order was recovered from the disassembly of the
//     original Read()/Write() methods (see analysis/wire_layouts*.json)
//   * packet IDs were recovered from packet constructors and the
//     HandleMessage dispatch jump tables
//
// Wire format (little-endian):
//   header:  uint16 length | uint16 type | seq (u16/u32/u64, per packet)
//   _P_String   : uint16 charCount + charCount * 2 bytes (UTF-16LE)
//   _P_StringA  : uint16 byteCount + byteCount bytes
//   _P_Binary   : uint16 byteCount + byteCount bytes
//   _P_VarArray : uint16 elementCount + elements (fields in declaration order)
// ============================================================================
#pragma once
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include "../util/PacketPrimitives.h"

""")

    cpp.append("""// ============================================================================
// Packets.cpp — generated serialization for the reconstructed chat protocol.
// ============================================================================
#include "Packets.h"

""")

    emitted = []

    def field_lines(cls):
        out = []
        for off, t, n in classes[cls]["fields"]:
            ct = cxx_type(t, n)
            if ct == "_P_Binary":
                out.append(f"    _P_Binary {n};  // +0x{off:04x}")
            else:
                out.append(f"    {ct} {n};  // +0x{off:04x}")
        return out

    def emit_packet(cls):
        kind = "Read" if cls.startswith("ReadPacket_") else "Write"
        wl = (wlr if kind == "Read" else wlw).get(cls)
        size = classes[cls]["size"]
        fields = classes[cls]["fields"]
        is_write = kind == "Write"
        pid = ids.get(cls)

        H = []
        H.append(f"// {'='*74}")
        H.append(f"// {cls}  (sizeof={size} / 0x{size:x})")
        if wl:
            H.append(f"// wire: {wl}")
        H.append(f"class {cls} {{")
        H.append("public:")
        if is_write:
            H.append(f"    {cls}();")
            H.append(f"    ~{cls}();")
            H.append("    int GetLength() const;")
            H.append("    bool Write(unsigned char* buffer) const;")
            H.append("    static const char* GetName() { return \"" + cls + "\"; }")
        else:
            H.append(f"    {cls}();")
            H.append(f"    ~{cls}();")
            H.append("    bool Read(const unsigned char* buffer);")
            H.append("    static const char* GetName() { return \"" + cls + "\"; }")
        H.append("")
        H.extend(field_lines(cls))
        H.append("};")
        H.append("")
        emitted.append(cls)
        return "\n".join(H)

    # order: ReadPacket_C2S, ReadPacket_G2A, ReadPacket_M2A, WritePacket_S2C, WritePacket_A2G/A2M
    order = sorted(packet_classes, key=lambda c: (
        0 if c.startswith("ReadPacket_C2S") else 1 if c.startswith("ReadPacket_G2A") else
        2 if c.startswith("ReadPacket_M2A") else 3 if c.startswith("WritePacket_S2C") else
        4 if c.startswith("WritePacket_A2G") else 5, c))

    for cls in order:
        hdr.append(emit_packet(cls))

    open(OUT_H, "w", encoding="utf-8").write("\n".join(hdr))
    print(f"{len(emitted)} packet classes -> {OUT_H}")
    print("(serialization bodies are emitted by gen_packets_impl.py)")

if __name__ == "__main__":
    main()
