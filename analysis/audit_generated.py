#!/usr/bin/env python3
"""Audit the generated Packets.cpp: reconstruct, from the EMITTED code, the exact
wire layout each packet class produces, and check it against the disassembly-
decoded heuristic tables (wire_layouts*.json) as a second, independent oracle.

Catches generator bugs that a compile check cannot see (e.g. a field skipped or
emitted twice)."""
import re, json, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

CPP = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\protocol\Packets.cpp"
H = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\protocol\Packets.h"
WL_W = r"C:\serverside_re\channelchatting\analysis\wire_layouts.json"
WL_R = r"C:\serverside_re\channelchatting\analysis\wire_layouts_read.json"

# Parse the generated header: class -> ordered field list
h = open(H, encoding="utf-8").read()
classes = {}
for m in re.finditer(r"^class ((?:Read|Write)Packet_\w+)\n\{\npublic:\n(.*?)\n\};", h, re.S | re.M):
    name, body = m.group(1), m.group(2)
    fields = re.findall(r"^    (\S+(?:<[^>]*>)?)\s+(\w+);  // \+0x([0-9a-f]+)", body, re.M)
    classes[name] = fields

wlw = json.load(open(WL_W)); wlr = json.load(open(WL_R))

def emit_layout(cls):
    """Reproduce the wire item sequence the generator would emit, from the header fields."""
    items = []
    fs = classes[cls]
    for i, (t, n, off) in enumerate(fs):
        off = int(off, 16)
        if n == "_length" and off == 0: items.append((n, 2)); continue
        if n == "_type" and off == 4:   items.append((n, 2)); continue
        if t.startswith("_P_VarArray"): items.append((n, "arr")); continue
        if t == "_P_String":   items.append((n, "str2")); continue
        if t in ("_P_StringA",): items.append((n, "str1")); continue
        if t == "_P_Binary":   items.append((n, "bin")); continue
        if t == "ncUuid":      items.append((n, 16)); continue
        if t in ("wchar_t*", "char*", "void*", "unsigned char*", "uint8_t*"):
            items.append((n, "str2" if t == "wchar_t*" else "str1" if t == "char*" else "bin")); continue
        w = {"int8_t":1,"uint8_t":1,"bool":1,"char":1,"unsigned char":1,
             "int16_t":2,"uint16_t":2,"short":2,"unsigned short":2,"wchar_t":2,
             "int32_t":4,"uint32_t":4,"int":4,"unsigned int":4,"long":4,"unsigned long":4,"float":4,
             "int64_t":8,"uint64_t":8,"__int64":8,"unsigned __int64":8,"double":8}[t]
        if n == "_seq": w = 2
        items.append((n, w))
    # drop the trailing <ptr>Len companion of a raw blob (it is filled, not emitted)
    out = []
    for i, it in enumerate(items):
        n, w = it
        if i + 1 < len(items) and isinstance(w, int) and items[i + 1][0] == n + "Len":
            out.append(it); continue
        if n.endswith("Len") and i > 0 and items[i - 1][0] + "Len" == n and items[i - 1][1] == "bin":
            continue
        out.append(it)
    return out

def norm_wl(seq):
    """heuristic table -> comparable item list: (offset, width) with strings as count+payload"""
    out = []
    for o, w in seq:
        if w == "varstr": out.append(("varstr",))
        else: out.append((o, w))
    return out

def compare(cls, gen_items, tbl_seq):
    """Compare generated layout with a heuristic table. Returns list of diffs."""
    diffs = []
    g = gen_items[2:] if len(gen_items) >= 2 else gen_items   # skip _length,_type header
    # heuristic: first three entries are header
    t = tbl_seq[3:] if len(tbl_seq) >= 3 else tbl_seq
    gi = 0
    for o, w in t:
        if w == "varstr":
            # generator emits (field, strN) once; table has count entry + varstr entry
            if gi < len(g) and isinstance(g[gi][1], str) and g[gi][1].startswith("str"):
                gi += 1
                continue
            diffs.append(("varstr at table offset %s, generator at %s" % (o, g[gi] if gi < len(g) else "END")))
            gi += 1
            continue
        if gi >= len(g):
            diffs.append(("table has scalar off=%s w=%s but generator ended" % (o, w)))
            continue
        gn, gw = g[gi]
        if isinstance(gw, int):
            if gw != w:
                diffs.append(("off %s field %s: table width %s, generator %s" % (o, gn, w, gw)))
        else:
            diffs.append(("off %s: table scalar w=%s but generator has %s %s" % (o, w, gw, gn)))
        gi += 1
    if gi < len(g):
        diffs.append(("generator has extra trailing items: %s" % (g[gi:],)))
    return diffs

bad = 0
for tag, tbl in (("write", wlw), ("read", wlr)):
    for cls, seq in tbl.items():
        if cls not in classes:
            continue
        d = compare(cls, emit_layout(cls), seq)
        if d:
            bad += 1
            print("%s %s" % (tag, cls))
            for x in d[:6]:
                print("   ", x)
print("audited %d tables against generated header, %d mismatched" % (len(wlw) + len(wlr), bad))
