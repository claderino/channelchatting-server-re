p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\chat\Hash.h"
c = open(p, encoding="utf-8").read()
old = """#ifdef LRDBG_HASH
        {
            ncUuid want = key;
            for (auto& item : m_buckets[b])
            {
                ncUuid g = item.GetKey();
                LogInfoA("HASHDBG bucket=%zu want=(%llu,%llu) item=(%llu,%llu)", b, (unsigned long long)want.GetServerId(), (unsigned long long)want.GetUserId(), (unsigned long long)g.GetServerId(), (unsigned long long)g.GetUserId());
            }
        }
#endif
        releaseGroup();     // not found: drop the lock we just took"""
new = """        releaseGroup();     // not found: drop the lock we just took"""
assert old in c
c = c.replace(old, new, 1)
open(p, "w", encoding="utf-8").write(c)
print("ok")
