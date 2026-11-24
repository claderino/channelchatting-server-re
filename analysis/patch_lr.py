p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\chat\Registries.cpp"
c = open(p, encoding="utf-8").read()
old = """Session* LoginReqSessionMng::FindAndLock(ncUuid uuid)
{
    SessionWrapper* w = hash.FindAndLock(uuid);
    if (!w) return nullptr;
    ++g_loginLocks;
    return w->session;
}"""
new = """Session* LoginReqSessionMng::FindAndLock(ncUuid uuid)
{
    SessionWrapper* w = hash.FindAndLock(uuid);
    if (!w)
    {
        LogInfoA("LRDBG find MISS uuid=(%llu,%llu) size=%d", (unsigned long long)uuid.GetServerId(), (unsigned long long)uuid.GetUserId(), hash.GetSize());
        return nullptr;
    }
    ++g_loginLocks;
    return w->session;
}"""
assert old in c
c = c.replace(old, new, 1)
open(p, "w", encoding="utf-8").write(c)
print("ok")
