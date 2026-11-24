p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\chat\ChatDomainBridge.cpp"
c = open(p, encoding="utf-8").read()

old = """    bool LoginReq_AddAndLock(ncUuid uuid, Session* session, bool* added)
    {
        return LoginReqSessionMng::GetInstance().AddAndLock(uuid, session, added);
    }"""
new = """    bool LoginReq_AddAndLock(ncUuid uuid, Session* session, bool* added)
    {
        bool r = LoginReqSessionMng::GetInstance().AddAndLock(uuid, session, added);
        LogInfoA("LRDBG add uuid(%llu,%llu) r=%d size=%d", (unsigned long long)uuid.GetServerId(), (unsigned long long)uuid.GetUserId(), r ? 1 : 0, LoginReqSessionMng::GetInstance().GetSize());
        return r;
    }"""
assert old in c, "add not found"
c = c.replace(old, new, 1)

old2 = """    Session* LoginReq_FindAndLock(ncUuid uuid)
    {"""
i = c.find(old2)
assert i >= 0
new2 = """    Session* LoginReq_FindAndLock(ncUuid uuid)
    {
        Session* s = LoginReqSessionMng::GetInstance().FindAndLock(uuid);
        LogInfoA("LRDBG find uuid(%llu,%llu) s=%p size=%d", (unsigned long long)uuid.GetServerId(), (unsigned long long)uuid.GetUserId(), (void*)s, LoginReqSessionMng::GetInstance().GetSize());
        return s;
    }
    Session* LoginReq_FindAndLock_unused(ncUuid uuid)
    {"""
c = c[:i] + new2 + c[i + len(old2):]

# ensure Log.h is included
if '#include "../util/Log.h"' not in c:
    c = c.replace('#include "Registries.h"', '#include "Registries.h"\n#include "../util/Log.h"', 1)

open(p, "w", encoding="utf-8").write(c)
print("patched ok")
