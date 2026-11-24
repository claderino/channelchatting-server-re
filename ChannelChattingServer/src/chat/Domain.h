// ============================================================================
// Domain.h - domain model of the reconstructed ChannelChattingServer.
//
// GENERATED from the original binary's PDB (analysis/pdb_dump/udts.txt +
// functions.txt). Member names, types and offsets are the ORIGINAL's; the
// trailing // +0xNNNN comments are the original PDB offsets. Method lists
// (with rvas) are copied from the PDB function table so the reconstruction
// can implement exactly the original surface.
//
// Behavioural semantics for these types are in analysis/REPORT_chatlogic.md.
// ============================================================================
#pragma once
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include <list>
#include "../util/PacketPrimitives.h"
// Local shims for ChatCriticalSection / Array / ChatScopeLock / DirOnline and the
// small framework types referenced below.  The original framework skeleton
// does not provide them yet; see IMPL_chatdomain.md.
#include "ChatSupport.h"

class GUILD_CHANNEL_CREATE_REQ;
class GUILD_CHANNEL_JOIN_REQ;
class ChattingPacketParserHandler;
// GUILD_CHANNEL_*_REQ definitions moved here so the container template is complete:

// ----------------------------------------------------------------------------------------------------
// class GUILD_CHANNEL_CREATE_REQ   sizeof=180 (0xb4)
class GUILD_CHANNEL_CREATE_REQ
{
public:
    wchar_t channelName[64];  // +0x0000
    uint8_t                                    isPublic;  // +0x0080
    wchar_t password[16];  // +0x0082
    int32_t                                    maxMember;  // +0x00a4
    int32_t                                    msgId;  // +0x00a8
    int32_t                                    msgType;  // +0x00ac
    uint32_t                                   race;  // +0x00b0
};

// ----------------------------------------------------------------------------------------------------
// class GUILD_CHANNEL_JOIN_REQ   sizeof=168 (0xa8)
class GUILD_CHANNEL_JOIN_REQ
{
public:
    wchar_t channelName[64];  // +0x0000
    wchar_t password[16];  // +0x0080
    int32_t                                    msgId;  // +0x00a0
    int32_t                                    msgType;  // +0x00a4
};


// The PDB flattens this template's two instantiations into separate UDTs later
// in this file; Session's members use the template spelling, so provide it here.
template <class Req>
class GuildChannelRequestContainer
{
public:
    GuildChannelRequestContainer() = default;
    ~GuildChannelRequestContainer() = default;
    void Add(const Req& req)
    {
        ChatScopeLock lk(m_cs);
        m_reqList.push_back(req);
    }
    bool Take(const wchar_t* name, Req& out)
    {
        ChatScopeLock lk(m_cs);
        for (auto it = m_reqList.begin(); it != m_reqList.end(); ++it)
        {
            if (name && it->channelName && wcscmp(it->channelName, name) == 0)
            {
                out = *it;
                m_reqList.erase(it);
                return true;
            }
        }
        return false;
    }
    std::list<Req> m_reqList;
    ChatCriticalSection m_cs;
};

// ----------------------------------------------------------------------------------------------------
// class Session   sizeof=720 (0x2d0)   base:  SessionTemplate<Session> @ +0x0000 (size 80)
class Session
{
public:
    // Stand-ins for the PDB base SessionTemplate<Session> (+0x0000..0x37) plus
    // the original's TcpSession* @ +0x38 and PacketParser wrapper @ +0x40.
    // Explicit padding keeps gameServerID at +0x50 and uuid at +0x58, matching
    // the original layout (and the protocol handler's mirror of this class).
    unsigned char                              _base[0x38];   // SessionTemplate<Session> base
    TcpSession*                                m_handle;      // +0x0038
    ChatAutoDestroyWrapper<PacketParser>       m_parser;      // +0x0040

    uint64_t                                   gameServerID;  // +0x0050
    ncUuid                                     uuid;  // +0x0058
    wchar_t chatName[65];  // +0x0068
    wchar_t playncName[65];  // +0x00ea
    uint32_t                                   gameID;  // +0x016c
    wchar_t gameName[65];  // +0x0170
    int32_t                                    loginMsgIndex;  // +0x01f4
    uint32_t                                   race;  // +0x01f8
    uint32_t                                   chattingAvailable;  // +0x01fc
    uint16_t                                   clientType;  // +0x0200
    unsigned long                              createdTick;  // +0x0204
    uint32_t                                   loginSeq;  // +0x0208
    bool                                       logged;  // +0x020c
    uint16_t                                   seed;  // +0x020e
    long                                       penaltyCount;  // +0x0210
    unsigned long                              countStartTick;  // +0x0214
    long                                       arrivedPacket;  // +0x0218
    uint32_t                                   lastChatTime;  // +0x021c
    uint32_t                                   blockedTime;  // +0x0220
    uint8_t                                    availableCount;  // +0x0224
    unsigned long                              channelLockIndex;  // +0x0228
    Array<unsigned int,unsigned int,1,0>       channel;  // +0x0230
    GuildChannelRequestContainer<GUILD_CHANNEL_CREATE_REQ> m_guildChannelCreateReq;  // +0x0240
    GuildChannelRequestContainer<GUILD_CHANNEL_JOIN_REQ> m_guildChannelJoinReq;  // +0x0288

    // original methods (rva):
    //   0x034b0  [Session] public: bool __cdecl Session::TakeGuildChannelJoinReq(wchar_t const *,class GUILD_CHANNEL_JOIN_REQ &)
    //   0x103c10  [Session] private: virtual __cdecl Session::~Session(void)
    //   0x103f50  [Session] public: virtual void __cdecl Session::Disconnect(void)
    //   0x103ea0  [Session] public: void __cdecl Session::Disconnect(int)
    //   0x48b60  [Session] private: virtual void * __cdecl Session::`scalar deleting destructor'(unsigned int)
    //   0x281e0  [Session] public: void __cdecl Session::AddChannel(unsigned int)
    //   0x03470  [Session] public: bool __cdecl Session::TakeGuildChannelCreateReq(wchar_t const *,class GUILD_CHANNEL_CREATE_REQ &)
    //   0x103ca0  [Session] public: __cdecl Session::Session(class TcpSession *,class PacketParser *)
    //   0x28260  [Session] public: void __cdecl Session::RemoveChannel(unsigned int)
    //   0x28160  [Session] public: int __cdecl Session::GetChannelSize(void)
    //   0x280d0  [Session] public: void __cdecl Session::IsValidTraffic(void)
    //   0x27fc0  [Session] public: void __cdecl Session::AddGuildChannelJoinReq(wchar_t const *,wchar_t const *,int,int)
    //   0x06f80  [Session] public: class TcpSession * __cdecl Session::GetHandle(void)
    //   0x28070  [Session] public: void __cdecl Session::IsLoggedIn(void)
    //   0x07080  [Session] public: void __cdecl Session::ClearChannels(void)
    //   0x2e7a0  [Session] public: void __cdecl Session::AddGuildChannelCreateReq(wchar_t const *,unsigned char,wchar_t const *,int,int,int,unsigned int)
    //   0x06fa0  [Session] public: void __cdecl Session::GetChannels(class std::vector<unsigned int,class std::allocator<unsigned int> > *)

    // --- implemented in Session.cpp ---
    Session(TcpSession* session, PacketParser* parser);
    virtual ~Session();
    virtual void Disconnect();
    void         Disconnect(int cause);
    void*        GetHandle();   // original returns TcpSession*; void* matches the protocol bridge
    void         IsLoggedIn();
    void         IsValidTraffic();
    int          GetChannelSize() const;
    void         AddChannel(unsigned int channelId);
    void         RemoveChannel(unsigned int channelId);
    void         GetChannels(std::vector<unsigned int>* out) const;
    void         ClearChannels();
    void         AddGuildChannelCreateReq(const wchar_t* name, unsigned char isPublic,
                                          const wchar_t* password, int msgId, int msgType,
                                          int race, unsigned int maxMember);
    bool         TakeGuildChannelCreateReq(const wchar_t* name, GUILD_CHANNEL_CREATE_REQ& out);
    void         AddGuildChannelJoinReq(const wchar_t* name, const wchar_t* password,
                                        int msgId, int msgType);
    bool         TakeGuildChannelJoinReq(const wchar_t* name, GUILD_CHANNEL_JOIN_REQ& out);
};

static_assert(offsetof(Session, gameServerID) == 0x50, "Session::gameServerID must be at +0x50 (original layout)");
static_assert(offsetof(Session, uuid) == 0x58, "Session::uuid must be at +0x58 (original layout)");

// ----------------------------------------------------------------------------------------------------
// class SessionTemplate<Session>   sizeof=80 (0x50)   base:  ReferenceCount @ +0x0028 (size 16)
class SessionTemplate_Session
{
public:
    TcpSession*                                m_session;  // +0x0038
    ChatAutoDestroyWrapper<PacketParser>           m_parser;  // +0x0040

    // original methods (rva):
    //   0x0d8c0  [SessionTemplate<Session>] public: static class Session * __cdecl SessionTemplate<class Session>::AllocSession(class TcpSession *,class PacketPool *,c
    //   0x4f870  [SessionTemplate<Session>] public: virtual void __cdecl SessionTemplate<class Session>::Disconnect(void)
    //   0x323d0  [SessionTemplate<Session>] public: class TcpSession * __cdecl SessionTemplate<class Session>::GetSession(void)const
    //   0x48cb0  [SessionTemplate<Session>] protected: virtual __cdecl SessionTemplate<class Session>::~SessionTemplate<class Session>(void)
    //   0x48c30  [SessionTemplate<Session>] protected: __cdecl SessionTemplate<class Session>::SessionTemplate<class Session>(class TcpSession *,class PacketParser *)
    //   0x32390  [SessionTemplate<Session>] public: int __cdecl SessionTemplate<class Session>::ParseData(char *,int)
    //   0x48dc0  [SessionTemplate<Session>] protected: virtual void * __cdecl SessionTemplate<class Session>::`scalar deleting destructor'(unsigned int)
};

// ----------------------------------------------------------------------------------------------------
// class UserGameInfo   sizeof=148 (0x94)
class UserGameInfo
{
public:
    uint32_t                                   chClass;  // +0x0000
    uint8_t                                    chGender;  // +0x0004
    uint32_t                                   chLevel;  // +0x0008
    uint32_t                                   chGuild;  // +0x000c
    uint8_t                                    chIsGMaster;  // +0x0010
    uint8_t chGDD[128];  // +0x0011

    // original methods (rva):
    //   0x07250  [UserGameInfo] public: __cdecl UserGameInfo::UserGameInfo(void)

    UserGameInfo();
};

// ----------------------------------------------------------------------------------------------------
// class UserInfo   sizeof=152 (0x98)
class UserInfo
{
public:
    ncUuid                                     m_uuid;  // +0x0000
    wchar_t m_chatName[65];  // +0x0010
};

// ----------------------------------------------------------------------------------------------------
// class ChannelMember   sizeof=40 (0x28)
class ChannelMember
{
public:
    ncUuid                                     uuid;  // +0x0000
    uint8_t                                    paperingCount;  // +0x0010
    uint32_t                                   lastChatTime;  // +0x0014
    uint32_t                                   blockedTime;  // +0x0018
    uint32_t                                   blockedTimeByGM;  // +0x001c
    uint32_t                                   blockingTimeByGM;  // +0x0020
    uint8_t                                    availableCount;  // +0x0024
};

// ----------------------------------------------------------------------------------------------------
// class ChatGuard   sizeof=44 (0x2c)
class ChatGuard
{
public:
    uint32_t                                   index;  // +0x0000
    uint32_t chatTimeLog[10];  // +0x0004

    // original methods (rva):
    //   0x37460  [ChatGuard] public: __cdecl ChatGuard::~ChatGuard(void)
    //   0x28410  [ChatGuard] public: void __cdecl ChatGuard::Add(unsigned int)
    //   0x2e880  [ChatGuard] public: __cdecl ChatGuard::ChatGuard(void)
    //   0x28460  [ChatGuard] public: bool __cdecl ChatGuard::IsChatBusy(unsigned int)

    ChatGuard();
    ~ChatGuard();
    void Add(uint32_t now);
    bool IsChatBusy(uint32_t now);
};

// ----------------------------------------------------------------------------------------------------
// class Channel   sizeof=296 (0x128)
class Channel
{
public:
    uint32_t                                   channelId;  // +0x0000
    wchar_t channelName[65];  // +0x0004
    uint32_t                                   race;  // +0x0088
    uint16_t                                   maxMember;  // +0x008c
    uint32_t                                   flags;  // +0x0090
    wchar_t password[17];  // +0x0094
    uint32_t                                   guildId;  // +0x00b8
    ncUuid                                     opId;  // +0x00c0
    Array<UserInfo,ncUuid,1,0>                 banned;  // +0x00d0
    Array<ChannelMember,ncUuid,0,1>            member;  // +0x00e0
    ChatGuard                                  chatGuard;  // +0x00f0
    uint32_t                                   voiceState;  // +0x011c
    bool                                       broadcast;  // +0x0120

    // original methods (rva):
    //   0x07e10  [Channel] public: __cdecl Channel::~Channel(void)
    //   0x28520  [Channel] public: void __cdecl Channel::GetBannedList(class Array<class UserInfo,class ncUuid,1,0> *)
    //   0x07e70  [Channel] public: unsigned int __cdecl Channel::GetKey(void)
    //   0x07ec0  [Channel] public: bool __cdecl Channel::CanDelete(void)
    //   0x3a540  [Channel] public: void __cdecl Channel::SetKey(unsigned int)
    //   0x07e80  [Channel] public: bool __cdecl Channel::IsSameKey(unsigned int)
    //   0x284c0  [Channel] public: wchar_t const * __cdecl Channel::GetKey2(void)
    //   0x284d0  [Channel] public: bool __cdecl Channel::IsSameKey2(wchar_t const *)
    //   0x07f00  [Channel] public: void __cdecl Channel::GetMembers(class std::vector<class ncUuid,class std::allocator<class ncUuid> > *)
    //   0x2e8c0  [Channel] public: __cdecl Channel::Channel(void)
    //   0x2e980  [Channel] public: void __cdecl Channel::SetKey2(wchar_t const *)

    // --- implemented in Domain.cpp ---
    Channel();
    ~Channel();
    unsigned int GetKey() const;
    void         SetKey(unsigned int key);
    bool         IsSameKey(unsigned int key) const;
    const wchar_t* GetKey2() const;
    bool         IsSameKey2(const wchar_t* key2) const;
    void         SetKey2(const wchar_t* key2);
    void         GetBannedList(Array<UserInfo, ncUuid, 1, 0>* out);
    void         GetMembers(std::vector<ncUuid>* out);
    bool         CanDelete() const;
};


// ----------------------------------------------------------------------------------------------------
// class User   sizeof=632 (0x278)   (moved here: needs UserGameInfo complete)
class User
{
public:
    ncUuid                                     uuid;  // +0x0000
    wchar_t chatName[65];  // +0x0010
    wchar_t playncName[65];  // +0x0092
    uint32_t                                   gameID;  // +0x0114
    uint64_t                                   gameServerID;  // +0x0118
    UserGameInfo                               gameInfo;  // +0x0120
    wchar_t gameName[65];  // +0x01b4
    uint32_t                                   flag;  // +0x0238
    unsigned long                              requestTime;  // +0x023c
    uint32_t                                   state;  // +0x0240
    uint16_t                                   clientType;  // +0x0244
    uint64_t                                   dbCharacterID;  // +0x0248
    std::map<unsigned __int64,unsigned __int64,std::less<unsigned __int64>,std::allocator<std::pair<unsigned __int64 const ,unsigned __int64> > >* spamTicketMap;  // +0x0250
    Array<ncUuid,ncUuid,1,0>                   waitState;  // +0x0258
    Array<ncUuid,ncUuid,1,0>                   listener;  // +0x0268

    // original methods (rva):
    //   0x300e0  [User] public: void __cdecl User::SetKey(class ncUuid)
    //   0x07410  [User] public: void __cdecl User::SetKey2(wchar_t const *)
    //   0x07d50  [User] public: void * __cdecl User::`scalar deleting destructor'(unsigned int)
    //   0x07280  [User] public: __cdecl User::User(void)
    //   0x07360  [User] public: __cdecl User::~User(void)
    //   0x28840  [User] public: bool __cdecl User::HasBasicInfo(void)

    // --- implemented in Domain.cpp ---
    User();
    ~User();
    void SetKey(ncUuid key);
    void SetKey2(const wchar_t* name);
    bool HasBasicInfo() const;
};

// ----------------------------------------------------------------------------------------------------
// struct MemberInfo   sizeof=32 (0x20)
struct MemberInfo
{
public:
    ncUuid                                     userId;  // +0x0000
    uint8_t*                                   authKey;  // +0x0010
    int32_t                                    mute;  // +0x0018

    // original methods (rva):
    //   0x3ad40  [MemberInfo] public: __cdecl MemberInfo::MemberInfo(void)

    MemberInfo();
};

// ----------------------------------------------------------------------------------------------------
// struct Job   sizeof=48 (0x30)
struct Job
{
public:
    uint32_t                                   m_jobId;  // +0x0000
    int32_t                                    m_msgIndex;  // +0x0004
    ncUuid                                     m_reqUser;  // +0x0008
    uint32_t                                   m_channelId;  // +0x0018
    int32_t                                    m_reqType;  // +0x001c
    unsigned long                              m_reqTime;  // +0x0020
    int32_t                                    m_transportType;  // +0x0024
    uint32_t                                   m_maxSpeaker;  // +0x0028
    int32_t                                    m_muteType;  // +0x002c

    // original methods (rva):
    //   0x3ac30  [Job] public: __cdecl Job::Job(void)

    Job();
};

// ----------------------------------------------------------------------------------------------------
// class ChannelChattingArgs   sizeof=32 (0x20)
class ChannelChattingArgs
{
public:
    int32_t                                    m_gameId;  // +0x0000
    uint32_t                                   m_channelId;  // +0x0004
    ncUuid                                     m_uuid;  // +0x0008
    wchar_t*                                   m_msgHeader;  // +0x0018

    // original methods (rva):
    //   0x4eac0  [ChannelChattingArgs] public: __cdecl ChannelChattingArgs::ChannelChattingArgs(unsigned int,unsigned int,class ncUuid,wchar_t *)
    //   0x4ebf0  [ChannelChattingArgs] public: __cdecl ChannelChattingArgs::~ChannelChattingArgs(void)
    //   0x4ec50  [ChannelChattingArgs] public: void * __cdecl ChannelChattingArgs::`scalar deleting destructor'(unsigned int)

    ChannelChattingArgs(unsigned int gameId, unsigned int channelId, ncUuid uuid, wchar_t* header);
    ~ChannelChattingArgs();
};

// UserCache / SessionMng / LoginReqSessionMng / Directory stubs moved to Registries.h (real implementations).

// ----------------------------------------------------------------------------------------------------
// class DirEntry   sizeof=24 (0x18)
class DirEntry
{
public:
    ncUuid                                     uuid;  // +0x0000
    DirOnline                                  online;  // +0x0010
    unsigned long                              accessTime;  // +0x0014

    // original methods (rva):
    //   0x03650  [DirEntry] public: bool __cdecl DirEntry::CanDelete(void)
    //   0x03640  [DirEntry] public: bool __cdecl DirEntry::IsSameKey2(wchar_t const *)
    //   0x30120  [DirEntry] public: class ncUuid __cdecl DirEntry::GetKey(void)
    //   0x13180  [DirEntry] public: wchar_t * __cdecl DirEntry::GetKey2(void)
    //   0x300e0  [DirEntry] public: void __cdecl DirEntry::SetKey(class ncUuid)
    //   0x30170  [DirEntry] public: bool __cdecl DirEntry::IsSameKey(class ncUuid)
    //   0x300b0  [DirEntry] public: __cdecl DirEntry::DirEntry(void)

    // --- implemented in Session.cpp ---
    DirEntry();
    ncUuid         GetKey() const;
    wchar_t*       GetKey2();
    void           SetKey(ncUuid key);
    bool           IsSameKey(ncUuid key) const;
    bool           IsSameKey2(const wchar_t* key2) const;
    bool           CanDelete() const;
};
// ChannelMng stub moved to Registries.h (real implementation).


// ----------------------------------------------------------------------------------------------------
// AccountServer (sizeof 0xA8, method rvas 0x08120..0xF55B0) is declared in
// ../servers/Servers.h; the PDB method list is preserved in pdb_dump/functions.txt.

// ----------------------------------------------------------------------------------------------------
// class ServerTemplate<AccountServer,Session>   sizeof=136 (0x88)   base:  TcpNodeHandlerServerTemplate<AccountServer,Session> @ +0x0058 (size 40)
class ServerTemplate_AccountServer_Session
{
public:
    unsigned long                              m_timeoutPeriod;  // +0x0080
    int32_t                                    m_timeoutCount;  // +0x0084

    // original methods (rva):
    //   0x0cd30  [ServerTemplate<AccountServer,Session>] public: virtual int __cdecl ServerTemplate<class AccountServer,class Session>::StartServiceW(void)
    //   0x32710  [ServerTemplate<AccountServer,Session>] protected: virtual void __cdecl ServerTemplate<class AccountServer,class Session>::DisconnectSessionHandler(cl
    //   0x0a600  [ServerTemplate<AccountServer,Session>] protected: virtual __cdecl ServerTemplate<class AccountServer,class Session>::~ServerTemplate<class AccountSer
    //   0x0a580  [ServerTemplate<AccountServer,Session>] protected: __cdecl ServerTemplate<class AccountServer,class Session>::ServerTemplate<class AccountServer,class
    //   0x06370  [ServerTemplate<AccountServer,Session>] public: virtual void __cdecl ServerTemplate<class AccountServer,class Session>::KeepAlive(void)
    //   0x0d0c0  [ServerTemplate<AccountServer,Session>] public: virtual void __cdecl ServerTemplate<class AccountServer,class Session>::Connect(int)
    //   0x0a6b0  [ServerTemplate<AccountServer,Session>] protected: virtual void * __cdecl ServerTemplate<class AccountServer,class Session>::`scalar deleting destruct
};

// ----------------------------------------------------------------------------------------------------
// class ScopeSession   sizeof=8 (0x8)
class ScopeSession
{
public:
    Session*                                   m_session;  // +0x0000

    // original methods (rva):
    //   0x28c40  [ScopeSession] public: void * __cdecl ScopeSession::`scalar deleting destructor'(unsigned int)
    //   0x03580  [ScopeSession] public: void __cdecl ScopeSession::Release(void)
    //   0x03510  [ScopeSession] public: __cdecl ScopeSession::~ScopeSession(void)
    //   0x48780  [ScopeSession] public: class Session * __cdecl ScopeSession::GetSession(void)
    //   0x03530  [ScopeSession] public: void __cdecl ScopeSession::SetSession(class Session *)
    //   0x070f0  [ScopeSession] public: __cdecl ScopeSession::ScopeSession(class Session *)
    //   0x034f0  [ScopeSession] public: __cdecl ScopeSession::ScopeSession(void)

    ScopeSession();
    explicit ScopeSession(Session* session);
    ~ScopeSession();
    Session* GetSession() const;
    void     SetSession(Session* session);
    void     Release();
};

// ----------------------------------------------------------------------------------------------------
// class SessionWrapper   sizeof=8 (0x8)
class SessionWrapper
{
public:
    Session*                                   session;  // +0x0000

    // original methods (rva):
    //   0x035c0  [SessionWrapper] public: class ncUuid __cdecl SessionWrapper::GetKey(void)
    //   0x02d50  [SessionWrapper] public: void __cdecl SessionWrapper::SetKey(class ncUuid)
    //   0x13180  [SessionWrapper] public: wchar_t const * __cdecl SessionWrapper::GetKey2(void)
    //   0x03650  [SessionWrapper] public: bool __cdecl SessionWrapper::CanDelete(void)
    //   0x03610  [SessionWrapper] public: bool __cdecl SessionWrapper::IsSameKey(class ncUuid)
    //   0x03640  [SessionWrapper] public: bool __cdecl SessionWrapper::IsSameKey2(wchar_t const *)

    // --- implemented in Session.cpp ---
    ncUuid         GetKey() const;
    const wchar_t* GetKey2() const;
    void           SetKey(ncUuid key);
    bool           IsSameKey(ncUuid key) const;
    bool           IsSameKey2(const wchar_t* key2) const;
    bool           CanDelete() const;
};

// ----------------------------------------------------------------------------------------------------
// class ncUuid   sizeof=16 (0x10)
// DEFINED IN ../util/PacketPrimitives.h (the wire-primitive reconstruction).
// The original PDB lists these methods (implemented inline there):
//   0x06df0 operator!  0x06e20 operator<  0x10850 operator>  0x06e80 operator!=
//   0x10890 operator>=  0x02cb0 operator==  0x06dc0 IsZero
//   0x02cf0 GetHexString(int,wchar_t* const)  0x02ca0 GetUserId
//   0x48780 GetServerId  0x06d90 ctor  0x2f9f0 ctor(u64,u64)
// Keeping a single definition avoids a redefinition against PacketPrimitives.h.

// (not in PDB: Array<unsigned int,unsigned int,1,0>)

// ----------------------------------------------------------------------------------------------------
// class GuildChannelRequestContainer<GUILD_CHANNEL_CREATE_REQ>   sizeof=72 (0x48)
class GuildChannelRequestContainer_GUILD_CHANNEL_CREATE_REQ
{
public:
    std::list<GUILD_CHANNEL_CREATE_REQ,std::allocator<GUILD_CHANNEL_CREATE_REQ> > m_reqList;  // +0x0000
    ChatCriticalSection                            m_cs;  // +0x0018

    // original methods (rva):
    //   0x2eed0  [GuildChannelRequestContainer<GUILD_CHANNEL_CREATE_REQ>] public: void __cdecl GuildChannelRequestContainer<class GUILD_CHANNEL_CREATE_REQ>::Add(class 
    //   0x48bd0  [GuildChannelRequestContainer<GUILD_CHANNEL_CREATE_REQ>] public: __cdecl GuildChannelRequestContainer<class GUILD_CHANNEL_CREATE_REQ>::~GuildChannelRe
    //   0x04e00  [GuildChannelRequestContainer<GUILD_CHANNEL_CREATE_REQ>] public: class std::_List_iterator<class std::_List_val<class GUILD_CHANNEL_CREATE_REQ,class s
    //   0x03ef0  [GuildChannelRequestContainer<GUILD_CHANNEL_CREATE_REQ>] public: bool __cdecl GuildChannelRequestContainer<class GUILD_CHANNEL_CREATE_REQ>::Take(wchar
    //   0x48ba0  [GuildChannelRequestContainer<GUILD_CHANNEL_CREATE_REQ>] public: __cdecl GuildChannelRequestContainer<class GUILD_CHANNEL_CREATE_REQ>::GuildChannelReq
};

// ----------------------------------------------------------------------------------------------------
// class GuildChannelRequestContainer<GUILD_CHANNEL_JOIN_REQ>   sizeof=72 (0x48)
class GuildChannelRequestContainer_GUILD_CHANNEL_JOIN_REQ
{
public:
    std::list<GUILD_CHANNEL_JOIN_REQ,std::allocator<GUILD_CHANNEL_JOIN_REQ> > m_reqList;  // +0x0000
    ChatCriticalSection                            m_cs;  // +0x0018

    // original methods (rva):
    //   0x48bd0  [GuildChannelRequestContainer<GUILD_CHANNEL_JOIN_REQ>] public: __cdecl GuildChannelRequestContainer<class GUILD_CHANNEL_JOIN_REQ>::~GuildChannelReques
    //   0x04e00  [GuildChannelRequestContainer<GUILD_CHANNEL_JOIN_REQ>] public: class std::_List_iterator<class std::_List_val<class GUILD_CHANNEL_JOIN_REQ,class std::
    //   0x48c00  [GuildChannelRequestContainer<GUILD_CHANNEL_JOIN_REQ>] public: __cdecl GuildChannelRequestContainer<class GUILD_CHANNEL_JOIN_REQ>::GuildChannelRequest
    //   0x03ff0  [GuildChannelRequestContainer<GUILD_CHANNEL_JOIN_REQ>] public: bool __cdecl GuildChannelRequestContainer<class GUILD_CHANNEL_JOIN_REQ>::Take(wchar_t c
    //   0x290b0  [GuildChannelRequestContainer<GUILD_CHANNEL_JOIN_REQ>] public: void __cdecl GuildChannelRequestContainer<class GUILD_CHANNEL_JOIN_REQ>::Add(class GUIL
};


// ----------------------------------------------------------------------------------------------------
// class SuffixTree   sizeof=48 (0x30)
class SuffixTree
{
public:
    wchar_t*                                   pattern;  // +0x0000
    Array<unsigned int,unsigned int,1,0>       index;  // +0x0008
    SuffixTree*                                l;  // +0x0018
    SuffixTree*                                r;  // +0x0020
    SuffixTree*                                next;  // +0x0028

    // original methods (rva):
    //   0x10b60  [SuffixTree] public: void __cdecl SuffixTree::AddIndex(int)
    //   0x10e70  [SuffixTree] private: class SuffixTree * __cdecl SuffixTree::Split(class SuffixTree *,int)
    //   0x10fd0  [SuffixTree] private: void __cdecl SuffixTree::AddSingleString(wchar_t const *,int)
    //   0x10d30  [SuffixTree] public: void __cdecl SuffixTree::Remove(wchar_t const *,int)
    //   0x11430  [SuffixTree] private: class SuffixTree * __cdecl SuffixTree::RemoveNode(class SuffixTree *)
    //   0x10ce0  [SuffixTree] public: void __cdecl SuffixTree::Add(wchar_t const *,int)
    //   0x10be0  [SuffixTree] public: class SuffixTree * __cdecl SuffixTree::Find(wchar_t const *)
    //   0x10bb0  [SuffixTree] public: void __cdecl SuffixTree::RemoveIndex(int)
    //   0x11560  [SuffixTree] public: void * __cdecl SuffixTree::`scalar deleting destructor'(unsigned int)
    //   0x10d80  [SuffixTree] private: int __cdecl SuffixTree::Match(wchar_t const *,wchar_t const *,int *)
    //   0x10b30  [SuffixTree] public: void __cdecl SuffixTree::CopyIndex(class SuffixTree *)
    //   0x112c0  [SuffixTree] private: void __cdecl SuffixTree::RemoveSingleString(wchar_t const *,int)
    //   0x180a0  [SuffixTree] public: __cdecl SuffixTree::SuffixTree(void)
    //   0x108d0  [SuffixTree] public: __cdecl SuffixTree::SuffixTree(wchar_t const *)
    //   0x109a0  [SuffixTree] public: __cdecl SuffixTree::~SuffixTree(void)

    // --- implemented in SuffixTree.cpp ---
    SuffixTree();
    explicit SuffixTree(const wchar_t* pattern);
    ~SuffixTree();

    void        Add(const wchar_t* str, int index);
    void        Remove(const wchar_t* str, int index);
    SuffixTree* Find(const wchar_t* pattern);
    void        AddIndex(int index);
    void        RemoveIndex(int index);
    void        CopyIndex(SuffixTree* other);

private:
    int         Match(const wchar_t* a, const wchar_t* b, int* consumed) const;
    SuffixTree* Split(SuffixTree* node, int pos);
    void        AddSingleString(const wchar_t* str, int index);
    void        RemoveSingleString(const wchar_t* str, int index);
    SuffixTree* RemoveNode(SuffixTree* node);
};

// (not in PDB: Hash<SessionWrapper,ncUuid,1666727,12000,0,0,wchar_t const *>)

