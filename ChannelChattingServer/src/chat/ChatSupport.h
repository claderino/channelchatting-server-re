// ============================================================================
// ChatSupport.h — support primitives needed by the chat domain reconstruction.
//
// The original binary used its own CRITICAL_SECTION wrapper, an "Array<T,Key,
// LOCKMODE,USEKEY2>" container and several small framework types. None of
// those exist in the reconstruction's src/framework skeleton yet, so this
// header supplies minimal, self-contained equivalents INSIDE src/chat (the
// only directory this subagent owns).  See IMPL_chatdomain.md for the note
// about these local forward shims.
// ============================================================================
#pragma once
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <mutex>
#include <list>
#include <memory>
#include <vector>
#include <string>
#include <array>
#include <atomic>
#include <type_traits>
#include <utility>
#include <algorithm>

// ---------------------------------------------------------------------------
// ChatCriticalSection / ChatScopeLock
// ---------------------------------------------------------------------------
class ChatCriticalSection
{
public:
    ChatCriticalSection() = default;
    ChatCriticalSection(const ChatCriticalSection&) = delete;
    ChatCriticalSection& operator=(const ChatCriticalSection&) = delete;

    void Enter() { m_mtx.lock(); }
    void Leave() { m_mtx.unlock(); }

private:
    std::recursive_mutex m_mtx;   // the original wraps CRITICAL_SECTION, which is recursive
};

class ChatScopeLock
{
public:
    explicit ChatScopeLock(ChatCriticalSection* cs) : m_cs(cs) { if (m_cs) m_cs->Enter(); }
    explicit ChatScopeLock(ChatCriticalSection& cs) : m_cs(&cs) { m_cs->Enter(); }
    ~ChatScopeLock() { if (m_cs) m_cs->Leave(); }
    ChatScopeLock(const ChatScopeLock&) = delete;
    ChatScopeLock& operator=(const ChatScopeLock&) = delete;
private:
    ChatCriticalSection* m_cs;
};

// ---------------------------------------------------------------------------
// Bounded wide-string copy (mirrors CopyString<N> in the original)
// ---------------------------------------------------------------------------
template <size_t N>
inline void CopyString(wchar_t (&dst)[N], const wchar_t* src)
{
    if (!src) { dst[0] = L'\0'; return; }
    size_t i = 0;
    for (; i + 1 < N && src[i]; ++i) dst[i] = src[i];
    dst[i] = L'\0';
}

// ---------------------------------------------------------------------------
// Local forward shims for framework types referenced by Domain.h.
// Forward declarations only — when src/framework is included first it supplies
// the real classes; when compiling the chat domain alone these remain opaque.
// ---------------------------------------------------------------------------
class TcpSession;
class PacketParser;

template <class T>
class ChatAutoDestroyWrapper
{
public:
    ChatAutoDestroyWrapper() : m_p(nullptr) {}
    explicit ChatAutoDestroyWrapper(T* p) : m_p(p) {}
    ~ChatAutoDestroyWrapper() { /* ownership stays with the framework session */ }
    T* get() const { return m_p; }
    T* operator->() const { return m_p; }
    T& operator*() const { return *m_p; }
    ChatAutoDestroyWrapper(const ChatAutoDestroyWrapper&) = delete;
    ChatAutoDestroyWrapper& operator=(const ChatAutoDestroyWrapper&) = delete;
private:
    T* m_p;
};

// Original: enum DirOnline : int32_t { DIR_NOT_EXIST=0, DIR_OFFLINE=1, DIR_ONLINE=2 }
enum DirOnline : int32_t
{
    DIR_NOT_EXIST = 0,
    DIR_OFFLINE   = 1,
    DIR_ONLINE    = 2,
};

// Original: enum SuffixTree::<unnamed-tag> (Match() result codes)
enum SuffixTreeMatch : int32_t
{
    ST_SUB          = 0,
    ST_SUPER        = 1,
    ST_LESS         = 2,
    ST_LESS_PREFIX  = 3,
    ST_GREATER      = 4,
    ST_GREATER_PREFIX = 5,
    ST_EQUAL        = 6,
};

// ---------------------------------------------------------------------------
// Array<T, Key, LOCKMODE, USEKEY2> — keyed vector/list used across the domain.
//   LOCKMODE == 1 : container self-locks (ChatScopeLock on each public operation)
//   LOCKMODE == 0 : caller holds an external lock (e.g. Channel via Hash)
// ---------------------------------------------------------------------------
namespace chatdetail
{
    template <class T, class = void> struct has_uuid_member : std::false_type {};
    template <class T> struct has_uuid_member<T, std::void_t<decltype(std::declval<const T&>().uuid)>> : std::true_type {};
    template <class T, class = void> struct has_m_uuid_member : std::false_type {};
    template <class T> struct has_m_uuid_member<T, std::void_t<decltype(std::declval<const T&>().m_uuid)>> : std::true_type {};

    template <class T, class Key, class Enable = void> struct ArrayKey;
    template <class T, class Key> struct ArrayKey<T, Key, std::enable_if_t<std::is_same<std::decay_t<T>, Key>::value>>
    {
        static const Key& Get(const T& v) { return v; }
        static void Set(T& v, const Key& k) { v = k; }
    };
    template <class T, class Key> struct ArrayKey<T, Key, std::enable_if_t<!std::is_same<std::decay_t<T>, Key>::value && has_uuid_member<T>::value>>
    {
        static const Key& Get(const T& v) { return v.uuid; }
        static void Set(T& v, const Key& k) { v.uuid = k; }
    };
    template <class T, class Key> struct ArrayKey<T, Key, std::enable_if_t<!std::is_same<std::decay_t<T>, Key>::value && !has_uuid_member<T>::value && has_m_uuid_member<T>::value>>
    {
        static const Key& Get(const T& v) { return v.m_uuid; }
        static void Set(T& v, const Key& k) { v.m_uuid = k; }
    };
}

template <class T, class Key, int LOCKMODE = 1, int USEKEY2 = 0>
class Array
{
public:
    struct Elem { Key key; T value; };

    Array() : m_items(new std::list<Elem>()) {}
    ~Array() = default;
    Array(const Array&) = delete;
    Array& operator=(const Array&) = delete;

    T* Find(const Key& key)
    {
        if constexpr (LOCKMODE == 1) { ChatScopeLock lk(lockObj()); return findLocked(key); }
        else return findLocked(key);
    }
    const T* Find(const Key& key) const
    {
        if constexpr (LOCKMODE == 1) { ChatScopeLock lk(lockObj()); return findLocked(key); }
        else return findLocked(key);
    }

    // Original signature: T* Add(Key key, bool* added).  Passing nullptr is
    // the common case (the original calls it with r8d == 0 at disasm:L292486).
    T* Add(const Key& key, bool* added = nullptr)
    {
        if constexpr (LOCKMODE == 1) { ChatScopeLock lk(lockObj()); return addLocked(key, T{}, added); }
        else return addLocked(key, T{}, added);
    }
    // Convenience for value-carrying arrays (e.g. ban list UserInfo::chatName)
    T* AddValue(const Key& key, const T& value, bool* added = nullptr)
    {
        if constexpr (LOCKMODE == 1) { ChatScopeLock lk(lockObj()); return addLocked(key, value, added); }
        else return addLocked(key, value, added);
    }

    bool Remove(const Key& key)
    {
        if constexpr (LOCKMODE == 1) { ChatScopeLock lk(lockObj()); return removeLocked(key); }
        else return removeLocked(key);
    }

    void Clear()
    {
        if constexpr (LOCKMODE == 1) { ChatScopeLock lk(lockObj()); m_items->clear(); }
        else m_items->clear();
    }

    int GetSize() const
    {
        if constexpr (LOCKMODE == 1) { ChatScopeLock lk(lockObj()); return (int)m_items->size(); }
        else return (int)m_items->size();
    }

    T& operator[](size_t index)
    {
        if constexpr (LOCKMODE == 1) { ChatScopeLock lk(lockObj()); return std::next(m_items->begin(), (std::ptrdiff_t)index)->value; }
        else return std::next(m_items->begin(), (std::ptrdiff_t)index)->value;
    }
    const T& operator[](size_t index) const
    {
        if constexpr (LOCKMODE == 1) { ChatScopeLock lk(lockObj()); return std::next(m_items->begin(), (std::ptrdiff_t)index)->value; }
        else return std::next(m_items->begin(), (std::ptrdiff_t)index)->value;
    }

    // Used by SuffixTree::CopyIndex and ChannelMng::Search/SearchOpen
    bool Merge(const Array& other)
    {
        if constexpr (LOCKMODE == 1) { ChatScopeLock lk(lockObj()); return mergeLocked(other); }
        else return mergeLocked(other);
    }

    std::vector<Key> Keys() const
    {
        if constexpr (LOCKMODE == 1) { ChatScopeLock lk(lockObj()); return keysLocked(); }
        else return keysLocked();
    }

    // SuffixTree index helpers (Array<unsigned int,unsigned int,1,0>)
    void AddIndex(int idx) { (void)Add((Key)idx, nullptr); }
    void RemoveIndex(int idx) { (void)Remove((Key)idx); }

    ChatCriticalSection& lockObj() const { if (!m_cs) m_cs = new ChatCriticalSection(); return *m_cs; }
private:
    static const Key& keyOf(const T& v) { return chatdetail::ArrayKey<T, Key>::Get(v); }

    T* findLocked(const Key& key)
    {
        for (auto& e : *m_items) if (chatdetail::ArrayKey<T, Key>::Get(e.value) == key) return &e.value;
        return nullptr;
    }
    const T* findLocked(const Key& key) const
    {
        for (const auto& e : *m_items) if (chatdetail::ArrayKey<T, Key>::Get(e.value) == key) return &e.value;
        return nullptr;
    }
    T* addLocked(const Key& key, const T& value, bool* added)
    {
        if (T* existing = findLocked(key)) { if (added) *added = false; return existing; }
        T v = value;
        chatdetail::ArrayKey<T, Key>::Set(v, key);   // store the key INTO the value (Find/Get read it from there)
        m_items->push_back(Elem{ key, std::move(v) });
        if (added) *added = true;
        return &m_items->back().value;
    }
    bool removeLocked(const Key& key)
    {
        for (auto it = m_items->begin(); it != m_items->end(); ++it)
        {
            if (chatdetail::ArrayKey<T, Key>::Get(it->value) == key) { m_items->erase(it); return true; }
        }
        return false;
    }
    bool mergeLocked(const Array& other)
    {
        bool any = false;
        for (const auto& e : *other.m_items)
        {
            if (!findLocked(chatdetail::ArrayKey<T, Key>::Get(e.value)))
            {
                m_items->push_back(Elem{ chatdetail::ArrayKey<T, Key>::Get(e.value), e.value });
                any = true;
            }
        }
        return any;
    }
    std::vector<Key> keysLocked() const
    {
        std::vector<Key> out; out.reserve(m_items->size());
        for (const auto& e : *m_items) out.push_back(e.key);
        return out;
    }

    // Heap-allocated so sizeof(Array) == 0x10, matching the original in-memory slot.
    std::unique_ptr<std::list<Elem>> m_items;
    mutable ChatCriticalSection* m_cs = nullptr;  // heap-allocated: keeps sizeof(Array)==0x10 (original slot size)
};
