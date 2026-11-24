import re

def clean(path, patterns, drop_lines_containing=None):
    c = open(path, encoding="utf-8").read()
    out = []
    removed = 0
    for line in c.splitlines(keepends=True):
        if drop_lines_containing and any(k in line for k in drop_lines_containing):
            removed += 1
            continue
        out.append(line)
    c = "".join(out)
    open(path, "w", encoding="utf-8").write(c)
    print(path.split("\\")[-1], "removed", removed)

H = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\protocol\ChattingPacketParserHandler.cpp"
B = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\chat\ChatDomainBridge.cpp"
R = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\chat\Registries.cpp"
A = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\servers\AccountServer.cpp"
E = r"C:\serverside_re\channelchatting\analysis\e2e_full.cpp"

clean(H, None, ["AURDBG", "SLRDBG", "g_dbgSession = session;", "Session* g_dbgSession = nullptr;"])
clean(B, None, ["LRDBG", "LRRDBG", "g_dbgSession", "LoginReq_FindAndLock_unused"])
clean(R, None, ["LRADDBG", "SMADDBG", "LRDBG", "LRDBG_HASH"])
clean(A, None, ["ACDBG", "TSDBG"])
clean(E, None, ["TLOG(", "CLIENT cipher="])
