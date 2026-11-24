// ============================================================================
// Domain.cpp — method implementations for the PDB-declared domain types that
// are not registry/container specific (User, UserGameInfo, Channel,
// ChatGuard, ScopeSession, small PODs) plus the AccountServer-limit mirror
// used by ChangeChannelProperty.
// ============================================================================
#include "ChannelOps.h"
#include <atomic>

// ---------------------------------------------------------------------------
// limits (defaults from the startup log: ChannelMax 256 / OpenChannelMax
// 10000 / SpeakerMax 24; AccountServer::StartServiceW overrides them)
// ---------------------------------------------------------------------------
namespace chatdomain
{
    static std::atomic<uint32_t> g_channelMaxUser{ 256 };
    static std::atomic<uint32_t> g_openChannelMaxUser{ 10000 };
    static std::atomic<uint32_t> g_channelMaxSpeaker{ 24 };

    uint32_t ChannelMaxUserLimit()      { return g_channelMaxUser.load(); }
    uint32_t OpenChannelMaxUserLimit()  { return g_openChannelMaxUser.load(); }
    uint32_t ChannelMaxSpeakerLimit()   { return g_channelMaxSpeaker.load(); }
    void SetChannelMaxUserLimit(uint32_t v)     { g_channelMaxUser.store(v); }
    void SetOpenChannelMaxUserLimit(uint32_t v) { g_openChannelMaxUser.store(v); }
    void SetChannelMaxSpeakerLimit(uint32_t v)  { g_channelMaxSpeaker.store(v); }
}

// ---------------------------------------------------------------------------
// UserGameInfo / User  (rvas 0x07250, 0x07280, 0x07360, 0x300e0, 0x07410)
// ---------------------------------------------------------------------------
UserGameInfo::UserGameInfo()
    : chClass(0), chGender(0), chLevel(0), chGuild(0), chIsGMaster(0)
{
    memset(chGDD, 0, sizeof(chGDD));
}

User::User()
    : uuid(), gameID(0), gameServerID(0), flag(0), requestTime(0),
      state(0), clientType(0), dbCharacterID(0), spamTicketMap(nullptr)
{
    chatName[0] = playncName[0] = gameName[0] = L'\0';
}

User::~User() = default;

void User::SetKey(ncUuid key) { uuid = key; }

void User::SetKey2(const wchar_t* name) { CopyString(chatName, name); }

bool User::HasBasicInfo() const { return state == 1; }

// ---------------------------------------------------------------------------
// Channel (rvas 0x2e8c0, 0x07e10, 0x07e70, 0x3a540, 0x07e80, ...)
// ---------------------------------------------------------------------------
Channel::Channel()
    : channelId(0), race(0xFFFF), maxMember(256), flags(0), guildId(0),
      voiceState(0), broadcast(false)
{
    channelName[0] = L'\0';
    password[0] = L'\0';
}

Channel::~Channel() = default;

unsigned int Channel::GetKey() const { return channelId; }
void Channel::SetKey(unsigned int key) { channelId = key; }
bool Channel::IsSameKey(unsigned int key) const { return channelId == key; }

const wchar_t* Channel::GetKey2() const { return channelName; }
bool Channel::IsSameKey2(const wchar_t* key2) const
{
    return key2 && wcscmp(channelName, key2) == 0;
}
void Channel::SetKey2(const wchar_t* key2) { CopyString(channelName, key2); }

void Channel::GetBannedList(Array<UserInfo, ncUuid, 1, 0>* out)
{
    if (!out) return;
    for (int i = 0; i < banned.GetSize(); ++i) out->AddValue(banned[i].m_uuid, banned[i]);
}

void Channel::GetMembers(std::vector<ncUuid>* out)
{
    if (!out) return;
    out->clear();
    out->reserve((size_t)member.GetSize());
    for (int i = 0; i < member.GetSize(); ++i) out->push_back(member[i].uuid);
}

bool Channel::CanDelete() const { return member.GetSize() == 0; }

// ---------------------------------------------------------------------------
// ChatGuard (rvas 0x2e880, 0x28410, 0x28460)
// disasm:L40030: log[(index+1)%10]=now; index=(index+1)%10
// disasm:L40053: return (now - log[(index+1)%10]) <= 1000
// ---------------------------------------------------------------------------
ChatGuard::ChatGuard() : index(0) { memset(chatTimeLog, 0, sizeof(chatTimeLog)); }
ChatGuard::~ChatGuard() = default;

void ChatGuard::Add(uint32_t now)
{
    uint32_t next = (index + 1) % 10;
    chatTimeLog[next] = now;
    index = next;
}

bool ChatGuard::IsChatBusy(uint32_t now)
{
    uint32_t oldest = (index + 1) % 10;
    return (now - chatTimeLog[oldest]) <= 1000u;
}

// ---------------------------------------------------------------------------
// ScopeSession (rvas 0x034f0, 0x070f0, 0x03510, 0x03580, 0x48780)
// ---------------------------------------------------------------------------
ScopeSession::ScopeSession() : m_session(nullptr) {}
ScopeSession::ScopeSession(Session* s) : m_session(s) {}
ScopeSession::~ScopeSession() { Release(); }
Session* ScopeSession::GetSession() const { return m_session; }
void ScopeSession::SetSession(Session* s) { m_session = s; }
void ScopeSession::Release() { m_session = nullptr; }

// ---------------------------------------------------------------------------
// Small PDB PODs
// ---------------------------------------------------------------------------
MemberInfo::MemberInfo() : userId(), authKey(nullptr), mute(0) {}
Job::Job()
    : m_jobId(0), m_msgIndex(0), m_reqUser(), m_channelId(0), m_reqType(0),
      m_reqTime(0), m_transportType(0), m_maxSpeaker(0), m_muteType(0) {}
ChannelChattingArgs::ChannelChattingArgs(unsigned int gameId, unsigned int channelId,
                                         ncUuid uuid, wchar_t* header)
    : m_gameId((int32_t)gameId), m_channelId(channelId), m_uuid(uuid), m_msgHeader(header) {}
ChannelChattingArgs::~ChannelChattingArgs() = default;
