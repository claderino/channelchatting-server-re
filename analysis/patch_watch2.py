p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\chat\ChatDomainBridge.cpp"
c = open(p, encoding="utf-8").read()
c = c.replace("extern Session* g_dbgSession;", "extern Session* ::g_dbgSession;", 1)
c = c.replace("if (g_dbgSession)", "if (::g_dbgSession)")
c = c.replace("g_dbgSession->uuid", "::g_dbgSession->uuid")
open(p, "w", encoding="utf-8").write(c)
print("ok")
