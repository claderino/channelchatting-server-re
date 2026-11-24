p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\protocol\ChattingPacketParserHandler.cpp"
c = open(p, encoding="utf-8").read()

old = """    ChatDomain::LoginReq_Remove(uuid, 1);
    ChatDomain::LoginReq_Unlock(uuid);

    int outCode = (result != 0) ? (int)result : 0;
    if (result == 0)
    {
        if (ChatDomain::CheckDoubleLogin(session->chatName, uuid, session->clientType))
        {
            outCode = ChatResult::DOUBLE_LOGIN;
        }
        else
        {
            session->logged = true;"""
new = """    ChatDomain::LoginReq_Remove(uuid, 1);
    ChatDomain::LoginReq_Unlock(uuid);
    LogInfoA("AURDBG after remove/unlock");

    int outCode = (result != 0) ? (int)result : 0;
    if (result == 0)
    {
        if (ChatDomain::CheckDoubleLogin(session->chatName, uuid, session->clientType))
        {
            outCode = ChatResult::DOUBLE_LOGIN;
        }
        else
        {
            LogInfoA("AURDBG before session fields");
            session->logged = true;"""
assert old in c
c = c.replace(old, new, 1)

old2 = """                ChatDomain::SessionMng_Add(session);
                user->state = 1;"""
new2 = """                ChatDomain::SessionMng_Add(session);
                LogInfoA("AURDBG session added, user=%p", (void*)user);
                user->state = 1;"""
assert old2 in c
c = c.replace(old2, new2, 1)
open(p, "w", encoding="utf-8").write(c)
print("ok")
