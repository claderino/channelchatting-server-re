#!/usr/bin/env python3
"""Generate PacketDiffTest.inc: a differential test of the reconstructed wire
protocol against the ORIGINAL binary.

For every WritePacket_* class whose original GetLength()/Write() is linked in
ChannelChattingServer.exe, the test loads that EXE into the test process and
calls the original functions by rva. The same randomized field values are
placed into (a) the reconstructed object and (b) a raw buffer laid out exactly
like the original class according to its PDB. Both serializers run and their
lengths and bytes are compared.

The original Write()/GetLength() are leaf functions (memmove/wcslen only), so
they are safe to call in a LoadLibrary()-loaded image. Read() is not: it calls
malloc() through a CRT that never initialised, so reads are not covered here.
"""
import re, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_packets2 as G

OUT = r"C:\serverside_re\channelchatting\analysis\difftest\PacketDiffTest.inc"

def sym(name):
    return re.sub(r"[^A-Za-z0-9_]", "_", name)

class Gen:
    def __init__(self):
        self.classes = G.parse_udts()
        self.linked = G.load_linked()
        self.wire = {}
        self.out = []
        self.skipped = {}
        self.emitted_fill = set()

    def build(self):
        pats = [c for c in self.classes if re.match(r"^(Read|Write)Packet_[A-Z0-9]+_\w+$", c)]
        for c in pats:
            try:
                self.wire[c] = G.build_wire(self.classes, c, c.startswith("ReadPacket_"))
            except G.WireError:
                pass
        for c in pats:
            for it in self.wire.get(c, []):
                if it["k"] == "array" and it["elem"] not in self.wire:
                    self.wire[it["elem"]] = G.build_wire(self.classes, it["elem"], False)

    # ---- fillers -------------------------------------------------------------------------------------------------
    def fill(self, cls, me, raw, ind):
        """Statements giving the reconstructed object `me` and the raw PDB-layout buffer `raw`
        identical random values."""
        o, L = self.out, ind
        by_name = {it["f"]: it for it in self.wire[cls]}
        for off, ftype, fname in self.classes[cls]["fields"]:
            p, r = "%s.%s" % (me, fname), "(%s + 0x%x)" % (raw, off)
            it = by_name.get(fname)
            if ftype in G.SCALARS:
                t = G.cxx_type(ftype)
                o.append(L + "{ %s v = (%s)rng.Next();  %s = v;  *(%s*)(%s) = v; }" % (t, t, p, t, r))
            elif ftype == "_P_String":
                # leave some strings NULL to exercise the "count 0" rule
                o.append(L + "if (rng.Null()) { *(wchar_t**)(%s) = nullptr; *(int32_t*)(%s + 8) = 0; }" % (r, r))
                o.append(L + "else { const std::wstring& s = ctx.Wide();  if (!%s.copy(s.c_str())) return false;" % p)
                o.append(L + "      *(wchar_t**)(%s) = (wchar_t*)s.data();  *(int32_t*)(%s + 8) = (int32_t)s.size(); }" % (r, r))
            elif ftype == "_P_StringA":
                o.append(L + "if (rng.Null()) { *(char**)(%s) = nullptr; *(int32_t*)(%s + 8) = 0; }" % (r, r))
                o.append(L + "else { const std::string& s = ctx.Ansi();  if (!%s.copy(s.c_str())) return false;" % p)
                o.append(L + "      *(char**)(%s) = (char*)s.data();  *(int32_t*)(%s + 8) = (int32_t)s.size(); }" % (r, r))
            elif ftype == "_P_Binary":
                o.append(L + "{ const std::vector<unsigned char>& b = ctx.Bytes();  if (!%s.copy(b.empty() ? nullptr : b.data(), (int)b.size()) && !b.empty()) return false;" % p)
                o.append(L + "  *(void**)(%s) = (void*)b.data();  *(int32_t*)(%s + 8) = (int32_t)b.size(); }" % (r, r))
            elif ftype in G.RAW_WIDE:
                o.append(L + "if (rng.Null()) { %s = nullptr; *(wchar_t**)(%s) = nullptr; }" % (p, r))
                o.append(L + "else { const std::wstring& s = ctx.Wide();  %s = (wchar_t*)s.data();  *(wchar_t**)(%s) = (wchar_t*)s.data(); }" % (p, r))
            elif ftype in G.RAW_ANSI:
                o.append(L + "if (rng.Null()) { %s = nullptr; *(char**)(%s) = nullptr; }" % (p, r))
                o.append(L + "else { const std::string& s = ctx.Ansi();  %s = (char*)s.data();  *(char**)(%s) = (char*)s.data(); }" % (p, r))
            elif ftype in G.RAW_BIN:
                if not (it and it.get("len")):
                    raise G.WireError("raw binary field %s.%s has no length companion" % (cls, fname))
                o.append(L + "{ const std::vector<unsigned char>& b = ctx.Bytes();  %s = (void*)b.data();  %s = (%s)b.size();" % (p, "%s.%s" % (me, it["len"]), self.scalar_type(cls, it["len"])))
                o.append(L + "  *(void**)(%s) = (void*)b.data();  *(%s*)(%s + 0x%x) = (%s)b.size(); }" % (
                    r, self.scalar_type(cls, it["len"]), raw, self.field_off(cls, it["len"]), self.scalar_type(cls, it["len"])))
            elif ftype == "ncUuid":
                o.append(L + "{ ncUuid u(rng.Next(), rng.Next());  %s = u;  *(uint64_t*)(%s) = u.m_serverId;  *(uint64_t*)(%s + 8) = u.m_userId; }" % (p, r, r))
            elif ftype.startswith("_P_VarArray<"):
                elem = it["elem"]
                esz = self.classes[elem]["size"]
                v = "a%x" % off
                o.append(L + "{")
                o.append(L + "    const int %(v)s_n = (int)(rng.Next() %% 6);" % dict(v=v))
                o.append(L + "    if (!%s.alloc(%s_n)) return false;" % (p, v))
                # The original indexes buf[i] as buf + i*sizeof(elem): ONE contiguous block, kept alive in ctx.
                o.append(L + "    ctx.e.push_back(std::vector<unsigned char>((size_t)%s_n * %d, 0));" % (v, esz))
                o.append(L + "    unsigned char* %s_raw = ctx.e.back().data();" % v)
                o.append(L + "    *(int32_t*)(%s) = %s_n;" % (r, v))
                o.append(L + "    *(void**)(%s + 8) = %s_n ? (void*)%s_raw : nullptr;" % (r, v, v))
                o.append(L + "    for (int i = 0; i < %s_n; ++i) {" % v)
                self.fill(elem, "%s.buf[i]" % p, "%s_raw + (size_t)i * %d" % (v, esz), L + "        ")
                o.append(L + "    }")
                o.append(L + "}")
            else:
                raise G.WireError("unsupported field type %r" % ftype)

    def field_off(self, cls, name):
        for off, t, n in self.classes[cls]["fields"]:
            if n == name:
                return off
        raise KeyError(name)

    def scalar_type(self, cls, name):
        for off, t, n in self.classes[cls]["fields"]:
            if n == name:
                return G.cxx_type(t)
        raise KeyError(name)

    def emit_filler(self, cls):
        if cls in self.emitted_fill:
            return "Fill_" + sym(cls)
        self.emitted_fill.add(cls)
        name = "Fill_" + sym(cls)
        self.out.append("static bool %s(%s& me, unsigned char* raw, Rng& rng, Ctx& ctx)" % (name, cls))
        self.out.append("{")
        self.fill(cls, "me", "raw", "    ")
        self.out.append("    return true;")
        self.out.append("}")
        self.out.append("")
        return name

    def run(self):
        self.build()
        cases = sorted(c for c in self.classes
                       if c.startswith("WritePacket_") and (c, "Write") in self.linked and (c, "GetLength") in self.linked)
        o = self.out
        o.append("// GENERATED by gen_difftest.py - do not edit.")
        o.append("// A differential test against the ORIGINAL ChannelChattingServer.exe.")
        o.append("//")
        o.append("// Each case fills the reconstructed object and a raw buffer laid out like the")
        o.append("// original class (PDB offsets) with the SAME random values, then runs the original")
        o.append("// GetLength()/Write() (called by rva inside the loaded original image) and the")
        o.append("// reconstructed ones, and compares length and bytes.")
        o.append("//")
        o.append("// Only WritePacket classes are here: the original Read() calls malloc() through a CRT")
        o.append("// that is not initialised when the image is loaded with LoadLibrary().")
        o.append("#include \"../../ChannelChattingServer/src/protocol/Packets.h\"")
        o.append("")
        o.append("#include \"difftest_ctx.h\"")
        o.append("")
        rows = []
        for cls in cases:
            try:
                filler = self.emit_filler(cls)
            except G.WireError as e:
                self.skipped[cls] = str(e)
                continue
            rows.append((cls, filler, self.classes[cls]["size"]))
        o.append("struct DiffCase")
        o.append("{")
        o.append("    const char* name;")
        o.append("    uint32_t  rvaGetLength, rvaWrite;     // of the ORIGINAL functions")
        o.append("    uint32_t  origSize;                   // sizeof(original class) per its PDB")
        o.append("    void*    (*ctor)(void* storage);      // reconstructed object")
        o.append("    void     (*dtor)(void* obj);")
        o.append("    bool     (*fill)(void* obj, unsigned char* raw, Rng& rng, Ctx& ctx);")
        o.append("    int      (*getLength)(void* obj);")
        o.append("    bool     (*write)(void* obj, unsigned char* buffer);")
        o.append("    void     (*setLength)(void* obj, int32_t length);   // for the corrupted-_length test")
        o.append("};")
        o.append("")
        for cls, filler, size in rows:
            s = sym(cls)
            o.append("static void* Ctor_%s(void* st) { return new (st) %s(); }" % (s, cls))
            o.append("static void  Dtor_%s(void* o) { ((%s*)o)->~%s(); }" % (s, cls, cls))
            o.append("static bool  FillThunk_%s(void* o, unsigned char* raw, Rng& r, Ctx& c) { return %s(*(%s*)o, raw, r, c); }" % (s, filler, cls))
            o.append("static int   GetLengthThunk_%s(void* o) { return ((%s*)o)->GetLength(); }" % (s, cls))
            o.append("static bool  WriteThunk_%s(void* o, unsigned char* b) { return ((%s*)o)->Write(b); }" % (s, cls))
            o.append("static void  SetLengthThunk_%s(void* o, int32_t n) { ((%s*)o)->_length = n; }" % (s, cls))
        o.append("")
        o.append("static const DiffCase kDiffCases[] =")
        o.append("{")
        for cls, filler, size in rows:
            s = sym(cls)
            o.append('    { "%s", 0x%05X, 0x%05X, %d, &Ctor_%s, &Dtor_%s, &FillThunk_%s, &GetLengthThunk_%s, &WriteThunk_%s, &SetLengthThunk_%s },' % (
                cls, self.linked[(cls, "GetLength")], self.linked[(cls, "Write")], size, s, s, s, s, s, s))
        o.append("};")
        o.append("")
        o.append("static const size_t kDiffCaseCount = sizeof(kDiffCases) / sizeof(kDiffCases[0]);")
        o.append("")
        os.makedirs(os.path.dirname(OUT), exist_ok=True)
        open(OUT, "w", encoding="utf-8").write("\n".join(o) + "\n")
        print("differential cases: %d   skipped: %d" % (len(rows), len(self.skipped)))
        for k, v in self.skipped.items():
            print("  skipped %s: %s" % (k, v))

if __name__ == "__main__":
    Gen().run()
