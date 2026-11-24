// ============================================================================
// Hash.h — striped-lock hash container used by SessionMng / LoginReqSessionMng
// / Directory / ChannelMng (REPORT_chatlogic.md §2.2 and §12).
//
// Template signature is the PDB's:
//   Hash<T, K, H1, BUCKETS, LOCKMODE, USEKEY2, KEY2TYPE>
//   SessionMng         : Hash<SessionWrapper, ncUuid, 1666727, 12000, 0, 0, const wchar_t*>
//   LoginReqSessionMng : Hash<SessionWrapper, ncUuid, 1666727, 12000, 0, 0, const wchar_t*>
//   Directory          : Hash<DirEntry,      ncUuid,  4369061, 12000, 0, 0, const wchar_t*>
//   ChannelMng         : Hash<Channel, unsigned int, 1666727, 12000, 0, 1, const wchar_t*>
//
// FindAndLock / AddAndLock return a T* WITH THE BUCKET LOCK(S) HELD.  The
// caller must pair every successful call with Unlock(key) (or Unlock2(key2)).
// Lock ownership is tracked per-thread as a LIFO group so that Unlock(key)
// works even when the lookup was by the secondary key (channel name) — the
// original has the same contract (ChannelMng::FindAndLock(name) is followed by
// ChannelMng::Unlock(channelId), see disasm:L40176 / disasm:L7249).
// ============================================================================
#pragma once
#include "ChatSupport.h"
#include "../util/PacketPrimitives.h"
#include "../util/Log.h"

namespace chathashdetail
{
    template <class K> struct HashValueOf
    {
        static uint64_t Get(const K& k) { return (uint64_t)k; }
    };
    template <> struct HashValueOf<ncUuid>
    {
        static uint64_t Get(const ncUuid& k)
        {
            return k.GetServerId() ^ (k.GetUserId() * 1099511628211ull);
        }
    };

    struct HeldLock
    {
        const void* owner;
        ChatCriticalSection* cs;
        uint64_t group;
        int array;   // 1 = primary stripe, 2 = secondary stripe
    };

    inline std::vector<HeldLock>& tlsHeldLocks()
    {
        static thread_local std::vector<HeldLock> s;
        return s;
    }
}

template <class T, class K, uint32_t H1, size_t BUCKETS, int LOCKMODE, int USEKEY2, class KEY2TYPE>
class Hash
{
public:
    static constexpr size_t NUM_LOCKS = 256;

    using value_type = T;
    using key_type   = K;
    using key2_type  = KEY2TYPE;

    Hash() = default;
    ~Hash() = default;
    Hash(const Hash&) = delete;
    Hash& operator=(const Hash&) = delete;

    // ---- lookup ---------------------------------------------------------
    T* FindAndLock(const K& key)
    {
        const size_t b = bucket(key);
        ChatCriticalSection& cs = m_locks1[b % NUM_LOCKS];
        enter(&cs, 1);
        for (auto& item : m_buckets[b])
        {
            if (item.GetKey() == key) return &item;
        }
        releaseGroup();     // not found: drop the lock we just took
        return nullptr;
    }

    // Secondary-key lookup (only meaningful for ChannelMng, USEKEY2 == 1)
    T* FindAndLock2(const KEY2TYPE& key2)
    {
        const wchar_t* p = key2Text(key2);
        ChatCriticalSection& cs2 = m_locks2[stringStripe(p)];
        enter(&cs2, 2);
        lockAllPrimary();
        if (p)
        {
            for (auto& bucket : m_buckets)
                for (auto& item : bucket)
                {
                    const wchar_t* q = item.GetKey2();
                    if (q && wcscmp(q, p) == 0) return &item;
                }
        }
        releaseGroup();
        return nullptr;
    }

    T* FindAndLock(const KEY2TYPE& key2) { return FindAndLock2(key2); }

    // ---- insertion ------------------------------------------------------
    T* AddAndLock(const K& key, bool* added = nullptr)
    {
        const size_t b = bucket(key);
        lockAllSecondaryIfNeeded();
        ChatCriticalSection& cs1 = m_locks1[b % NUM_LOCKS];
        enter(&cs1, 1);
        for (auto& item : m_buckets[b])
        {
            if (item.GetKey() == key) { if (added) *added = false; return &item; }
        }
        m_buckets[b].emplace_back();
        T& obj = m_buckets[b].back();
        obj.SetKey(key);
        ++m_size;
        if (added) *added = true;
        return &obj;
    }

    T* AddAndLock(const K& key, const KEY2TYPE& key2, bool* added = nullptr)
    {
        const wchar_t* p = key2Text(key2);
        const size_t b = bucket(key);
        // Consistent lock order: secondary stripe first, then all primaries
        // (needed so a secondary lookup can safely scan every bucket).
        ChatCriticalSection& cs2 = m_locks2[stringStripe(p)];
        enter(&cs2, 2);
        lockAllPrimary();
        for (auto& bucket : m_buckets)
            for (auto& item : bucket)
            {
                if (item.GetKey() == key) { if (added) *added = false; return &item; }
                if constexpr (USEKEY2 == 1)
                {
                    const wchar_t* q = item.GetKey2();
                    if (p && q && wcscmp(q, p) == 0) { if (added) *added = false; return nullptr; }
                }
            }
        m_buckets[b].emplace_back();
        T& obj = m_buckets[b].back();
        obj.SetKey(key);
        if constexpr (USEKEY2 == 1) obj.SetKey2(key2);
        ++m_size;
        if (added) *added = true;
        return &obj;
    }

    // Hash::AddAndLock2(key2, CreateChannelId, added) — used by
    // ChannelMng::AddAndLock(name,isPublic,...) at disasm:L46523.
    T* AddAndLock2(const KEY2TYPE& key2, uint32_t (*keyGen)(), bool* added = nullptr)
    {
        const K key = (K)keyGen();
        return AddAndLock(key, key2, added);
    }

    // ---- removal --------------------------------------------------------
    bool Remove(const K& key)
    {
        lockAllSecondaryIfNeeded();
        lockAllPrimary();
        const size_t b = bucket(key);
        for (auto it = m_buckets[b].begin(); it != m_buckets[b].end(); ++it)
        {
            if (it->GetKey() == key) { m_buckets[b].erase(it); --m_size; releaseGroup(); return true; }
        }
        releaseGroup();
        return false;
    }

    // ---- unlock ---------------------------------------------------------
    void Unlock(const K&)    { releaseGroup(); }
    void Unlock2(const KEY2TYPE&) { releaseGroup(); }

    // ---- introspection (LogState: ChannelMng(0,k1:...,k2:...)) ----------
    int GetHashLockCount()  const { return (int)m_locks1Held.load(); }
    int GetHashLockCount2() const { return (int)m_locks2Held.load(); }
    int GetSize()           const { return (int)m_size.load(); }
    static uint32_t GetLockCount() { return (uint32_t)s_totalLocks.load(); }

private:
    static uint64_t rawKey(const K& key) { return chathashdetail::HashValueOf<K>::Get(key); }
    static size_t bucket(const K& key)
    {
        return (size_t)((rawKey(key) * (uint64_t)H1) % (uint64_t)BUCKETS);
    }
    static const wchar_t* key2Text(const KEY2TYPE& k2) { return (const wchar_t*)k2; }
    static size_t stringStripe(const wchar_t* p)
    {
        if (!p) return 0;
        uint64_t h = 1469598103934665603ull;
        for (; *p; ++p) { h ^= (uint64_t)(uint16_t)*p; h *= 1099511628211ull; }
        return (size_t)(h % NUM_LOCKS);
    }

    void enter(ChatCriticalSection* cs, int which)
    {
        // One logical operation = one group: reuse the current group while the
        // same Hash instance is on top of this thread's stack, so releaseGroup()
        // releases exactly the locks taken by the enclosing Find/Add/Remove.
        auto& v = chathashdetail::tlsHeldLocks();
        const uint64_t g = (!v.empty() && v.back().owner == (const void*)this)
                               ? v.back().group
                               : ++s_groupCounter;
        cs->Enter();
        v.push_back(chathashdetail::HeldLock{ this, cs, g, which });
        ++s_totalLocks;
        if (which == 1) ++m_locks1Held; else ++m_locks2Held;
    }
    void lockAllPrimary()
    {
        for (size_t i = 0; i < NUM_LOCKS; ++i) enter(&m_locks1[i], 1);
    }
    void lockAllSecondaryIfNeeded()
    {
        if constexpr (USEKEY2 == 1)
            for (size_t i = 0; i < NUM_LOCKS; ++i) enter(&m_locks2[i], 2);
    }
    void releaseGroup()
    {
        auto& v = chathashdetail::tlsHeldLocks();
        if (v.empty() || v.back().owner != (const void*)this) return;
        const uint64_t g = v.back().group;
        while (!v.empty() && v.back().owner == (const void*)this && v.back().group == g)
        {
            chathashdetail::HeldLock h = v.back();
            v.pop_back();
            h.cs->Leave();
            --s_totalLocks;
            if (h.array == 1) --m_locks1Held; else --m_locks2Held;
        }
    }

    std::array<ChatCriticalSection, NUM_LOCKS> m_locks1;
    std::array<ChatCriticalSection, NUM_LOCKS> m_locks2;
    std::array<std::list<T>, BUCKETS>      m_buckets;
    std::atomic<long>                       m_size{ 0 };
    std::atomic<long>                       m_locks1Held{ 0 };
    std::atomic<long>                       m_locks2Held{ 0 };

    static std::atomic<uint64_t> s_groupCounter;
    static std::atomic<uint32_t> s_totalLocks;
};

template <class T, class K, uint32_t H1, size_t BUCKETS, int LOCKMODE, int USEKEY2, class KEY2TYPE>
std::atomic<uint64_t> Hash<T, K, H1, BUCKETS, LOCKMODE, USEKEY2, KEY2TYPE>::s_groupCounter{ 0 };

template <class T, class K, uint32_t H1, size_t BUCKETS, int LOCKMODE, int USEKEY2, class KEY2TYPE>
std::atomic<uint32_t> Hash<T, K, H1, BUCKETS, LOCKMODE, USEKEY2, KEY2TYPE>::s_totalLocks{ 0 };
