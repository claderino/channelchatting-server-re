import re
p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\framework\NpPacketParser.cpp"
c = open(p, encoding="utf-8").read()
# remove all fprintf instrumentation lines
out = [l for l in c.splitlines(keepends=True) if "fprintf(stderr" not in l]
c = "".join(out)
c = c.replace('#include "NpPacketParser.h"\n#include <cstdio>', '#include "NpPacketParser.h"', 1)
open(p, "w", encoding="utf-8").write(c)
print("reverted")
