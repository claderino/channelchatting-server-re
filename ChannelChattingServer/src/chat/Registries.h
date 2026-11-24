// ============================================================================
// Registries.h — real declarations for the five domain registries.
// Original layouts / rvas: Domain.h (PDB-generated) and REPORT_chatlogic.md
// §2.2 / §12.  Behaviour is implemented in Registries.cpp.
// ============================================================================
#pragma once
#include "Domain.h"
#include "Hash.h"

// ---------------------------------------------------------------------------
// UserCache — sizeof=0x70 in the original: two std::maps + one ChatCriticalSection
// ---------------------------------------------------------------------------
class UserCache
{
public:
    std::map<ncUuid, User*>        userMap;      // +0x0000
    std::map<std::wstring, ncUuid> userNameMap;  // +0x0020
    ChatCriticalSection                cs;           // +0x0040

    UserCache();
    ~UserCache();

    static UserCache& GetInstance();

    User*  AddAndLock(ncUuid uuid, const wchar_t* chatName, bool* added);
    User*  FindAndLock(ncUuid uuid);
    User*  FindAndLock(const wchar_t* chatName);
    User*  GetUser(ncUuid uuid);
    ncUuid GetUserId(const wchar_t* chatName);
    void   Unlock(ncUuid uuid);
    void   Remove(ncUuid uuid);
    void   RemoveUser(ncUuid uuid);
    void   RemoveUserId(const wchar_t* chatName);
    int    GetSize() const;
    static uint32_t GetLockCount();

private:
    User* findAndLockLocked(ncUuid uuid);   // cs already held
    void  removeUserLocked(ncUuid uuid);    // cs already held
};

// ---------------------------------------------------------------------------
// SessionMng — Hash keyed by uuid, plus a live-session object counter
// ---------------------------------------------------------------------------
class SessionMng
{
public:
    Hash<SessionWrapper, ncUuid, 1666727, 12000, 0, 0, const wchar_t*> hash; // +0x0000
    long nSessionObject;                                                     // +0x0068

    SessionMng();
    ~SessionMng();

    static SessionMng& GetInstance();

    Session* FindAndLock(const ncUuid& uuid);
    bool     FindFromUuid(const ncUuid& uuid, ScopeSession& scope);
    bool     Add(Session* session);
    bool     Remove(Session* session);
    void     Unlock(const ncUuid& uuid);
    int      GetSize() const;
    int      GetHashLockCount() const;
    static uint32_t GetLockCount();
    void     IncreaseSessionObjectCount();
    void     DecreaseSessionObjectCount();
    int      GetSessionObjectCount() const;
};

// ---------------------------------------------------------------------------
// LoginReqSessionMng — transient sessions waiting for game-server auth
// ---------------------------------------------------------------------------
class LoginReqSessionMng
{
public:
    Hash<SessionWrapper, ncUuid, 1666727, 12000, 0, 0, const wchar_t*> hash; // +0x0000

    LoginReqSessionMng();
    ~LoginReqSessionMng();

    static LoginReqSessionMng& GetInstance();

    Session* FindAndLock(ncUuid uuid);
    bool     AddAndLock(ncUuid uuid, Session* session, bool* added);
    bool     Remove(ncUuid uuid, int code);
    void     Unlock(ncUuid uuid);
    int      GetSize() const;
    int      GetHashLockCount() const;
    static uint32_t GetLockCount();
};

// ---------------------------------------------------------------------------
// Directory — online presence, keyed by uuid
// ---------------------------------------------------------------------------
class Directory
{
public:
    Hash<DirEntry, ncUuid, 4369061, 12000, 0, 0, const wchar_t*> hash; // +0x0000

    Directory();
    ~Directory();

    static Directory& GetInstance();

    bool SetOnline(ncUuid uuid, DirOnline online);
    void RemoveEntry(ncUuid uuid);
    int  GetSize() const;
    int  GetHashLockCount() const;
    static uint32_t GetLockCount();

private:
    DirEntry* AddAndLock(ncUuid uuid, bool* added);
    DirEntry* FindAndLock(ncUuid uuid);
    void      Remove(ncUuid uuid);
    void      Unlock(ncUuid uuid);
};

// ---------------------------------------------------------------------------
// ChannelMng — channel registry, two suffix trees and the counters used by
// LogState().  Hash key = channelId, key2 = channelName.
// ---------------------------------------------------------------------------
class ChannelMng
{
public:
    SuffixTree      suffxTree;                 // +0x0000  (public-name search tree)
    ChatCriticalSection csSuffixTree;              // +0x0030
    Hash<Channel, unsigned int, 1666727, 12000, 0, 1, const wchar_t*> hash; // +0x0060
    uint32_t        channelCreated;            // +0x00c8
    uint32_t        channelDestroyed;          // +0x00cc
    uint32_t        channelChatting;           // +0x00d0
    bool            channelBroadcast;          // +0x00d4
    ChatCriticalSection csBroadcast;               // +0x00d8
    ChatCriticalSection csChannelList;             // +0x0108
    SuffixTree      openChannelSuffixTree;     // +0x0138
    ChatCriticalSection csOpenChannelSuffixTree;   // +0x0168

    ChannelMng();
    ~ChannelMng();

    static ChannelMng& GetInstance();

    Channel* FindAndLock(const wchar_t* name);
    Channel* FindAndLock(unsigned int channelId);
    Channel* AddAndLock(const wchar_t* name, unsigned char isPublic, bool* added);
    Channel* AddAndLock(unsigned int channelId, const wchar_t* name, bool* added);
    Channel* AddAndLock2(const wchar_t* name, bool* added);
    bool     Remove(unsigned int channelId);
    void     Unlock(unsigned int channelId);

    static unsigned int CreateChannelId();
    void     IncrementChannelCreated();
    void     IncrementChannelDestroyed();
    void     IncrementChatting();
    unsigned int GetChannelCreated() const;
    unsigned int GetChannelDestroyed() const;
    unsigned int GetChannelChatting() const;

    void     SetChannelBroadcast(bool enable);
    bool     GetChannelBroadcast() const;
    void     SetChannelPublic(unsigned int channelId, const wchar_t* name, int isPublic);

    bool     Search(const wchar_t* pattern, Array<unsigned int, unsigned int, 1, 0>& out);
    void     GetOpenChannelList(Array<unsigned int, unsigned int, 1, 0>& out);

    int      GetSize() const;
    int      GetHashLockCount() const;
    int      GetHashLockCount2() const;
    static uint32_t GetLockCount();
    static uint32_t seq;                       // channel-id counter
};
