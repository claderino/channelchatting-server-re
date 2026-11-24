// ============================================================================
// Session.cpp — Session, SessionWrapper and DirEntry methods.
// Original rvas are listed in Domain.h.  The session/framework skeleton is
// still under construction in src/framework; the two base-class stand-ins are
// documented in Domain.h (IMPL_chatdomain.md, "local forward shims").
// ============================================================================
#include "Registries.h"
#include <chrono>

namespace
{
    unsigned long SessionTick()
    {
        using namespace std::chrono;
        return (unsigned long)duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
    }
}

// ---------------------------------------------------------------------------
// Session
// ---------------------------------------------------------------------------
Session::Session(TcpSession* session, PacketParser* parser)
    : m_handle(session), m_parser(parser),
      gameServerID(0), uuid(), gameID(0), loginMsgIndex(0), race(0xFFFF),
      chattingAvailable(0), clientType(0), createdTick(SessionTick()),
      loginSeq(0), logged(false), seed(0), penaltyCount(0),
      countStartTick(SessionTick()), arrivedPacket(0), lastChatTime(0),
      blockedTime(0), availableCount(0), channelLockIndex(0)
{
    chatName[0] = playncName[0] = gameName[0] = L'\0';
}

Session::~Session() = default;

void* Session::GetHandle() { return m_handle; }

void Session::Disconnect() { Disconnect(0); }

void Session::Disconnect(int)
{
    // The reconstruction's TcpSession has no Disconnect API yet; dropping the
    // handle is enough to make subsequent GetHandle() prechecks fail.
    m_handle = nullptr;
}

void Session::IsLoggedIn()
{
    createdTick = SessionTick();
}

void Session::IsValidTraffic()
{
    const unsigned long now = SessionTick();
    if (now - countStartTick > 1000ul)
    {
        countStartTick = now;
        arrivedPacket = 0;
    }
    ++arrivedPacket;
    if (arrivedPacket > 200) ++penaltyCount;
}

int Session::GetChannelSize() const { return channel.GetSize(); }

void Session::AddChannel(unsigned int channelId) { (void)channel.Add(channelId); }

void Session::RemoveChannel(unsigned int channelId) { (void)channel.Remove(channelId); }

void Session::GetChannels(std::vector<unsigned int>* out) const
{
    if (!out) return;
    *out = channel.Keys();
}

void Session::ClearChannels() { channel.Clear(); }

void Session::AddGuildChannelCreateReq(const wchar_t* name, unsigned char isPublic,
                                       const wchar_t* password, int msgId, int msgType,
                                       int race, unsigned int maxMember)
{
    GUILD_CHANNEL_CREATE_REQ req{};
    if (name) CopyString(req.channelName, name);
    req.isPublic = isPublic;
    if (password) CopyString(req.password, password);
    req.msgId = msgId;
    req.msgType = msgType;
    req.race = (uint32_t)race;
    req.maxMember = (int32_t)maxMember;
    m_guildChannelCreateReq.Add(req);
}

bool Session::TakeGuildChannelCreateReq(const wchar_t* name, GUILD_CHANNEL_CREATE_REQ& out)
{
    return m_guildChannelCreateReq.Take(name, out);
}

void Session::AddGuildChannelJoinReq(const wchar_t* name, const wchar_t* password,
                                     int msgId, int msgType)
{
    GUILD_CHANNEL_JOIN_REQ req{};
    if (name) CopyString(req.channelName, name);
    if (password) CopyString(req.password, password);
    req.msgId = msgId;
    req.msgType = msgType;
    m_guildChannelJoinReq.Add(req);
}

bool Session::TakeGuildChannelJoinReq(const wchar_t* name, GUILD_CHANNEL_JOIN_REQ& out)
{
    return m_guildChannelJoinReq.Take(name, out);
}

// ---------------------------------------------------------------------------
// SessionWrapper (Hash<SessionWrapper,ncUuid,...> element)
// ---------------------------------------------------------------------------
ncUuid SessionWrapper::GetKey() const
{
    return session ? session->uuid : ncUuid();
}

const wchar_t* SessionWrapper::GetKey2() const
{
    return session ? session->chatName : L"";
}

void SessionWrapper::SetKey(ncUuid key)
{
    if (session) session->uuid = key;
}

bool SessionWrapper::IsSameKey(ncUuid key) const
{
    return session && session->uuid == key;
}

bool SessionWrapper::IsSameKey2(const wchar_t* key2) const
{
    if (!session || !key2) return false;
    return wcscmp(session->chatName, key2) == 0;
}

bool SessionWrapper::CanDelete() const { return session == nullptr; }

// ---------------------------------------------------------------------------
// DirEntry (Hash<DirEntry,ncUuid,...> element)
// ---------------------------------------------------------------------------
DirEntry::DirEntry() : uuid(), online(DIR_NOT_EXIST), accessTime(0) {}

ncUuid DirEntry::GetKey() const { return uuid; }

wchar_t* DirEntry::GetKey2()
{
    // The original's key2 is unused (Hash USEKEY2 == 0 for Directory).
    return nullptr;
}

void DirEntry::SetKey(ncUuid key) { uuid = key; }

bool DirEntry::IsSameKey(ncUuid key) const { return uuid == key; }

bool DirEntry::IsSameKey2(const wchar_t*) const { return false; }

bool DirEntry::CanDelete() const { return online == DIR_NOT_EXIST; }
