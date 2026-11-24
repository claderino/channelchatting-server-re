#!/usr/bin/env python3
"""Filter the PDB UDT/enum/typedef dumps down to application-specific types,
excluding CRT/std/Windows SDK/gtest/tinyxml/jsoncpp noise."""
import re

SRC_UDT = r"C:\serverside_re\channelchatting\analysis\pdb_dump\udts.txt"
SRC_ENUM = r"C:\serverside_re\channelchatting\analysis\pdb_dump\enums.txt"
SRC_TDEF = r"C:\serverside_re\channelchatting\analysis\pdb_dump\typedefs.txt"
OUT = r"C:\serverside_re\channelchatting\analysis\app_types.txt"

NOISE = [
    r"^class std::", r"^struct std::", r"^union std::", r"^enum std::",
    r"^class testing::", r"^struct testing::", r"^enum testing::",
    r"^class TiXml", r"^struct TiXml", r"^enum TiXml", r"^class TiXmlAttribute", r"^class TiXmlCursor",
    r"^class Json::", r"^struct Json::", r"^enum Json::",
    r"^class `anonymous namespace'::$_",  # CRT internals sometimes anon
    r"^struct _", r"^union _", r"^enum _[a-z]", r"^struct tag", r"^union tag", r"^enum tag",
    r"^struct __", r"^union __",
    r"extraBytes", r"<unnamed-tag>", r"::_Redbl", r"::_Bxty", r"::_Tree_val", r"::_Tmap_traits",
    r"::_Tset_traits", r"::_Hash_compare", r"::_Umap_traits", r"::_Uset_traits", r"::_List",
    r"::_Pairib", r"::_Deque", r"::_String_val", r"::_String_iter", r"::_Vector_val",
    r"::_Iterator", r"::_Allocate", r"::_Wrap", r"::_Com_pair", r"::_Ref_count", r"::_Func",
    r"::_Bind", r"::_Ph", r"::_Call", r"::_Invoker", r"::_Get", r"::_Is", r"::_Can",
    r"::_Unique", r"::_Shared", r"::_Local", r"::_Fake", r"::_Aligned", r"::_Temp",
    r"^class type_info", r"^struct __type_info_node", r"^struct lconv", r"^struct _iobuf",
    r"^struct localeinfo", r"^struct threadlocaleinfo", r"^struct _Collvec", r"^struct _Cvtvec",
    r"^struct _Ctypevec", r"^struct _localeval", r"^struct __m", r"^union __m", r"^struct _lldiv",
    r"^struct _ldiv", r"^struct _FILETIME", r"^struct _GUID", r"^struct _LARGE", r"^union _LARGE",
    r"^union _ULARGE", r"^struct _SYSTEMTIME", r"^struct _RTL_", r"^struct _LIST_ENTRY",
    r"^struct _TP_", r"^struct _ACTIVATION", r"^struct I[A-Z]", r"^struct H[A-Z]+__",
    r"^struct SC_HANDLE__", r"^struct HWINSTA__", r"^struct HINSTANCE__", r"^struct HKEY__",
    r"^struct _s__RTTI", r"^struct _s__Catchable", r"^struct _TypeDescriptor", r"^struct _PMD",
    r"^struct _RTTI", r"^enum ReplacesCorHdr", r"^enum MULTICAST", r"^enum _SC_ACTION",
    r"^enum _FINDEX", r"^enum _HEAP_INFORMATION", r"^enum _NT_PRODUCT", r"^enum _ALTERNATIVE",
    r"^enum INTRNCVT", r"^enum _RTC_", r"^enum _MINIDUMP", r"^enum ADDRESS_MODE", r"^enum SYM_TYPE",
    r"^enum INTERNET_", r"^enum _tagINTERNET", r"^enum __MIDL", r"^enum Uri_", r"^enum DISPLAYCONFIG",
    r"^enum PIDMSI", r"^enum VARENUM", r"^enum InternetCookieState", r"^enum SA_Attr",
    r"^enum _State$",  # keep _State! remove this line
]
# careful: keep app enums like _State, _ClientType etc. Only exclude lowercase suffixes
NOISE = [n for n in NOISE if n != r"^enum _State$"]

noise_re = [re.compile(n) for n in NOISE]

def keep(block_first_line):
    for r in noise_re:
        if r.search(block_first_line):
            return False
    return True

def split_blocks(path):
    text = open(path, encoding="utf-8", errors="replace").read()
    blocks = []
    cur = []
    for line in text.splitlines():
        cur.append(line)
        if line == "};" or line == "}":
            blocks.append("\n".join(cur) + "\n")
            cur = []
    if cur:
        blocks.append("\n".join(cur))
    # strip leading blank lines from each block
    fixed = []
    for b in blocks:
        ls = b.splitlines()
        while ls and not ls[0].strip():
            ls.pop(0)
        if ls:
            fixed.append("\n".join(ls))
    return fixed

out = open(OUT, "w", encoding="utf-8", errors="replace")
count = 0
for path in (SRC_UDT, SRC_ENUM, SRC_TDEF):
    for b in split_blocks(path):
        first = b.splitlines()[0] if b.splitlines() else ""
        if keep(first):
            out.write(b + "\n")
            count += 1
out.close()
print(f"{count} app-relevant type blocks kept")
