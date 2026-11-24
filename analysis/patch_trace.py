import re
# 1) AccountServer::OnConnected: print session pointer
p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\servers\AccountServer.cpp"
c = open(p, encoding="utf-8").read()
old = """    Session* s = new Session(reinterpret_cast<TcpSession*>(c), nullptr);
    c->appData = s;"""
new = """    Session* s = new Session(reinterpret_cast<TcpSession*>(c), nullptr);
    c->appData = s;
    LogInfoA("ACDBG new session=%p", (void*)s);"""
assert old in c
c = c.replace(old, new, 1)
open(p, "w", encoding="utf-8").write(c)

# 2) handler: after find, dump raw uuid bytes
p2 = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\protocol\ChattingPacketParserHandler.cpp"
c2 = open(p2, encoding="utf-8").read()
old2 = 'g_dbgSession = session;'
new2 = """g_dbgSession = session;
    { const unsigned char* q = (const unsigned char*)&session->uuid; char hx[40]; for (int i = 0; i < 16; i++) sprintf_s(hx + i * 2, 3, "%02X", q[i]); LogInfoA("AURDBG found session=%p uuidraw=%s", (void*)session, hx); }"""
assert old2 in c2
c2 = c2.replace(old2, new2, 1)
open(p2, "w", encoding="utf-8").write(c2)

# 3) bridge add: print w->session
p3 = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\chat\Registries.cpp"
c3 = open(p3, encoding="utf-8").read()
old3 = """    w->session = session;
    { ncUuid k = w->GetKey();"""
new3 = """    w->session = session;
    LogInfoA("LRADDBG2 w=%p w->session=%p", (void*)w, (void*)w->session);
    { ncUuid k = w->GetKey();"""
assert old3 in c3
c3 = c3.replace(old3, new3, 1)
open(p3, "w", encoding="utf-8").write(c3)
print("ok")
