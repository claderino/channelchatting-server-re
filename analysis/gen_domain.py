#!/usr/bin/env python3
"""Generate the domain-model header (Domain.h) from the PDB layouts:
Session, User, Channel, ChannelMember, UserInfo, UserGameInfo, MemberInfo, Job,
ChannelChattingArgs, ChatGuard, the registry containers (UserCache, SessionMng,
LoginReqSessionMng, Directory, ChannelMng), AccountServer, and the framework
classes they derive from, with original member names/offsets preserved as
comments. Method lists come from functions.txt."""
import re, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

AN = r"C:\serverside_re\channelchatting\analysis"
UDTS = AN + r"\pdb_dump\udts.txt"
FUNCS = AN + r"\pdb_dump\functions.txt"
OUT = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\chat\Domain.h"

WANTED = [
    "Session", "SessionTemplate<Session>", "User", "UserGameInfo", "UserInfo",
    "Channel", "ChannelMember", "ChatGuard", "MemberInfo", "Job",
    "ChannelChattingArgs", "UserCache", "SessionMng", "LoginReqSessionMng",
    "Directory", "DirEntry", "ChannelMng", "AccountServer",
    "ServerTemplate<AccountServer,Session>", "ScopeSession", "SessionWrapper",
    "ncUuid", "Array<unsigned int,unsigned int,1,0>", "GuildChannelRequestContainer<GUILD_CHANNEL_CREATE_REQ>",
    "GuildChannelRequestContainer<GUILD_CHANNEL_JOIN_REQ>", "GUILD_CHANNEL_CREATE_REQ", "GUILD_CHANNEL_JOIN_REQ",
    "SuffixTree", "Hash<SessionWrapper,ncUuid,1666727,12000,0,0,wchar_t const *>",
]

def parse():
    text = open(UDTS, encoding="utf-8", errors="replace").read()
    out = {}
    hdr = re.compile(r"^(class|struct) (\S+) \{  // sizeof=(\d+) \(0x[0-9a-f]+\)$", re.M)
    for m in hdr.finditer(text):
        e = text.find("\n};\n", m.end())
        block = text[m.end():e]
        fields, methods, base = [], [], None
        for line in block.splitlines():
            if "// method:" in line:
                mm = re.search(r"// method: (.+?)\s+rva=0x([0-9a-f]+) len=0x([0-9a-f]+)", line)
                if mm: methods.append((mm.group(1), int(mm.group(2), 16), int(mm.group(3), 16)))
                continue
            if line.strip().startswith("// base "):
                base = line.strip()[7:]
                continue
            if line.strip().startswith("static "):
                continue
            fm = re.match(r"    (.+?)\s+(\S+);  // \+0x([0-9a-f]+)", line)
            if fm:
                fields.append((int(fm.group(3), 16), fm.group(1).strip(), fm.group(2)))
        out[m.group(2)] = {"kind": m.group(1), "size": int(m.group(3)), "fields": fields,
                           "methods": methods, "base": base}
    return out

def methods_for(classes, cls):
    """All method signatures in functions.txt belonging to cls."""
    res = []
    for line in open(FUNCS, encoding="utf-8", errors="replace"):
        if not line.startswith("rva="):
            continue
        # next line has the decorated name; we only have this line here, so match by class in the following line
    # simpler: scan pairs
    lines = open(FUNCS, encoding="utf-8", errors="replace").read().splitlines()
    for i in range(0, len(lines) - 1):
        if lines[i].startswith("rva="):
            rva = int(re.match(r"rva=0x([0-9a-f]+)", lines[i]).group(1), 16)
            deco = lines[i + 1].strip()
            if ("[" + cls + "]") in lines[i] or deco.startswith(cls + "::"):
                sig = lines[i]
                sig = re.sub(r"rva=0x[0-9a-f]+ len=0x[0-9a-f]+\s*", "", sig)
                res.append((rva, sig.strip()))
    return res

def cxx(t):
    t = t.replace(" *", "*").replace("__ptr64", "")
    m = re.match(r"^(.+?)\[(\d+)\]$", t)
    if m:
        return "%s[%s]" % (m.group(1), m.group(2))
    return t

def emit_class(classes, name, H):
    if name not in classes:
        H.append("// (not in PDB: %s)" % name)
        H.append("")
        return
    c = classes[name]
    H.append("// " + "-" * 100)
    H.append("// %s %s   sizeof=%d (0x%x)%s" % (c["kind"], name, c["size"], c["size"],
                                              ("   base: " + c["base"]) if c["base"] else ""))
    H.append("%s %s" % (c["kind"], name.replace("<", "_").replace(">", "").replace(",", "_").replace(" ", "").replace("::", "_")))
    H.append("{")
    H.append("public:")
    for off, t, n in c["fields"]:
        line = "    %-42s %s;  // +0x%04x" % (cxx(t), n, off)
        # fix array syntax: "wchar_t[65] name;" -> "wchar_t name[65];"
        m2 = re.match(r"^(\s+)(.+?)\[(\d+)\]\s+(\w+);", line)
        if m2:
            line = "%s%s %s[%s];%s" % (m2.group(1), m2.group(2), m2.group(4), m2.group(3), line[m2.end():])
        H.append(line)
    ms = methods_for(classes, name)
    if ms:
        H.append("")
        H.append("    // original methods (rva):")
        for rva, sig in ms[:60]:
            H.append("    //   0x%05x  %s" % (rva, sig[:150]))
    H.append("};")
    H.append("")

def main():
    classes = parse()
    H = ["// ============================================================================",
         "// Domain.h - domain model of the reconstructed ChannelChattingServer.",
         "//",
         "// GENERATED from the original binary's PDB (analysis/pdb_dump/udts.txt +",
         "// functions.txt). Member names, types and offsets are the ORIGINAL's; the",
         "// trailing // +0xNNNN comments are the original PDB offsets. Method lists",
         "// (with rvas) are copied from the PDB function table so the reconstruction",
         "// can implement exactly the original surface.",
         "//",
         "// Behavioural semantics for these types are in analysis/REPORT_chatlogic.md.",
         "// ============================================================================",
         "#pragma once",
         "#include <cstdint>",
         "#include <cstring>",
         "#include <map>",
         "#include <string>",
         "#include \"../util/PacketPrimitives.h\"",
         ""]
    for w in WANTED:
        emit_class(classes, w, H)
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    open(OUT, "w", encoding="utf-8").write("\n".join(H) + "\n")
    print("wrote", OUT, len(H), "lines")

if __name__ == "__main__":
    main()
