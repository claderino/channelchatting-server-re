p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\chat\Hash.h"
c = open(p, encoding="utf-8").read()
old = """        for (auto& item : m_buckets[b])
        {
            if (item.GetKey() == key) return &item;
        }
        releaseGroup();     // not found: drop the lock we just took
        return nullptr;"""
new = """        for (auto& item : m_buckets[b])
        {
            if (item.GetKey() == key) return &item;
        }
#ifdef LRDBG_HASH
        {
            ncUuid want = key;
            for (auto& item : m_buckets[b])
            {
                ncUuid g = item.GetKey();
                LogInfoA("HASHDBG bucket=%zu want=(%llu,%llu) item=(%llu,%llu)", b, (unsigned long long)want.GetServerId(), (unsigned long long)want.GetUserId(), (unsigned long long)g.GetServerId(), (unsigned long long)g.GetUserId());
            }
        }
#endif
        releaseGroup();     // not found: drop the lock we just took
        return nullptr;"""
assert old in c
c = c.replace(old, new, 1)
if '#include "../util/Log.h"' not in c:
    c = c.replace('#include "../util/PacketPrimitives.h"', '#include "../util/PacketPrimitives.h"\n#include "../util/Log.h"', 1)
open(p, "w", encoding="utf-8").write(c)
print("ok")
