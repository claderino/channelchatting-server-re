p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\chat\Registries.cpp"
c = open(p, encoding="utf-8").read()
old = """    SessionWrapper* w = hash.AddAndLock(uuid, &wasAdded);
    if (!w) { if (added) *added = false; return false; }
    w->session = session;
    ++g_loginLocks;"""
new = """    SessionWrapper* w = hash.AddAndLock(uuid, &wasAdded);
    if (!w) { if (added) *added = false; return false; }
    w->session = session;
    { ncUuid k = w->GetKey(); LogInfoA("LRADDBG wrapped key=(%llu,%llu) want=(%llu,%llu) sessuuid=(%llu,%llu)", (unsigned long long)k.GetServerId(), (unsigned long long)k.GetUserId(), (unsigned long long)uuid.GetServerId(), (unsigned long long)uuid.GetUserId(), (unsigned long long)session->uuid.GetServerId(), (unsigned long long)session->uuid.GetUserId()); }
    ++g_loginLocks;"""
assert old in c
c = c.replace(old, new, 1)
if '#include "../util/Log.h"' not in c:
    c = c.replace('#include "Registries.h"', '#include "Registries.h"\n#include "../util/Log.h"', 1)
open(p, "w", encoding="utf-8").write(c)
print("ok")
