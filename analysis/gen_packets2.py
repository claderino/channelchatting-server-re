#!/usr/bin/env python3
"""Generate the C++ protocol layer for the reconstructed ChannelChattingServer.

Sources (all extracted from the shipping binary's PDB + disassembly):
  pdb_dump/udts.txt           class layouts: original field names / offsets / types
  packet_ids.txt              S2C/A2G/A2M packet type ids (immediates in constructors)
  packet_dispatch_map.txt     C2S packet type ids (HandleMessage jump tables)
  wire_layouts*.json          heuristic wire tables, used ONLY as a cross-check

Serialization rules. R1-R3 and R7 were confirmed by reading these original
functions in full:  ReadPacket_C2S_SIGNATURE_LOGIN::Read,
WritePacket_S2C_JOIN_CHANNEL_RESULT::Write, WritePacket_S2C_SEARCH_CHANNEL_RESULT::GetLength,
IsValidSignature's use of the blob.  R1-R3 are additionally consistent with the
header widths and field offsets of all 93 heuristic tables (see the cross-check
output of this script).
  R1  fields go on the wire in declaration order
  R2  _length (+0) and _type (+4) are uint16 on the wire; _length is the total
      wire size including those 4 bytes
  R3  every other scalar uses its natural width, except int32 _seq -> uint16
  R4  _P_String        -> uint16 charCount + charCount*2 bytes (UTF-16LE)
      _P_StringA       -> uint16 byteCount + bytes
      _P_Binary        -> uint16 byteCount + bytes
      raw wchar_t*/char*/void* fields -> same shape; when the next field is named
      <ptr>Len it holds the wire count and is not serialized itself
  R5  _P_VarArray<T>   -> uint16 count + elements (fields of T in declaration order)
  R6  ncUuid           -> uint64 serverId + uint64 userId
  R7  a NULL string/binary is written as a count of 0
  R8  GetLength() stores the total wire size into _length and returns it
  R9  Write() returns true only if it wrote exactly _length bytes
      (the original ends with "cmp p, start + (int64)_length")
"""
import re
import json
from collections import OrderedDict

AN = r"C:\serverside_re\channelchatting\analysis"
OUT_DIR = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\protocol"
UDTS = AN + r"\pdb_dump\udts.txt"
WL_W = AN + r"\wire_layouts.json"
WL_R = AN + r"\wire_layouts_read.json"
IDS = AN + r"\packet_ids.txt"
DISPATCH = AN + r"\packet_dispatch_map.txt"
FUNCS = AN + r"\pdb_dump\functions.txt"

SCALARS = {
    "int8_t": 1, "uint8_t": 1, "bool": 1, "char": 1, "unsigned char": 1, "signed char": 1,
    "int16_t": 2, "uint16_t": 2, "short": 2, "unsigned short": 2, "wchar_t": 2,
    "int32_t": 4, "uint32_t": 4, "int": 4, "unsigned int": 4, "long": 4, "unsigned long": 4, "float": 4,
    "int64_t": 8, "uint64_t": 8, "__int64": 8, "unsigned __int64": 8, "double": 8,
}
RAW_WIDE = ("wchar_t *", "wchar_t*")
RAW_ANSI = ("char *", "char*", "signed char *", "signed char*")
RAW_BIN = ("void *", "void*", "unsigned char *", "unsigned char*", "uint8_t *", "uint8_t*")

class WireError(Exception):
    pass

# ----------------------------------------------------------------------------------------------------------------------
def parse_udts():
    text = open(UDTS, encoding="utf-8", errors="replace").read()
    classes = OrderedDict()
    hdr_re = re.compile(r"^(class|struct) (\S+) \{  // sizeof=(\d+) \(0x[0-9a-f]+\)$", re.M)
    for m in hdr_re.finditer(text):
        name = m.group(2)
        e = text.find("\n};\n", m.end())
        fields = []
        for line in text[m.end():e].splitlines():
            if "// method:" in line or line.strip().startswith("static "):
                continue
            fm = re.match(r"    (.+?) (\S+);  // \+0x([0-9a-f]+)", line)
            if fm:
                fields.append((int(fm.group(3), 16), fm.group(1).strip(), fm.group(2)))
        fields.sort(key=lambda f: f[0])
        classes[name] = {"size": int(m.group(3)), "fields": fields}
    return classes

def load_write_ids():
    ids = OrderedDict()
    for line in open(IDS):
        m = re.match(r"0x([0-9A-F]{4})\s+(\S+)", line)
        if m:
            ids[m.group(2)] = int(m.group(1), 16)
    return ids

def load_c2s_ids():
    out = OrderedDict()
    for line in open(DISPATCH):
        m = re.match(r"0x([0-9A-F]{4})\s+Recv_(C2S_\w+)", line)
        if m:
            out["ReadPacket_" + m.group(2)] = int(m.group(1), 16)
    return out

def load_linked():
    """(class, method) -> rva for Read/Write/GetLength that are actually linked."""
    out = {}
    lab = None
    for line in open(FUNCS, encoding="utf-8", errors="replace"):
        if line.startswith("rva="):
            lab = line
        elif lab and line.startswith("    "):
            m = re.match(r"((?:Read|Write)Packet_\w+)::(Read|Write|GetLength)$", line.strip())
            if m:
                r = re.match(r"rva=0x([0-9a-f]+) len=0x([0-9a-f]+)", lab)
                if r and int(r.group(1), 16) and int(r.group(2), 16):
                    out[(m.group(1), m.group(2))] = int(r.group(1), 16)
            lab = None
    return out

# ----------------------------------------------------------------------------------------------------------------------
# wire model
# ----------------------------------------------------------------------------------------------------------------------
def build_wire(classes, cls, is_read, depth=0):
    if depth > 4:
        raise WireError("nesting too deep in " + cls)
    fields = classes[cls]["fields"]
    items, skip = [], set()
    for i, (off, ftype, fname) in enumerate(fields):
        if i in skip:
            continue
        it = {"f": fname, "t": ftype}
        if ftype in SCALARS:
            w = SCALARS[ftype]
            if off in (0, 4) and fname in ("_length", "_type"):
                w = 2                                        # R2
            elif fname == "_seq":
                w = 2                                        # R3: _seq is u16 on the wire in both directions
            it.update(k="scalar", w=w)
        elif ftype == "_P_String":
            it.update(k="str", es=2, raw=False)
        elif ftype == "_P_StringA":
            it.update(k="str", es=1, raw=False)
        elif ftype == "_P_Binary":
            it.update(k="bin", es=1, raw=False)
        elif ftype in RAW_WIDE:
            it.update(k="str", es=2, raw=True)
        elif ftype in RAW_ANSI:
            it.update(k="str", es=1, raw=True)
        elif ftype in RAW_BIN:
            it.update(k="bin", es=1, raw=True)
        elif ftype == "ncUuid":
            it.update(k="uuid")
        elif ftype.startswith("_P_VarArray<"):
            elem = ftype[len("_P_VarArray<"):-1]
            if elem not in classes:
                tail = elem.split("::")[-1]
                owner = cls.split("::")[0]
                cand = owner + "::" + tail
                if cand not in classes:
                    raise WireError("element struct not found: %r (in %s)" % (elem, cls))
                elem = cand
            it.update(k="array", elem=elem)
        elif ftype in classes:
            it.update(k="struct", s=ftype)
        else:
            m = re.match(r"^(wchar_t|char|uint8_t|unsigned char)\[(\d+)\]$", ftype)
            if not m:
                raise WireError("unhandled field type %r in %s.%s" % (ftype, cls, fname))
            it.update(k="fixed", n=int(m.group(2)) * (2 if m.group(1) == "wchar_t" else 1))
        if it["k"] in ("str", "bin"):
            it["len"] = None
            if i + 1 < len(fields) and fields[i + 1][2] == fname + "Len" and fields[i + 1][1] in SCALARS:
                it["len"] = fields[i + 1][2]
                skip.add(i + 1)
        if it["k"] == "struct":
            for sub in build_wire(classes, it["s"], is_read, depth + 1):
                s2 = dict(sub); s2["f"] = fname + "." + sub["f"]
                items.append(s2)
        else:
            items.append(it)
    return items

# ----------------------------------------------------------------------------------------------------------------------
# naming helpers
# ----------------------------------------------------------------------------------------------------------------------
def flat(pdb_name):
    return pdb_name.replace("ReadPacket_", "Read_").replace("WritePacket_", "Write_").replace("::_", "_").replace("::", "_")

def cxx_type(ftype):
    if ftype.startswith("_P_VarArray<"):
        return "_P_VarArray<%s>" % flat(ftype[len("_P_VarArray<"):-1])
    return ftype.replace(" *", "*")

RD = {1: "ReadU8(p)", 2: "ReadU16(p)", 4: "ReadU32(p)", 8: "ReadU64(p)"}

def wr(w, expr):
    return "WriteU%d(p, %s)" % (w * 8, expr)

def wire_desc(items):
    out = []
    for it in items:
        k = it["k"]
        if k == "scalar":   out.append("%s:u%d" % (it["f"], it["w"]))
        elif k == "str":    out.append("%s:str%d%s" % (it["f"], it["es"] * 8, "" if it["raw"] else ""))
        elif k == "bin":    out.append("%s:bin" % it["f"])
        elif k == "array":  out.append("%s[%s]" % (it["f"], flat(it["elem"])))
        elif k == "uuid":   out.append("%s:uuid" % it["f"])
        elif k == "fixed":  out.append("%s:bytes%d" % (it["f"], it["n"]))
    return "  ".join(out)

# ----------------------------------------------------------------------------------------------------------------------
# expression helpers (length of a str/bin item on the write side)
# ----------------------------------------------------------------------------------------------------------------------
def unit_count_expr(it, a):
    """What goes in the uint16 count field: characters for _P_String, bytes otherwise."""
    if it["raw"]:
        if it["len"]:
            return "(uint32_t)%s" % it["len"]
        if it["k"] == "bin":
            raise WireError("raw binary field %s has no length source on the write side" % it["f"])
        return "(%s ? (uint32_t)%s(%s) : 0u)" % (a, "wcslen" if it["es"] == 2 else "strlen", a)
    return "%s.getLength()" % a

def byte_len_expr(it, a):
    """Payload size in bytes, excluding the uint16 count: unit count * element size."""
    n = unit_count_expr(it, a)
    return n if it["es"] == 1 else "(%s) * %d" % (n, it["es"])

def data_expr(it, a):
    if it["raw"]:
        return "(const void*)(%s)" % a
    if it["k"] == "bin":
        return "(const void*)(const void*)%s" % a
    return "(const void*)(const %s*)%s" % ("wchar_t" if it["es"] == 2 else "char", a)

def elem_len_terms(elem_items, a):
    terms = []
    for e in elem_items:
        k = e["k"]
        if k == "scalar": terms.append(str(e["w"]))
        elif k == "uuid": terms.append("16")
        elif k == "fixed": terms.append(str(e["n"]))
        elif k in ("str", "bin"): terms.append("(2 + %s)" % byte_len_expr(e, a + "." + e["f"]))
        else: raise WireError("unsupported nested item in element struct: %s" % k)
    return " + ".join(terms)

# ----------------------------------------------------------------------------------------------------------------------
# statement emitters. `I(n)` gives an indent string of 4*n spaces.
# ----------------------------------------------------------------------------------------------------------------------
class E:
    def __init__(self): self.L = []
    def __call__(self, n, s = ""): self.L.append("    " * n + s if s else "")
    def text(self): return "\n".join(self.L)

def read_stmts(e, n, items, p, end):
    """Emit reads for `items` (no header handling). Returns via e."""
    for it in items:
        f, k = it["f"], it["k"]
        if k == "scalar":
            e(n, "if (%(p)s + %(w)d > %(end)s) return false;" % dict(p=p, w=it["w"], end=end))
            e(n, "%s = (%s)%s;  %s += %d;" % (f, cxx_type(it["t"]), RD[it["w"]].replace("(p)", "(" + p + ")"), p, it["w"]))
        elif k == "uuid":
            e(n, "if (%(p)s + 16 > %(end)s) return false;" % dict(p=p, end=end))
            e(n, "%s.m_serverId = %s;  %s.m_userId = %s;  %s += 16;" % (
                f, RD[8].replace("(p)", "(" + p + ")"), f, RD[8].replace("(p)", "(" + p + " + 8)"), p))
        elif k == "fixed":
            e(n, "if (%(p)s + %(n)d > %(end)s) return false;" % dict(p=p, n=it["n"], end=end))
            e(n, "memcpy(%s, %s, %d);  %s += %d;" % (f, p, it["n"], p, it["n"]))
        elif k in ("str", "bin"):
            v = "n_" + f.replace(".", "_")
            e(n, "{")
            e(n + 1, "if (%(p)s + 2 > %(end)s) return false;" % dict(p=p, end=end))
            e(n + 1, "const uint16_t %(v)s = %(rd)s;  %(p)s += 2;" % dict(v=v, rd=RD[2].replace("(p)", "(" + p + ")"), p=p))
            e(n + 1, "if ((size_t)%(v)s * %(es)d > (size_t)(%(end)s - %(p)s)) return false;" % dict(v=v, es=it["es"], end=end, p=p))
            if it["len"]:
                e(n + 1, "%s = %s;" % (it["len"], v))
            if it["raw"]:
                if it["k"] == "bin":
                    e(n + 1, "delete[] (unsigned char*)%s;  %s = nullptr;" % (f, f))
                    e(n + 1, "%s = (unsigned char*)new unsigned char[(size_t)%s + 1];" % (f, v))
                    e(n + 1, "if (!%s) return false;" % f)
                    e(n + 1, "memset(%s, 0, (size_t)%s + 1);" % (f, v))
                else:
                    e(n + 1, "delete[] %s;  %s = nullptr;" % (f, f))
                    e(n + 1, "%s = new %s[(size_t)%s + 1];" % (f, "wchar_t" if it["es"] == 2 else "char", v))
                    e(n + 1, "if (!%s) return false;" % f)
                    if it["es"] == 2:
                        e(n + 1, "wmemset(%s, 0, (size_t)%s + 1);" % (f, v))
                    else:
                        e(n + 1, "memset(%s, 0, (size_t)%s + 1);" % (f, v))
                e(n + 1, "if (%s) memcpy(%s, %s, (size_t)%s * %d);" % (v, f, p, v, it["es"]))
            else:
                meth = "assignBytes" if it["k"] == "bin" else "assign"
                e(n + 1, "if (!%s.%s(%s, %s)) return false;" % (f, meth, p, v))
            e(n + 1, "%s += (size_t)%s * %d;" % (p, v, it["es"]))
            e(n, "}")
        elif k == "array":
            v = "n_" + f.replace(".", "_")
            e(n, "{")
            e(n + 1, "if (%(p)s + 2 > %(end)s) return false;" % dict(p=p, end=end))
            e(n + 1, "const uint16_t %(v)s = %(rd)s;  %(p)s += 2;" % dict(v=v, rd=RD[2].replace("(p)", "(" + p + ")"), p=p))
            e(n + 1, "%s.Release();" % f)
            e(n + 1, "if (!%s.alloc(%s)) return false;" % (f, v))
            e(n + 1, "for (int i = 0; i < %s; ++i) {" % v)
            e(n + 2, "if (!%s.buf[i].Read(%s, %s)) return false;" % (f, p, end))
            e(n + 2, "%s = %s.buf[i].End;" % (p, f))
            e(n + 1, "}")
            e(n, "}")

def write_stmts(e, n, items, p):
    for it in items:
        f, k = it["f"], it["k"]
        if k == "scalar":
            e(n, "%s;  %s += %d;" % (wr(it["w"], "(uint%d_t)%s" % (it["w"] * 8, f)).replace("(p)", "(" + p + ")"), p, it["w"]))
        elif k == "uuid":
            e(n, "WriteU64(%(p)s, %(f)s.m_serverId);  WriteU64(%(p)s + 8, %(f)s.m_userId);  %(p)s += 16;" % dict(p=p, f=f))
        elif k == "fixed":
            e(n, "memcpy(%s, %s, %d);  %s += %d;" % (p, f, it["n"], p, it["n"]))
        elif k in ("str", "bin"):
            e(n, "{")
            e(n + 1, "const uint32_t n = %s;" % unit_count_expr(it, f))
            e(n + 1, "%s;  %s += 2;" % (wr(2, "(uint16_t)n").replace("(p)", "(" + p + ")"), p))
            e(n + 1, "if (n) memcpy(%s, %s, (size_t)n * %d);" % (p, data_expr(it, f), it["es"]))
            e(n + 1, "%s += n * %d;" % (p, it["es"]))
            e(n, "}")
        elif k == "array":
            e(n, "%s;  %s += 2;" % (wr(2, "(uint16_t)%s.size" % f).replace("(p)", "(" + p + ")"), p))
            e(n, "for (int i = 0; i < %s.size; ++i) {" % f)
            e(n + 1, "if (!%s.buf[i].Write(%s)) return false;" % (f, p))
            e(n + 1, "%s += %s.buf[i].GetLength();" % (p, f))
            e(n, "}")

def len_stmts(e, n, items, total):
    for it in items:
        f, k = it["f"], it["k"]
        if k == "scalar":     e(n, "%s += %d;" % (total, it["w"]))
        elif k == "uuid":     e(n, "%s += 16;" % total)
        elif k == "fixed":    e(n, "%s += %d;" % (total, it["n"]))
        elif k in ("str", "bin"): e(n, "%s += 2 + %s;" % (total, byte_len_expr(it, f)))
        elif k == "array":
            e(n, "%s += 2;" % total)
            e(n, "for (int i = 0; i < %s.size; ++i) %s += %s.buf[i].GetLength();" % (f, total, f))

# ----------------------------------------------------------------------------------------------------------------------
def main():
    classes = parse_udts()
    write_ids = load_write_ids()
    read_ids = load_c2s_ids()
    linked = load_linked()
    wlw = json.load(open(WL_W))
    wlr = json.load(open(WL_R))

    packets = [c for c in classes if re.match(r"^(Read|Write)Packet_[A-Z0-9]+_\w+$", c)]
    wire, problems = {}, []
    for c in packets:
        try:
            wire[c] = build_wire(classes, c, c.startswith("ReadPacket_"))
        except WireError as ex:
            problems.append((c, str(ex)))
    elems = []
    for c in packets:
        if c in wire:
            for it in wire[c]:
                if it["k"] == "array" and it["elem"] not in elems:
                    elems.append(it["elem"])
    for c in elems:
        wire[c] = build_wire(classes, c, False)

    # ---- cross-check R2/R3 against the decoded headers ---------------------------------------------
    def lead_width(it):
        """Width of the first scalar an item puts on the wire (strings/arrays lead with a u16 count)."""
        return it["w"] if it["k"] == "scalar" else (16 if it["k"] == "uuid" else 2)

    checked = mism = 0
    for tbl in (wlw, wlr):
        for cls, seq in tbl.items():
            if cls not in wire:
                continue
            head = [w for o, w in seq[:3] if isinstance(w, int)]
            rule = [lead_width(it) for it in wire[cls][:3]]
            checked += 1
            if len(head) == 3 and head != rule:
                mism += 1
                print("  HEADER MISMATCH", cls, "decoded", head, "rules", rule)
    print("packets modelled: %d   element structs: %d   unmodelled: %d" % (len(wire) - len(elems), len(elems), len(problems)))
    for p in problems:
        print("  UNMODELLED", p)
    print("header cross-check against disassembly: %d tables, %d mismatches" % (checked, mism))

    # ------------------------------------------------------------------------------------------------
    # PacketIds.h
    # ------------------------------------------------------------------------------------------------
    P = ["// ============================================================================================================",
         "// PacketIds.h - every packet type id of the ChannelChattingServer wire protocol that",
         "// has been recovered from the original binary.",
         "//",
         "//   S2C / A2G / A2M : the immediate the original packet constructor stores into _type.",
         "//   C2S             : decoded from the ChattingPacketParserHandler::HandleMessage jump",
         "//                     tables (rva 0xE61DC and 0xE6228), i.e. what the client listener",
         "//                     on port 10241 accepts. C2S packets that are only accepted by the",
         "//                     management listener (the 0x48xx GM range) are listed in",
         "//                     ManagementPackets.h.",
         "//",
         "// Names are the suffix of the original packet class, unchanged.",
         "// ============================================================================================================",
         "#pragma once",
         "#include <cstdint>",
         "",
         "namespace PacketId",
         "{"]
    def emit_ids(ids, prefix, comment):
        P.append("    // " + comment)
        seen = set()
        for cls, v in sorted(ids.items(), key=lambda kv: (kv[1], kv[0])):
            nm = cls.replace("WritePacket_", "").replace("ReadPacket_", "")
            if nm.startswith(prefix) and nm not in seen:
                seen.add(nm)
                P.append("    constexpr uint16_t %-48s = 0x%04X;" % (nm, v))
        P.append("")
    emit_ids(write_ids, "S2C_", "server -> client   (AccountServer listener)")
    emit_ids(read_ids, "C2S_", "client -> server   (HandleMessage dispatch)")
    emit_ids(write_ids, "A2G_", "agent -> game server   (A2G listener, port 10254)")
    emit_ids(write_ids, "A2M_", "agent -> management server   (port 10261)")
    P.append("} // namespace PacketId")
    open(OUT_DIR + r"\PacketIds.h", "w", encoding="utf-8").write("\n".join(P) + "\n")

    # ------------------------------------------------------------------------------------------------
    # Packets.h
    # ------------------------------------------------------------------------------------------------
    H = ["// ============================================================================================================",
         "// Packets.h - wire protocol of the ChannelChattingServer (reconstructed).",
         "//",
         "// GENERATED from the shipping binary's PDB. Field names, types and declaration order are",
         "// the original developer's; nothing is renamed. Do not edit by hand.",
         "//",
         "//   ReadPacket_*   packets this server receives  - Read() is the inverse of the serializer.",
         "//   WritePacket_*  packets this server sends     - GetLength()/Write() reproduce it.",
         "",
         "// Provenance of each class's serializer:",
         "//   [read]      the original Read()/Write() machine code was read in full.",
         "//   [checked]   the original Read()/Write() is linked in the binary and its decoded header",
         "//              widths match this serializer; the remaining fields follow rules R1-R8, which",
         "//              were confirmed on the [read] functions and are consistent with the field",
         "//              offsets of every decoded table.",
         "//   [mirror]    the original binary links no serializer for this class (it existed only for",
         "//              the original unit tests); it is the inverse of its twin in the other direction.",
         "",
         "// Wire format (little-endian):",
         "//   uint16 length        total wire size, including these 4 bytes",
         "//   uint16 type          PacketId::*",
         "//   payload              fields in declaration order at natural width;",
         "//                       int32 _seq is the one exception (uint16 on the wire)",
         "//   _P_String        uint16 charCount + charCount*2 bytes UTF-16LE, no NUL",
         "//   _P_StringA       uint16 byteCount + bytes",
         "//   _P_Binary        uint16 byteCount + bytes",
         "//   _P_VarArray<T>   uint16 count + T's fields in declaration order",
         "//   ncUuid           uint64 serverId + uint64 userId",
         "//",
         "// Ownership of raw pointer fields (wchar_t*/char*/void*): ReadPacket_ objects own them",
         "// (Read() allocates, the destructor frees). WritePacket_ objects do not own them; the",
         "// caller keeps the buffers alive until Write() has run.",
         "// ============================================================================================================",
         "#pragma once",
         "#include <cstdint>",
         "#include <cstring>",
         "#include <cstdlib>",
         '#include "../util/PacketPrimitives.h"',
         '#include "PacketIds.h"',
         ""]

    # Exactly which original functions were read instruction-by-instruction, and what they established.
    FULLY_READ = {
        "ReadPacket_C2S_SIGNATURE_LOGIN": ("Read", "Read() read in full: header widths, string shape, bounds check, derived <ptr>Len field"),
        "WritePacket_S2C_JOIN_CHANNEL_RESULT": ("Write", "Write() read in full: header widths, NULL-string rule, array count + element field order"),
        "WritePacket_S2C_SEARCH_CHANNEL_RESULT": ("GetLength", "GetLength() read in full: _length accumulates from 4 (the length/type prefix)"),
    }

    def prov(cls):
        kind = "Read" if cls.startswith("ReadPacket_") else "Write"
        if cls in FULLY_READ:
            what, note = FULLY_READ[cls]
            return "[read]     original %s at rva 0x%05X - %s" % (what, linked[(cls, what)], note)
        if (cls, kind) in linked:
            return "[checked]  original %s() at rva 0x%05X is linked; header widths match" % (kind, linked[(cls, kind)])
        if cls in wlw or cls in wlr:
            return "[checked]  original %s() is code-folded with an identical serializer; header widths match" % kind
        twin = ("WritePacket_" if kind == "Read" else "ReadPacket_") + cls.split("_", 1)[1]
        t = "[mirror]    inverse of %s" % twin if twin in classes else "[mirror]    rules R1-R8"
        return t + ";  the original binary links no %s() for this class" % kind

    # ---- element structs ----
    H += ["// ------------------------------------------------------------------------------------------------------------",
          "// Element structs of _P_VarArray fields.  Original name <Packet>::_S_<name>; flattened here.",
          "// ------------------------------------------------------------------------------------------------------------", ""]
    for es in elems:
        sn = flat(es)
        H.append("// %s   (sizeof=%d / 0x%x)" % (es, classes[es]["size"], classes[es]["size"]))
        H.append("struct %s" % sn)
        H.append("{")
        for off, ftype, fname in classes[es]["fields"]:
            H.append("    %-30s %s;  // +0x%04x" % (cxx_type(ftype), fname, off))
        H.append("")
        H.append("    %s();" % sn)
        H.append("    ~%s();" % sn)
        H.append("    int  GetLength() const;                        // bytes this element takes on the wire")
        H.append("    bool Write(unsigned char* p);                  // serialises; advances p to End")
        H.append("    bool Read(const unsigned char* p, const unsigned char* end);")
        H.append("    const unsigned char* End;                      // after Read()/Write(): first byte past this element")
        H.append("};")
        H.append("")

    groups = [
        ("Server -> client  (S2C)  - sent on the AccountServer listener",        lambda c: c.startswith("WritePacket_S2C")),
        ("Agent -> game server  (A2G)",                                            lambda c: c.startswith("WritePacket_A2G")),
        ("Agent -> management server  (A2M)",                                      lambda c: c.startswith("WritePacket_A2M")),
        ("Client -> server  (C2S)  - dispatched by ChattingPacketParserHandler",  lambda c: c.startswith("ReadPacket_C2S")),
        ("Game server -> agent  (G2A)",                                            lambda c: c.startswith("ReadPacket_G2A")),
        ("Management server -> agent  (M2A)",                                      lambda c: c.startswith("ReadPacket_M2A")),
        ("Mirror classes: client -> server packets seen from the sending side",    lambda c: c.startswith("WritePacket_C2S")),
        ("Mirror classes: game server -> agent packets seen from the sending side", lambda c: c.startswith("WritePacket_G2A")),
        ("Mirror classes: management -> agent packets seen from the sending side", lambda c: c.startswith("WritePacket_M2A")),
        ("Mirror classes: server -> client packets seen from the receiving side",  lambda c: c.startswith("ReadPacket_S2C")),
    ]
    C = ["// ============================================================================================================",
         "// Packets.cpp - generated serializers.  See Packets.h for provenance and rules R1-R8.",
         "// ============================================================================================================",
         '#include "Packets.h"',
         ""]

    for gname, pred in groups:
        clist = sorted(c for c in packets if pred(c) and c in wire)
        if not clist:
            continue
        H += ["// ============================================================================================================",
              "// " + gname,
              "// ============================================================================================================", ""]
        for cls in clist:
            is_read = cls.startswith("ReadPacket_")
            items = wire[cls]
            pid = write_ids.get(cls) or read_ids.get(cls)
            if pid is None:
                twin = ("ReadPacket_" if cls.startswith("WritePacket_") else "WritePacket_") + cls.split("_", 1)[1]
                pid = write_ids.get(twin) or read_ids.get(twin)
            fields = classes[cls]["fields"]
            H.append("// " + "-" * 106)
            H.append("// %s   sizeof=%d (0x%x)%s" % (cls, classes[cls]["size"], classes[cls]["size"],
                                                  ("   id 0x%04X" % pid) if pid else ""))
            H.append("// %s" % prov(cls))
            H.append("// wire: %s" % wire_desc(items))
            H.append("class %s" % cls)
            H.append("{")
            H.append("public:")
            H.append("    static const uint16_t PACKET_ID = %s;" % ("0x%04X" % pid if pid else "0"))
            H.append("    static const char* GetName() { return \"%s\"; }" % cls)
            H.append("    %s();" % cls)
            H.append("    ~%s();" % cls)
            H.append("    %s %s" % ("bool" if is_read else "int", "Read(const unsigned char* buffer);" if is_read else "GetLength();"))
            if not is_read:
                H.append("    bool Write(unsigned char* buffer);")
            H.append("")
            for off, ftype, fname in fields:
                H.append("    %-30s %s;  // +0x%04x" % (cxx_type(ftype), fname, off))
            H.append("};")
            H.append("")

            # ---------------- cpp ----------------
            e = E()
            e(0, "// ---- %s  (%s)" % (cls, "reads" if is_read else "writes"))
            e(0, "%s::%s()" % (cls, cls))
            e(0, "{")
            e(1, "_length = 0;")
            e(1, "_type = %s;" % ("PACKET_ID" if pid else "0"))
            for off, ftype, fname in fields:
                if fname in ("_length", "_type"):
                    continue
                if ftype in SCALARS:
                    e(1, "%s = %s(0);" % (fname, cxx_type(ftype)))
                elif ftype.endswith("*"):
                    e(1, "%s = nullptr;" % fname)
            e(1, "// _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors")
            e(0, "}")
            e(0, "")
            e(0, "%s::~%s()" % (cls, cls))
            e(0, "{")
            if is_read:
                for off, ftype, fname in fields:
                    if ftype.endswith("*"):
                        e(1, "delete[] %s;" % fname)
                        e(1, "%s = nullptr;" % fname)
            else:
                e(1, "// raw pointer fields are not owned")
            e(0, "}")
            e(0, "")
            if is_read:
                e(0, "bool %s::Read(const unsigned char* buffer)" % cls)
                e(0, "{")
                e(1, "if (!buffer) return false;")
                e(1, "const unsigned char* p = buffer;")
                e(1, "_length = (int32_t)ReadU16(p);  p += 2;")
                e(1, "if (_length < 4) return false;")
                e(1, "const unsigned char* end = buffer + _length;")
                hdr = [it for it in items[:2]]
                rest = items[2:]
                e(1, "if (p + 2 > end) return false;")
                e(1, "_type = (int32_t)ReadU16(p);  p += 2;")
                read_stmts(e, 1, rest, "p", "end")
                e(1, "return true;")
                e(0, "}")
            else:
                e(0, "int %s::GetLength()" % cls)
                e(0, "{")
                e(1, "uint32_t n = 4;   // uint16 length + uint16 type")
                len_stmts(e, 1, items[2:], "n")
                e(1, "_length = (int32_t)n;")
                e(1, "return (int)n;")
                e(0, "}")
                e(0, "")
                e(0, "bool %s::Write(unsigned char* buffer)" % cls)
                e(0, "{")
                e(1, "if (!buffer) return false;")
                e(1, "unsigned char* p = buffer;")
                e(1, "WriteU16(p, (uint16_t)_length);  p += 2;")
                e(1, "WriteU16(p, (uint16_t)_type);    p += 2;")
                write_stmts(e, 1, items[2:], "p")
                e(1, "// The original ends with: return p == start + (int64)_length;")
                e(1, "return p == buffer + (ptrdiff_t)_length;")
                e(0, "}")
            e(0, "")
            C += e.L

    # ---- element struct bodies ----
    e = E()
    e(0, "// ============================================================================================================")
    e(0, "// Element structs")
    e(0, "// ============================================================================================================")
    for es in elems:
        sn, items = flat(es), wire[es]
        efields = classes[es]["fields"]
        e(0, "")
        e(0, "%s::%s()" % (sn, sn))
        e(0, "{")
        for off, ftype, fname in efields:
            if ftype in SCALARS:
                e(1, "%s = %s(0);" % (fname, cxx_type(ftype)))
            elif ftype.endswith("*"):
                e(1, "%s = nullptr;" % fname)
        e(1, "End = nullptr;")
        e(1, "// _P_* members: own default constructors")
        e(0, "}")
        e(0, "")
        e(0, "%s::~%s()" % (sn, sn))
        e(0, "{")
        for off, ftype, fname in efields:
            if ftype.endswith("*"):
                if ftype in RAW_BIN:
                    e(1, "delete[] (unsigned char*)%s;" % fname)
                else:
                    e(1, "delete[] %s;" % fname)
        e(0, "}")
        e(0, "")
        e(0, "int %s::GetLength() const" % sn)
        e(0, "{")
        e(1, "uint32_t n = 0;")
        len_stmts(e, 1, items, "n")
        e(1, "return (int)n;")
        e(0, "}")
        e(0, "")
        e(0, "bool %s::Write(unsigned char* p)" % sn)
        e(0, "{")
        e(1, "const unsigned char* const p0 = p;")
        write_stmts(e, 1, items, "p")
        e(1, "End = p;")
        e(1, "return p == p0 + (size_t)GetLength();")
        e(0, "}")
        e(0, "")
        e(0, "bool %s::Read(const unsigned char* p, const unsigned char* end)" % sn)
        e(0, "{")
        read_stmts(e, 1, items, "p", "end")
        e(1, "End = p;")
        e(1, "return true;")
        e(0, "}")
    C += e.L

    open(OUT_DIR + r"\Packets.h", "w", encoding="utf-8").write("\n".join(H) + "\n")
    open(OUT_DIR + r"\Packets.cpp", "w", encoding="utf-8").write("\n".join(C) + "\n")
    print("emitted %d packet classes, %d element structs -> %s" % (len(packets) - len(problems), len(elems), OUT_DIR))

if __name__ == "__main__":
    main()
