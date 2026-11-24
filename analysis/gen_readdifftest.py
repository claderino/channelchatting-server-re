#!/usr/bin/env python3
"""Generate PacketReadDiffTest.inc: differential test of the reconstructed
ReadPacket_*::Read() against the ORIGINAL ones (called by rva inside the loaded
original ChannelChattingServer.exe).

Wire bytes are produced by the reconstructed mirror WritePacket_* class. Both
readers parse the same bytes: the original into a raw PDB-layout buffer, the
reconstruction into its own object; every field is then compared.

This is a sound oracle even though the bytes come from reconstructed code: if
the reconstruction's idea of a field's wire shape were wrong, the two readers
would consume different byte counts and disagree on this or later fields.

Truncated packets are also tried. A direction that must never happen is
"original rejects, reconstruction accepts". The opposite (original accepts a
packet shorter than it reads) is counted, not failed: the reconstruction
deliberately bounds-checks scalars where the original reads past the packet.
"""
import re, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_packets2 as G
import gen_difftest as D

OUT = r"C:\serverside_re\channelchatting\analysis\difftest\PacketReadDiffTest.inc"

def sym(name):
    return re.sub(r"[^A-Za-z0-9_]", "_", name)

class ReadGen(D.Gen):
    def compare(self, cls, me, raw, ind, elem=False):
        """Statements comparing reconstructed object `me` with raw PDB-layout buffer `raw`."""
        o, L = self.out, ind
        by_name = {it["f"]: it for it in self.wire[cls]}
        done_len = set()
        for off, ftype, fname in self.classes[cls]["fields"]:
            p, r = "%s.%s" % (me, fname), "(%s + 0x%x)" % (raw, off)
            it = by_name.get(fname)
            tag = "%s.%s" % (cls.split("::")[0].replace("ReadPacket_", "").replace("WritePacket_", ""), fname)
            def fail(msg):
                o.append(L + '{ why = "%s: %s"; return false; }' % (tag, msg))
            if ftype in G.SCALARS:
                t = G.cxx_type(ftype)
                o.append(L + "if (%s != (%s)*(%s*)(%s))" % (p, t, t, r))
                fail("value differs")
            elif ftype in G.RAW_WIDE or ftype == "_P_String":
                cast = "" if ftype in G.RAW_WIDE else "(const wchar_t*)"
                o.append(L + "{ const wchar_t* o = *(const wchar_t**)(%s);  const wchar_t* m = %s%s;" % (r, cast, p))
                o.append(L + "  if ((o == nullptr) != (m == nullptr) || (o && wcscmp(o, m) != 0))" % ())
                fail("wide string differs")
                o.append(L + "}")
            elif ftype in G.RAW_ANSI or ftype == "_P_StringA":
                cast = "" if ftype in G.RAW_ANSI else "(const char*)"
                o.append(L + "{ const char* o = *(const char**)(%s);  const char* m = %s%s;" % (r, cast, p))
                o.append(L + "  if ((o == nullptr) != (m == nullptr) || (o && strcmp(o, m) != 0))")
                fail("ANSI string differs")
                o.append(L + "}")
            elif ftype in G.RAW_BIN or ftype == "_P_Binary":
                lenf = it.get("len") if it else None
                if ftype == "_P_Binary":
                    lsrc, lp = "*(int32_t*)(%s + 8)" % r, "(int)%s.getLength()" % p
                    bsrc = "(const void*)%s" % p
                else:
                    lsrc, lp = "(int)%s.%s" % (me, lenf), "0"
                    lsrc = "*(int32_t*)(%s + 0x%x)" % (raw, self.field_off(cls, lenf))
                    lp = "(int)%s.%s" % (me, lenf)
                    done_len.add(lenf)
                    bsrc = "(const void*)%s" % p
                o.append(L + "{ const int lo = %s, lm = %s;" % (lsrc, lp))
                o.append(L + "  if (lo != lm)")
                fail("binary length differs")
                o.append(L + "  const unsigned char* bo = (const unsigned char*)*(const void**)(%s);" % r)
                o.append(L + "  if (lo > 0 && memcmp(bo, (const unsigned char*)%s, (size_t)lo) != 0)" % bsrc)
                fail("binary data differs")
                o.append(L + "}")
            elif ftype == "ncUuid":
                o.append(L + "if (%s.m_serverId != *(uint64_t*)(%s) || %s.m_userId != *(uint64_t*)(%s + 8))" % (p, r, p, r))
                fail("uuid differs")
            elif ftype.startswith("_P_VarArray<"):
                elem_cls = it["elem"]
                esz = self.classes[elem_cls]["size"]
                o.append(L + "{ const int no = *(int32_t*)(%s);  const unsigned char* bo = (const unsigned char*)*(const void**)(%s + 8);" % (r, r))
                o.append(L + "  if (no != %s.size)" % p)
                fail("array size differs")
                o.append(L + "  for (int i = 0; i < no; ++i)" % ())
                o.append(L + "    if (!CompareE_%s((const void*)&%s.buf[i], bo + (size_t)i * %d, why)) return false;" % (
                    sym(elem_cls), p, esz))
                o.append(L + "}")
            else:
                raise G.WireError("read-difftest: unsupported field type %r" % ftype)

    def emit_comparator(self, cls, prefix, me_type, me_cast):
        name = prefix + sym(cls)
        if name in self.emitted_fill:
            return name
        self.emitted_fill.add(name)
        o = self.out
        o.append("static bool %s(const void* me_, const unsigned char* raw, std::string& why)" % name)
        o.append("{")
        o.append("    const %s& me = *(const %s*)me_;" % (me_type, me_type))
        self.compare(cls, me_cast, "raw", "    ")
        o.append("    (void)me;")
        o.append("    return true;")
        o.append("}")
        o.append("")
        return name

    def run(self):
        self.build()
        cases = sorted(c for c in self.classes
                       if c.startswith("ReadPacket_") and (c, "Read") in self.linked)
        o = self.out
        o.append("// GENERATED by gen_readdifftest.py - do not edit.")
        o.append("// Differential test of the reconstructed ReadPacket_*::Read() against the ORIGINAL ones.")
        o.append("#include \"../../ChannelChattingServer/src/protocol/Packets.h\"")
        o.append("#include \"difftest_ctx.h\"")
        o.append("")
        rows, skipped = [], []
        # element comparators first: the per-packet comparators below call them
        for r in cases:
            for it in self.wire.get(r, []):
                if it["k"] == "array" and ("CompareE_" + sym(it["elem"])) not in self.emitted_fill:
                    self.emitted_fill.add("CompareE_" + sym(it["elem"]))
                    ecls = it["elem"]
                    o.append("static bool CompareE_%s(const void* me_, const unsigned char* raw, std::string& why)" % sym(ecls))
                    o.append("{")
                    o.append("    const %s& me = *(const %s*)me_;" % (G.flat(ecls), G.flat(ecls)))
                    self.compare(ecls, "me", "raw", "    ")
                    o.append("    return true;")
                    o.append("}")
                    o.append("")
        for r in cases:
            mirror = "WritePacket_" + r[len("ReadPacket_"):]
            if mirror not in self.classes or mirror not in self.wire:
                skipped.append((r, "no mirror write class %s" % mirror)); continue
            try:
                filler = self.emit_filler(mirror)                    # Fill_<mirror>
                cmp_name = self.emit_comparator(r, "CompareR_", r, "me")
            except G.WireError as e:
                skipped.append((r, str(e))); continue
            rows.append((r, mirror, filler, cmp_name))
        o.append("struct ReadCase")
        o.append("{")
        o.append("    const char* name;")
        o.append("    uint32_t  rvaRead, origSize;")
        o.append("    void* (*ctorMirror)(void*);  void (*dtorMirror)(void*);")
        o.append("    bool  (*fillMirror)(void*, unsigned char*, Rng&, Ctx&);")
        o.append("    int   (*mirrorGetLength)(void*);  bool (*mirrorWrite)(void*, unsigned char*);")
        o.append("    void* (*ctor)(void*);  void (*dtor)(void*);")
        o.append("    bool  (*read)(void*, const unsigned char*);")
        o.append("    bool  (*compare)(const void*, const unsigned char*, std::string&);")
        o.append("};")
        o.append("")
        for r, mirror, filler, cmp_name in rows:
            s, ms = sym(r), sym(mirror)
            o.append("static void* Ctor_%s(void* st) { return new (st) %s(); }" % (ms, mirror))
            o.append("static void  Dtor_%s(void* o) { ((%s*)o)->~%s(); }" % (ms, mirror, mirror))
            o.append("static bool  FillThunk_%s(void* o, unsigned char* raw, Rng& r, Ctx& c) { return %s(*(%s*)o, raw, r, c); }" % (ms, filler, mirror))
            o.append("static int   GetLengthThunk_%s(void* o) { return ((%s*)o)->GetLength(); }" % (ms, mirror))
            o.append("static bool  WriteThunk_%s(void* o, unsigned char* b) { return ((%s*)o)->Write(b); }" % (ms, mirror))
            o.append("static void* Ctor_%s(void* st) { return new (st) %s(); }" % (s, r))
            o.append("static void  Dtor_%s(void* o) { ((%s*)o)->~%s(); }" % (s, r, r))
            o.append("static bool  ReadThunk_%s(void* o, const unsigned char* b) { return ((%s*)o)->Read(b); }" % (s, r))
            o.append("static bool  CompareThunk_%s(const void* o, const unsigned char* raw, std::string& why) { return %s(o, raw, why); }" % (s, cmp_name))
        o.append("")
        o.append("static const ReadCase kReadCases[] =")
        o.append("{")
        for r, mirror, filler, cmp_name in rows:
            s, ms = sym(r), sym(mirror)
            o.append('    { "%s", 0x%05X, %d, &Ctor_%s, &Dtor_%s, &FillThunk_%s, &GetLengthThunk_%s, &WriteThunk_%s, &Ctor_%s, &Dtor_%s, &ReadThunk_%s, &CompareThunk_%s },' % (
                r, self.linked[(r, "Read")], self.classes[r]["size"], ms, ms, ms, ms, ms, s, s, s, s))
        o.append("};")
        o.append("")
        o.append("static const size_t kReadCaseCount = sizeof(kReadCases) / sizeof(kReadCases[0]);")
        o.append("")
        open(OUT, "w", encoding="utf-8").write("\n".join(o) + "\n")
        print("read differential cases: %d   skipped: %d" % (len(rows), len(skipped)))
        for k, v in skipped:
            print("  skipped %s: %s" % (k, v))

if __name__ == "__main__":
    ReadGen().run()
