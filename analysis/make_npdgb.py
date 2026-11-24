src = open(r"C:\serverside_re\channelchatting\ChannelChattingServer\src\framework\NpPacketParser.cpp", encoding="utf-8").read()
src = src.replace('#include "NpPacketParser.h"', '#include "../ChannelChattingServer/src/framework/NpPacketParser.h"\n#include <cstdio>', 1)
src = src.replace("    char* end = begin + total;",
                  '    fprintf(stderr, "work=%p total=%d\\n", (void*)work, total);\n    char* end = begin + total;', 1)
src = src.replace("        if (!mark) break;",
                  '        fprintf(stderr, "iter scanOff=%d mark=%d mode=%d\\n", (int)(scan-begin), mark?(int)(mark-begin):-1, (int)m_parseMode);\n        if (!mark) break;', 1)
src = src.replace("            if (seg)", '            fprintf(stderr, "seg=%p segLen=%d\\n", (void*)seg, segLen);\n            if (seg)', 1)
src = src.replace("                seg->Release();",
                  '                fprintf(stderr, "before seg release\\n");\n                seg->Release();\n                fprintf(stderr, "after seg release\\n");', 1)
src = src.replace("    work->Release();\n}", '    fprintf(stderr, "stash done, releasing work\\n");\n    work->Release();\n    fprintf(stderr, "work released\\n");\n}', 1)
open(r"C:\serverside_re\channelchatting\analysis\NpDbg.cpp", "w", encoding="utf-8").write(src)
print("wrote NpDbg.cpp")
