p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\protocol\ChattingPacketParserHandler.cpp"
c = open(p, encoding="utf-8").read()
old = """            bool added = false;
            User* user = ChatDomain::UserCache_AddAndLock(uuid, session->chatName, &added);
            if (!user)"""
new = """            bool added = false;
            LogInfoA("AURDBG before UserCache_AddAndLock");
            User* user = ChatDomain::UserCache_AddAndLock(uuid, session->chatName, &added);
            LogInfoA("AURDBG after UserCache_AddAndLock user=%p", (void*)user);
            if (!user)"""
assert old in c
c = c.replace(old, new, 1)
open(p, "w", encoding="utf-8").write(c)
print("ok")
