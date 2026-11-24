p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\servers\AccountServer.cpp"
c = open(p, encoding="utf-8").read()
old = """int AccountServer::TransportSend(Session* s, const unsigned char* buf, int len)
{
    ServerConnection* c = nullptr;
    {
        std::lock_guard<std::mutex> lk(g_sessLock);
        auto it = g_sessConns.find(s);
        if (it != g_sessConns.end()) c = it->second;
    }
    if (!c || !g_accountServer) return 0;
    return g_accountServer->SendRaw(c, buf, len) ? len : 0;
}"""
new = """int AccountServer::TransportSend(Session* s, const unsigned char* buf, int len)
{
    ServerConnection* c = nullptr;
    {
        std::lock_guard<std::mutex> lk(g_sessLock);
        auto it = g_sessConns.find(s);
        if (it != g_sessConns.end()) c = it->second;
    }
    LogInfoA("TSDBG session=%p conn=%p len=%d type=0x%02X%02X", (void*)s, (void*)c, len, len > 3 ? buf[3] : 0, len > 2 ? buf[2] : 0);
    if (!c || !g_accountServer) return 0;
    return g_accountServer->SendRaw(c, buf, len) ? len : 0;
}"""
assert old in c
c = c.replace(old, new, 1)
open(p, "w", encoding="utf-8").write(c)

p2 = r"C:\serverside_re\channelchatting\analysis\e2e_full.cpp"
c2 = open(p2, encoding="utf-8").read()
old2 = """        bool gotLogin = false;
        for (int i = 0; i < 10 && !gotLogin; i++)
        {
            if (!RecvFrame(c, f)) break;
            if (GetU16(f.data() + 2) == 0x4002) gotLogin = true;
        }"""
new2 = """        bool gotLogin = false;
        for (int i = 0; i < 10 && !gotLogin; i++)
        {
            if (!RecvFrame(c, f)) { printf("login recv timeout/err i=%d\\n", i); break; }
            printf("login loop frame type=0x%04X len=%u\\n", GetU16(f.data() + 2), GetU16(f.data()));
            if (GetU16(f.data() + 2) == 0x4002) gotLogin = true;
        }"""
assert old2 in c2
c2 = c2.replace(old2, new2, 1)
open(p2, "w", encoding="utf-8").write(c2)
print("ok")
