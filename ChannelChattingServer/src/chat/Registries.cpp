// ============================================================================
// Registries.cpp — UserCache / SessionMng / LoginReqSessionMng / Directory /
// ChannelMng.  Semantics from REPORT_chatlogic.md §2.2, §6, §12 and the
// symbolized disassembly (rvas noted inline).
// ============================================================================
#include "Registries.h"
#include "../util/Log.h"
#include <chrono>
#include <atomic>

// ---------------------------------------------------------------------------
// local helpers
// ---------------------------------------------------------------------------
namespace
{
    std::atomic<uint32_t> g_userCacheLocks{ 0 };
    std::atomic<uint32_t> g_sessionLocks{ 0 };
    std::atomic<uint32_t> g_loginLocks{ 0 };
    std::atomic<uint32_t> g_directoryLocks{ 0 };
    std::atomic<uint32_t> g_channelMngLocks{ 0 };   // nLockChannelMng (original)

    thread_local std::vector<UserCache*> t_userLocks;

    unsigned long DomainTickCount()
    {
        using namespace std::chrono;
        return (unsigned long)duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
    }
}

// ===========================================================================
// UserCache (rvas 0x07480 .. 0x07c80, 0x18580)
// ===========================================================================
UserCache::UserCache() = default;
UserCache::~UserCache() = default;

UserCache& UserCache::GetInstance()
{
    static UserCache instance;
    return instance;
}

User* UserCache::findAndLockLocked(ncUuid uuid)
{
    auto it = userMap.find(uuid);
    if (it == userMap.end() || !it->second) return nullptr;
    ++g_userCacheLocks;
    t_userLocks.push_back(this);
    return it->second;
}

User* UserCache::AddAndLock(ncUuid uuid, const wchar_t* chatName, bool* added)
{
    cs.Enter();   // held on return per the AndLock contract; Unlock() leaves it
    if (User* u = findAndLockLocked(uuid)) { if (added) *added = false; return u; }
    User* u = new User();
    u->SetKey(uuid);
    u->SetKey2(chatName ? chatName : L"");
    userMap[uuid] = u;
    if (chatName) userNameMap[chatName] = uuid;
    ++g_userCacheLocks;
    t_userLocks.push_back(this);
    if (added) *added = true;
    return u;
}

User* UserCache::FindAndLock(ncUuid uuid)
{
    cs.Enter();   // held on return per the AndLock contract
    return findAndLockLocked(uuid);
}

User* UserCache::FindAndLock(const wchar_t* chatName)
{
    if (!chatName) return nullptr;
    cs.Enter();   // held on return per the AndLock contract
    auto it = userNameMap.find(chatName);
    if (it == userNameMap.end()) { cs.Leave(); return nullptr; }
    return findAndLockLocked(it->second);
}

User* UserCache::GetUser(ncUuid uuid)
{
    ChatScopeLock lk(cs);
    auto it = userMap.find(uuid);
    return it == userMap.end() ? nullptr : it->second;
}

ncUuid UserCache::GetUserId(const wchar_t* chatName)
{
    if (!chatName) return ncUuid();
    ChatScopeLock lk(cs);
    auto it = userNameMap.find(chatName);
    return it == userNameMap.end() ? ncUuid() : it->second;
}

void UserCache::Unlock(ncUuid)
{
    if (t_userLocks.empty() || t_userLocks.back() != this) return;
    t_userLocks.pop_back();
    --g_userCacheLocks;
    cs.Leave();
}

void UserCache::removeUserLocked(ncUuid uuid)
{
    auto it = userMap.find(uuid);
    if (it == userMap.end()) return;
    User* u = it->second;
    if (u)
    {
        userNameMap.erase(u->chatName);
        delete u;
    }
    userMap.erase(it);
}

void UserCache::Remove(ncUuid uuid)
{
    ChatScopeLock lk(cs);
    removeUserLocked(uuid);
}

void UserCache::RemoveUser(ncUuid uuid) { Remove(uuid); }

void UserCache::RemoveUserId(const wchar_t* chatName)
{
    if (!chatName) return;
    ChatScopeLock lk(cs);
    auto it = userNameMap.find(chatName);
    if (it != userNameMap.end()) removeUserLocked(it->second);
}

int UserCache::GetSize() const
{
    ChatScopeLock lk(const_cast<ChatCriticalSection&>(cs));
    return (int)userMap.size();
}

uint32_t UserCache::GetLockCount() { return g_userCacheLocks.load(); }

// ===========================================================================
// SessionMng (rvas 0x03660, 0x07140, 0x103960, 0x103b10)
// ===========================================================================
SessionMng::SessionMng() : nSessionObject(0) {}
SessionMng::~SessionMng() = default;

SessionMng& SessionMng::GetInstance()
{
    static SessionMng instance;
    return instance;
}

Session* SessionMng::FindAndLock(const ncUuid& uuid)
{
    SessionWrapper* w = hash.FindAndLock(uuid);
    if (!w) return nullptr;
    ++g_sessionLocks;
    return w->session;
}

bool SessionMng::FindFromUuid(const ncUuid& uuid, ScopeSession& scope)
{
    Session* s = FindAndLock(uuid);
    if (!s) return false;
    scope.SetSession(s);
    Unlock(uuid);
    return true;
}

bool SessionMng::Add(Session* session)
{
    if (!session) return false;
    bool added = false;
    SessionWrapper* w = hash.AddAndLock(session->uuid, &added);
    if (!w || !added) { if (w) hash.Unlock(session->uuid); return false; }
    w->session = session;
    hash.Unlock(session->uuid);
    ++nSessionObject;
    return true;
}

bool SessionMng::Remove(Session* session)
{
    if (!session) return false;
    bool ok = hash.Remove(session->uuid);
    if (ok && nSessionObject > 0) --nSessionObject;
    return ok;
}

void SessionMng::Unlock(const ncUuid& uuid)
{
    hash.Unlock(uuid);
    if (g_sessionLocks > 0) --g_sessionLocks;
}

int SessionMng::GetSize() const { return hash.GetSize(); }
int SessionMng::GetHashLockCount() const { return hash.GetHashLockCount(); }
uint32_t SessionMng::GetLockCount() { return g_sessionLocks.load(); }
void SessionMng::IncreaseSessionObjectCount() { ++nSessionObject; }
void SessionMng::DecreaseSessionObjectCount() { if (nSessionObject > 0) --nSessionObject; }
int SessionMng::GetSessionObjectCount() const { return nSessionObject; }

// ===========================================================================
// LoginReqSessionMng (rvas 0x03710, 0x03780, 0x037d0, 0x282e0)
// ===========================================================================
LoginReqSessionMng::LoginReqSessionMng() = default;
LoginReqSessionMng::~LoginReqSessionMng() = default;

LoginReqSessionMng& LoginReqSessionMng::GetInstance()
{
    static LoginReqSessionMng instance;
    return instance;
}

Session* LoginReqSessionMng::FindAndLock(ncUuid uuid)
{
    SessionWrapper* w = hash.FindAndLock(uuid);
    if (!w)
    {
        return nullptr;
    }
    ++g_loginLocks;
    return w->session;
}

bool LoginReqSessionMng::AddAndLock(ncUuid uuid, Session* session, bool* added)
{
    bool wasAdded = false;
    SessionWrapper* w = hash.AddAndLock(uuid, &wasAdded);
    if (!w) { if (added) *added = false; return false; }
    w->session = session;
    ++g_loginLocks;
    if (added) *added = wasAdded;
    return true;
}

bool LoginReqSessionMng::Remove(ncUuid uuid, int)
{
    return hash.Remove(uuid);
}

void LoginReqSessionMng::Unlock(ncUuid uuid)
{
    hash.Unlock(uuid);
    if (g_loginLocks > 0) --g_loginLocks;
}

int LoginReqSessionMng::GetSize() const { return hash.GetSize(); }
int LoginReqSessionMng::GetHashLockCount() const { return hash.GetHashLockCount(); }
uint32_t LoginReqSessionMng::GetLockCount() { return g_loginLocks.load(); }

// ===========================================================================
// Directory (rvas 0x07240, 0x103f80, 0x104030, 0x301a0, 0x30260)
// ===========================================================================
Directory::Directory() = default;
Directory::~Directory() = default;

Directory& Directory::GetInstance()
{
    static Directory instance;
    return instance;
}

DirEntry* Directory::FindAndLock(ncUuid uuid)
{
    DirEntry* e = hash.FindAndLock(uuid);
    if (e) ++g_directoryLocks;
    return e;
}

DirEntry* Directory::AddAndLock(ncUuid uuid, bool* added)
{
    bool wasAdded = false;
    DirEntry* e = hash.AddAndLock(uuid, &wasAdded);
    if (added) *added = wasAdded;
    if (e) ++g_directoryLocks;
    return e;
}

void Directory::Unlock(ncUuid uuid)
{
    hash.Unlock(uuid);
    if (g_directoryLocks > 0) --g_directoryLocks;
}

void Directory::Remove(ncUuid uuid) { hash.Remove(uuid); }

bool Directory::SetOnline(ncUuid uuid, DirOnline online)
{
    if (uuid.IsZero()) return false;
    bool added = false;
    DirEntry* e = AddAndLock(uuid, &added);
    if (!e) return false;
    e->online = online;
    e->accessTime = DomainTickCount();
    Unlock(uuid);
    return true;
}

void Directory::RemoveEntry(ncUuid uuid) { Remove(uuid); }

int Directory::GetSize() const { return hash.GetSize(); }
int Directory::GetHashLockCount() const { return hash.GetHashLockCount(); }
uint32_t Directory::GetLockCount() { return g_directoryLocks.load(); }

// ===========================================================================
// ChannelMng (rvas 0x08020 .. 0x1029a0)
// ===========================================================================
uint32_t ChannelMng::seq = 0;

ChannelMng::ChannelMng()
    : channelCreated(0), channelDestroyed(0), channelChatting(0),
      channelBroadcast(true)   // disasm:L23576 sets byte[+0xD4] = 1
{
}

ChannelMng::~ChannelMng() = default;

ChannelMng& ChannelMng::GetInstance()
{
    static ChannelMng instance;
    return instance;
}

unsigned int ChannelMng::CreateChannelId()
{
    // disasm:L46615: lock xadd seq,1 ; inc ; bts eax,31
    const unsigned int next = ++seq;
    return next | 0x80000000u;
}

Channel* ChannelMng::FindAndLock(unsigned int channelId)
{
    Channel* c = hash.FindAndLock(channelId);
    if (c) ++g_channelMngLocks;
    return c;
}

Channel* ChannelMng::FindAndLock(const wchar_t* name)
{
    if (!name) return nullptr;
    Channel* c = hash.FindAndLock2(name);
    if (c) ++g_channelMngLocks;
    return c;
}

void ChannelMng::Unlock(unsigned int channelId)
{
    (void)channelId;
    hash.Unlock(channelId);
    if (g_channelMngLocks > 0) --g_channelMngLocks;
}

namespace
{
    void InitNewChannel(Channel* c, unsigned int id, const wchar_t* name, ChannelMng* mgr)
    {
        if (!c) return;
        c->SetKey(id);
        c->SetKey2(name ? name : L"");
        c->race = 0xFFFF;
        c->maxMember = 256;
        c->broadcast = mgr->GetChannelBroadcast();
    }
}

Channel* ChannelMng::AddAndLock(const wchar_t* name, unsigned char isPublic, bool* added)
{
    if (!name || !added) return nullptr;
    bool wasAdded = false;
    Channel* c = hash.AddAndLock2(name, &ChannelMng::CreateChannelId, &wasAdded);
    *added = wasAdded;
    if (!c) return nullptr;
    if (wasAdded)
    {
        InitNewChannel(c, c->channelId, name, this);
        IncrementChannelCreated();
        if (isPublic != 0)
        {
            ChatScopeLock lk(csSuffixTree);
            suffxTree.Add(name, (int)c->channelId);
        }
    }
    ++g_channelMngLocks;
    return c;
}

Channel* ChannelMng::AddAndLock(unsigned int channelId, const wchar_t* name, bool* added)
{
    bool wasAdded = false;
    Channel* c = hash.AddAndLock(channelId, name ? name : L"", &wasAdded);
    if (added) *added = wasAdded;
    if (!c) return nullptr;
    if (wasAdded)
    {
        InitNewChannel(c, channelId, name, this);
        IncrementChannelCreated();
        ChatScopeLock lk(csSuffixTree);
        if (name) suffxTree.Add(name, (int)channelId);
    }
    ++g_channelMngLocks;
    return c;
}

Channel* ChannelMng::AddAndLock2(const wchar_t* name, bool* added)
{
    if (!name || !added) return nullptr;
    bool wasAdded = false;
    Channel* c = hash.AddAndLock2(name, &ChannelMng::CreateChannelId, &wasAdded);
    *added = wasAdded;
    if (!c) return nullptr;
    if (wasAdded)
    {
        InitNewChannel(c, c->channelId, name, this);
        IncrementChannelCreated();
        c->broadcast = GetChannelBroadcast();          // disasm:L46587
        ChatScopeLock lk(csOpenChannelSuffixTree);
        openChannelSuffixTree.Add(name, (int)c->channelId);
    }
    ++g_channelMngLocks;
    return c;
}

bool ChannelMng::Remove(unsigned int channelId)
{
    // Snapshot the name while the channel is locked, then drop the lock before
    // calling hash.Remove (which takes the full striped-lock set).
    wchar_t name[65] = {};
    Channel* c = hash.FindAndLock(channelId);
    if (c) { CopyString(name, c->channelName); hash.Unlock(channelId); }
    {
        ChatScopeLock lk(csSuffixTree);
        suffxTree.Remove(name, (int)channelId);
    }
    {
        ChatScopeLock lk(csOpenChannelSuffixTree);
        openChannelSuffixTree.Remove(name, (int)channelId);
    }
    return hash.Remove(channelId);
}

void ChannelMng::IncrementChannelCreated()   { ++channelCreated; }
void ChannelMng::IncrementChannelDestroyed() { ++channelDestroyed; }
void ChannelMng::IncrementChatting()         { ++channelChatting; }
unsigned int ChannelMng::GetChannelCreated() const   { return channelCreated; }
unsigned int ChannelMng::GetChannelDestroyed() const { return channelDestroyed; }
unsigned int ChannelMng::GetChannelChatting() const  { return channelChatting; }

void ChannelMng::SetChannelBroadcast(bool enable)
{
    ChatScopeLock lk(csBroadcast);
    channelBroadcast = enable;
}

bool ChannelMng::GetChannelBroadcast() const
{
    return channelBroadcast;
}

void ChannelMng::SetChannelPublic(unsigned int channelId, const wchar_t* name, int isPublic)
{
    // disasm:L292508 — updates the (public) suffxTree under csSuffixTree.
    (void)channelId;
    if (!name) return;
    ChatScopeLock lk(csSuffixTree);
    if (isPublic) suffxTree.Add(name, (int)channelId);
    else          suffxTree.Remove(name, (int)channelId);
}

bool ChannelMng::Search(const wchar_t* pattern, Array<unsigned int, unsigned int, 1, 0>& out)
{
    if (!pattern) return false;
    ChatScopeLock lk(csSuffixTree);
    SuffixTree* node = suffxTree.Find(pattern);
    if (!node) return false;
    out.Merge(node->index);
    return true;
}

void ChannelMng::GetOpenChannelList(Array<unsigned int, unsigned int, 1, 0>& out)
{
    ChatScopeLock lk(csOpenChannelSuffixTree);
    SuffixTree* head = openChannelSuffixTree.next;
    if (head) out.Merge(head->index);
}

int ChannelMng::GetSize() const { return hash.GetSize(); }
int ChannelMng::GetHashLockCount() const  { return hash.GetHashLockCount(); }
int ChannelMng::GetHashLockCount2() const { return hash.GetHashLockCount2(); }
uint32_t ChannelMng::GetLockCount() { return g_channelMngLocks.load(); }
