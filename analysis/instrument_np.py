p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\framework\NpPacketParser.cpp"
c = open(p, encoding="utf-8").read()
if "PD enter" not in c:
    c = c.replace('#include "NpPacketParser.h"', '#include "NpPacketParser.h"\n#include <cstdio>', 1)
    c = c.replace("    Packet* work = nullptr;", '    fprintf(stderr, "PD enter len=%d\\n", len);\n    Packet* work = nullptr;', 1)
    c = c.replace("    char* begin = work->GetPacketBuffer();", '    fprintf(stderr, "PD work ok\\n");\n    char* begin = work->GetPacketBuffer();', 1)
    c = c.replace("        if (mark > end) mark = end;", '        if (mark > end) mark = end;\n        fprintf(stderr, "PD mark mode=%d\\n", (int)m_parseMode);', 1)
    c = c.replace("    work->Release();\n}", '    fprintf(stderr, "PD end\\n");\n    work->Release();\n}', 1)
    open(p, "w", encoding="utf-8").write(c)
    print("instrumented")
else:
    print("already")
