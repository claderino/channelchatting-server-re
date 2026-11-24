p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\protocol\ChattingPacketParserHandler.cpp"
c = open(p, encoding="utf-8").read()
old = """    ChatDomain::LoginReq_Remove(uuid, 1);
    ChatDomain::LoginReq_Unlock(uuid);
    LogInfoA("AURDBG after remove/unlock");"""
new = """    ChatDomain::LoginReq_Remove(uuid, 1);
    ChatDomain::LoginReq_Unlock(uuid);
    LogInfoA("AURDBG after remove/unlock sessuuid=(%llu,%llu)", (unsigned long long)session->uuid.m_serverId, (unsigned long long)session->uuid.m_userId);"""
assert old in c
c = c.replace(old, new, 1)
old2 = """            LogInfoA("AURDBG after UserCache_AddAndLock user=%p", (void*)user);"""
new2 = """            LogInfoA("AURDBG after UserCache_AddAndLock user=%p sessuuid=(%llu,%llu)", (void*)user, (unsigned long long)session->uuid.m_serverId, (unsigned long long)session->uuid.m_userId);"""
assert old2 in c
c = c.replace(old2, new2, 1)
open(p, "w", encoding="utf-8").write(c)
print("ok")
