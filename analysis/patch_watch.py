p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\chat\ChatDomainBridge.cpp"
c = open(p, encoding="utf-8").read()
old = """    bool LoginReq_Remove(ncUuid uuid, int code)
    {
        return LoginReqSessionMng::GetInstance().Remove(uuid, code);
    }"""
new = """    bool LoginReq_Remove(ncUuid uuid, int code)
    {
        extern Session* g_dbgSession;
        if (g_dbgSession) LogInfoA("LRRDBG before remove sessuuid=(%llu,%llu)", (unsigned long long)g_dbgSession->uuid.GetServerId(), (unsigned long long)g_dbgSession->uuid.GetUserId());
        bool r = LoginReqSessionMng::GetInstance().Remove(uuid, code);
        if (g_dbgSession) LogInfoA("LRRDBG after remove r=%d sessuuid=(%llu,%llu)", r ? 1 : 0, (unsigned long long)g_dbgSession->uuid.GetServerId(), (unsigned long long)g_dbgSession->uuid.GetUserId());
        return r;
    }"""
assert old in c
c = c.replace(old, new, 1)
open(p, "w", encoding="utf-8").write(c)

# define g_dbgSession in the handler and set it after find
p2 = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\protocol\ChattingPacketParserHandler.cpp"
c2 = open(p2, encoding="utf-8").read()
old2 = 'static ChattingPacketParserHandler::SendHook g_sendHook = nullptr;'
new2 = 'static ChattingPacketParserHandler::SendHook g_sendHook = nullptr;\nSession* g_dbgSession = nullptr;'
assert old2 in c2
c2 = c2.replace(old2, new2, 1)
old3 = 'if (session) LogInfoA("AURDBG found session=%p'
i = c2.find(old3)
assert i >= 0
c2 = c2[:i] + 'g_dbgSession = session;\n    ' + c2[i:]
open(p2, "w", encoding="utf-8").write(c2)
print("ok")
