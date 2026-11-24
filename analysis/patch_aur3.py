p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\protocol\ChattingPacketParserHandler.cpp"
c = open(p, encoding="utf-8").read()
old = """    Session* session = ChatDomain::LoginReq_FindAndLock(uuid);
    if (!session)"""
new = """    Session* session = ChatDomain::LoginReq_FindAndLock(uuid);
    if (session) LogInfoA("AURDBG found session=%p sessuuid=(%llu,%llu) gsID=%llu", (void*)session, (unsigned long long)session->uuid.m_serverId, (unsigned long long)session->uuid.m_userId, (unsigned long long)session->gameServerID);
    if (!session)"""
assert old in c
c = c.replace(old, new, 1)
open(p, "w", encoding="utf-8").write(c)
print("ok")
