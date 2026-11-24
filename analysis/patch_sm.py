p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\chat\Registries.cpp"
c = open(p, encoding="utf-8").read()
old = """bool SessionMng::Add(Session* session)
{
    if (!session) return false;
    bool added = false;
    SessionWrapper* w = hash.AddAndLock(session->uuid, &added);
    if (!w || !added) { if (w) hash.Unlock(session->uuid); return false; }
    w->session = session;
    hash.Unlock(session->uuid);
    ++nSessionObject;
    return true;
}"""
new = """bool SessionMng::Add(Session* session)
{
    if (!session) return false;
    LogInfoA("SMADDBG enter uuid(%llu,%llu)", (unsigned long long)session->uuid.GetServerId(), (unsigned long long)session->uuid.GetUserId());
    bool added = false;
    SessionWrapper* w = hash.AddAndLock(session->uuid, &added);
    LogInfoA("SMADDBG after AddAndLock w=%p added=%d", (void*)w, added ? 1 : 0);
    if (!w || !added) { if (w) hash.Unlock(session->uuid); return false; }
    w->session = session;
    hash.Unlock(session->uuid);
    ++nSessionObject;
    LogInfoA("SMADDBG done");
    return true;
}"""
assert old in c
c = c.replace(old, new, 1)
open(p, "w", encoding="utf-8").write(c)
print("ok")
