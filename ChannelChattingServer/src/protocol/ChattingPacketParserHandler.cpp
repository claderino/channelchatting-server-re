// ============================================================================
// protocol/ChattingPacketParserHandler.cpp — client packet dispatcher and chat
// business logic.  Behaviour is transcribed from analysis/REPORT_chatlogic.md
// (§3 dispatch, §4 login, §5 chatId, §6 channels, §7 chat/papering, §10 spam,
// §11 kick).  Wire packet classes come from Packets.h and are NOT modified.
//
// NOTE ON THE DOMAIN BRIDGE
// ------------------------
// The chat domain (UserCache / ChannelMng / SessionMng / A2G / WebGate / ...) is
// implemented by another part of the reconstruction (src/chat, src/servers).
// Its real headers (src/chat/Domain.h) redeclare ncUuid and therefore cannot be
// included together with Packets.h in this translation unit.  We therefore
// mirror the few domain structs we touch (offsets copied verbatim from
// Domain.h / REPORT_chatlogic.md §2) and declare every domain operation as an
// extern function in namespace ChatDomain.  The compile-check uses /c only, so
// unresolved extern symbols are expected and are listed in IMPL_handler.md.
// ============================================================================
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>   // InterlockedIncrement, GetTickCount
#include "ChattingPacketParserHandler.h"
#include "Packets.h"
#include "TwoFish.h"
#include "../util/Config.h"
#include "../util/Log.h"

#include <vector>
#include <string>
#include <utility>
#include <cwchar>
#include <cstdlib>
#include <ctime>

// ---------------------------------------------------------------------------
// Local mirrors of the domain objects (field offsets are the ORIGINAL's).
// ---------------------------------------------------------------------------
class ChatGuard
{
public:
    uint32_t index;             // +0x00
    uint32_t chatTimeLog[10];   // +0x04
    bool IsChatBusy(uint32_t now);  // defined by the chat domain
    void Add(uint32_t now);         // defined by the chat domain
};

class UserGameInfo
{
public:
    uint32_t chClass;       // +0x00
    uint8_t  chGender;      // +0x04
    unsigned char _pad0[3]; // +0x05
    uint32_t chLevel;       // +0x08
    uint32_t chGuild;       // +0x0C
    uint8_t  chIsGMaster;   // +0x10
    uint8_t  chGDD[128];    // +0x11
    unsigned char _pad1[3];
};

class User
{
public:
    ncUuid uuid;                // +0x000
    wchar_t chatName[65];       // +0x010
    wchar_t playncName[65];     // +0x092
    uint32_t gameID;            // +0x114
    uint64_t gameServerID;      // +0x118
    UserGameInfo gameInfo;      // +0x120
    wchar_t gameName[65];       // +0x1B4
    unsigned char _pad0[2];     // +0x236
    uint32_t flag;              // +0x238
    unsigned long requestTime;  // +0x23C
    uint32_t state;             // +0x240
    uint16_t clientType;        // +0x244
    unsigned char _pad1[2];     // +0x246
    uint64_t dbCharacterID;     // +0x248
    unsigned char _tail[0x278 - 0x250]; // spamTicketMap / waitState / listener
};

class ChannelMember
{
public:
    ncUuid uuid;                // +0x00
    uint8_t  paperingCount;     // +0x10
    unsigned char _pad0[3];     // +0x11
    uint32_t lastChatTime;      // +0x14
    uint32_t blockedTime;       // +0x18
    uint32_t blockedTimeByGM;   // +0x1C
    uint32_t blockingTimeByGM;  // +0x20
    uint8_t  availableCount;    // +0x24
    unsigned char _pad1[3];     // +0x25
};

class Channel
{
public:
    uint32_t channelId;         // +0x000
    wchar_t  channelName[65];   // +0x004
    unsigned char _pad0[2];     // +0x086
    uint32_t race;              // +0x088
    uint16_t maxMember;         // +0x08C
    unsigned char _pad1[2];     // +0x08E
    uint32_t flags;             // +0x090
    wchar_t  password[17];      // +0x094
    unsigned char _pad2[2];     // +0x0B6
    uint32_t guildId;           // +0x0B8
    ncUuid   opId;              // +0x0C0
    unsigned char banned[0x10]; // +0x0D0
    unsigned char member[0x10]; // +0x0E0
    ChatGuard chatGuard;        // +0x0F0
    uint32_t voiceState;        // +0x11C
    bool     broadcast;         // +0x120
};

// Session: base (SessionTemplate) occupies 0x00..0x4F.
class Session
{
public:
    unsigned char _base[0x50];
    uint64_t gameServerID;      // +0x050
    ncUuid   uuid;              // +0x058
    wchar_t  chatName[65];      // +0x068
    wchar_t  playncName[65];    // +0x0EA
    uint32_t gameID;            // +0x16C
    wchar_t  gameName[65];      // +0x170
    unsigned char _pad0[2];     // +0x1F2
    int32_t  loginMsgIndex;     // +0x1F4
    uint32_t race;              // +0x1F8
    uint32_t chattingAvailable; // +0x1FC
    uint16_t clientType;        // +0x200
    unsigned long createdTick;  // +0x204
    uint32_t loginSeq;          // +0x208
    bool     logged;            // +0x20C
    unsigned char _pad1;        // +0x20D
    uint16_t seed;              // +0x20E
    long     penaltyCount;      // +0x210
    unsigned long countStartTick;// +0x214
    long     arrivedPacket;     // +0x218
    uint32_t lastChatTime;      // +0x21C
    uint32_t blockedTime;       // +0x220
    uint8_t  availableCount;    // +0x224
    unsigned char _pad2[3];     // +0x225
    unsigned long channelLockIndex; // +0x228
    unsigned char _tail[0x2D0 - 0x22C]; // up to sizeof(Session)==0x2D0

    // These are implemented by the chat/framework layer (same signatures as
    // src/chat/Domain.h).
    void* GetHandle();
    void  IsLoggedIn();
    void  IsValidTraffic();
    void  Disconnect();
    void  Disconnect(int);
    void  AddChannel(unsigned int);
    void  RemoveChannel(unsigned int);
    void  AddGuildChannelJoinReq(const wchar_t*, const wchar_t*, int, int);
    bool  TakeGuildChannelJoinReq(const wchar_t*, void*);
};

static_assert(sizeof(UserGameInfo)    == 0x94,  "UserGameInfo layout");
static_assert(sizeof(User)            == 0x278, "User layout");
static_assert(sizeof(ChannelMember)   == 0x28,  "ChannelMember layout");
static_assert(sizeof(Session)         == 0x2D0, "Session layout");
static_assert(offsetof(User, dbCharacterID) == 0x248, "User::dbCharacterID offset");
static_assert(offsetof(Channel, broadcast) == 0x120,  "Channel::broadcast offset");
static_assert(offsetof(Session, blockedTime) == 0x220, "Session::blockedTime offset");

// ---------------------------------------------------------------------------
// Domain bridge — to be provided by src/chat + src/servers + src/aux.
// ---------------------------------------------------------------------------
// Live voice handler set (src/voice/VoiceHandlers.cpp); the dispatcher routes
// 0x49xx straight to these when voice is enabled (they are inert otherwise).
namespace voice
{
    int Handler_Activate(Session* s, int, char* buf);
    int Handler_Deactivate(Session* s, int, char* buf);
    int Handler_Start(Session* s, int, char* buf);
    int Handler_Stop(Session* s, int, char* buf);
    int Handler_Mute(Session* s, int, char* buf);
    int Handler_Unmute(Session* s, int, char* buf);
    int Handler_ChangeProperty(Session* s, int, char* buf);
}

namespace ChatDomain
{
    User*  UserCache_FindAndLock(ncUuid);    User*  UserCache_FindAndLockName(const wchar_t*);
    User*  UserCache_AddAndLock(ncUuid, const wchar_t*, bool*);
    void   UserCache_Unlock(ncUuid);
    ncUuid UserCache_GetUserId(const wchar_t*);
    User*  UserCache_GetUser(ncUuid);

    Session* SessionMng_FindAndLock(ncUuid);
    bool     SessionMng_Add(Session*);
    void     SessionMng_Unlock(ncUuid);
    Session* LoginReq_FindAndLock(ncUuid);
    bool     LoginReq_AddAndLock(ncUuid, Session*, bool*);
    bool     LoginReq_Remove(ncUuid, int);
    void     LoginReq_Unlock(ncUuid);

    Channel* ChannelMng_FindAndLock(const wchar_t*);
    Channel* ChannelMng_FindAndLock(uint32_t);
    void     ChannelMng_Unlock(uint32_t);
    bool     ChannelMng_Remove(uint32_t);
    void     ChannelMng_IncrementChatting();
    void     ChannelMng_IncrementChannelDestroyed();
    bool     ChannelMng_Search(const wchar_t*, std::vector<uint32_t>*);
    void     ChannelMng_SetChannelPublic(uint32_t, const wchar_t*, int);

    int   JoinChannel(Channel*, ncUuid, uint32_t race, const wchar_t* password);
    int   JoinOpenChannel(ncUuid, const wchar_t* name, uint32_t race, uint32_t* outChannelId);
    bool  RequestCreateChannel(ncUuid requester, const wchar_t* name,
                               bool isPublic, bool isVoice, const wchar_t* password,
                               uint32_t msgIndex, uint64_t gameServerID,
                               uint64_t gameUserID, uint32_t race,
                               uint16_t clientType, uint32_t* outChannelId);
    int   LeaveChannel(Channel*, ncUuid, bool* empty, bool* opChanged);
    int   BanFromChannel(Channel*, ncUuid op, ncUuid banned);
    int   UnbanFromChannel(Channel*, ncUuid op, ncUuid banned);
    int   ChangeChannelProperty(Channel*, ncUuid op, uint8_t isPublic,
                                const wchar_t* password, uint16_t maxMember, uint8_t flag);
    int   ChangeChannelOperator(Channel*, ncUuid op, ncUuid newOp);
    ChannelMember* Channel_FindMember(Channel*, ncUuid);
    void  Channel_GetMembers(Channel*, std::vector<ncUuid>*);
    void  Channel_GetBanned(Channel*, std::vector<std::pair<ncUuid, std::wstring> >*);

    bool  CheckDoubleLogin(const wchar_t*, ncUuid, uint16_t clientType);
    bool  RequestAuthentication(uint64_t gameServerID, ncUuid, const wchar_t*);
    bool  RequestGuildAuthentication(uint64_t gameServerID, ncUuid, const wchar_t*, int);
    bool  SendLoginToken(ncUuid, const char* token, const char* clientIp);
    bool  GetServerAddressAndPort(uint32_t gameID, uint64_t gameServerID,
                                  wchar_t* ipBuf, int ipLen, uint32_t* port, int portType);

    void  DisconnectSession(Session*, int cause);
    void  RemoveSessionInGate(Session*);
    void  RegisterSessionInGate(ncUuid, Session*);
    bool  GetCheckSeq();
    void  LogState();

    void  BroadcastChannelChatting(uint32_t channelId, const std::vector<ncUuid>& members,
                                   ncUuid sender, uint8_t messageType, const wchar_t* text);
    void  BroadcastUserJoined(uint32_t channelId, uint32_t flags,
                              const std::vector<ncUuid>& members, ncUuid joined, bool voice);
    void  BroadcastUserLeft(uint32_t channelId, uint32_t flags,
                            const std::vector<ncUuid>& members, ncUuid left,
                            ncUuid newOp);
    void  BroadcastChannelPropertyChanged(uint32_t channelId, uint8_t isPublic,
                                          const wchar_t* password, uint16_t maxMember,
                                          uint8_t flag);
    void  BroadcastChannelOperatorChanged(uint32_t channelId, ncUuid newOp);
    void  SendUserSpamReport(Session*, User*, const wchar_t* text);
    void  QueueSpamReport(Session*, const wchar_t* spammerName,
                          const wchar_t* reason, const wchar_t* message);
    void  SendS2CToUuid(ncUuid, const unsigned char* buffer, int length);

    // voice relay (§8) — out-params filled by the relay agent
    bool Voice_Activate(uint32_t channelId, uint8_t transportType, uint32_t maxSpeaker,
                        uint8_t muteType, uint32_t* appliedMaxSpeaker, uint32_t* result);
    bool Voice_Deactivate(uint32_t channelId, uint32_t* result);
    bool Voice_Start(uint32_t channelId, ncUuid user, uint32_t* srcId, uint32_t* result,
                     char* rendezvousAddr, uint16_t rendezvousPortSize,
                     uint16_t* rendezvousPort, char* relayAddr, uint16_t relayAddrSize,
                     uint16_t* relayPort, char* authKey, uint16_t authKeySize, uint8_t* mute);
    bool Voice_Stop(uint32_t channelId, ncUuid user, uint32_t* result);
    bool Voice_Mute(uint32_t channelId, ncUuid muter, ncUuid target, uint32_t* result);
    bool Voice_Unmute(uint32_t channelId, ncUuid unmuter, ncUuid target, uint32_t* result);
    bool Voice_ChangeProperty(uint32_t channelId, uint32_t maxSpeaker, uint8_t muteType,
                              uint8_t flag, uint32_t* appliedMaxSpeaker, uint32_t* result);

    void BroadcastVoiceActivated(uint32_t channelId, ncUuid user, uint32_t result,
                                 uint8_t transportType, uint32_t maxSpeaker, uint8_t muteType);
    void BroadcastVoiceDeactivated(uint32_t channelId, ncUuid user, uint32_t result);
    void BroadcastVoiceStarted(uint32_t channelId, ncUuid user, uint32_t srcId, uint8_t mute);
    void BroadcastVoiceStopped(uint32_t channelId, ncUuid user);
    void BroadcastUserMuted(uint32_t channelId, ncUuid muter, ncUuid target);
    void BroadcastUserUnmuted(uint32_t channelId, ncUuid unmuter, ncUuid target);
    void BroadcastVoicePropertyChanged(uint32_t channelId, ncUuid user, uint32_t maxSpeaker,
                                       uint8_t muteType, uint8_t flag);
}

// ---------------------------------------------------------------------------
// Static configuration (REPORT_chatlogic.md §2.1)
// ---------------------------------------------------------------------------
static long   s_processedPackets       = 0;
static uint32_t s_channelBlockingTime  = 120000; // ms (BLOCKING_TIME * 1000)
static int32_t  s_channelPaperingMax   = 4;
static uint32_t s_channelPaperingTerm  = 4000;   // ms
static bool     s_userPaperEnable      = false;
static uint32_t s_userBlockingTime     = 120000;
static int32_t  s_userPaperingMax      = 4;
static uint32_t s_userPaperingTerm     = 12000;
static bool     s_tencentExtEnable     = false;
static bool     s_spammerProtectEnable = false;
static bool     s_userSpamReportingEnable = false;
static bool     s_CheckRoomCreateEnable = false;

static ChattingPacketParserHandler::SendHook g_sendHook = nullptr;

// Original rand16(seed) is not fully recovered; use a deterministic LCG.
static uint16_t NextSeed(uint16_t seed)
{
    return (uint16_t)((uint32_t)seed * 48271u + 1u);
}

// ---------------------------------------------------------------------------
// ChattingPacketParserHandler — singleton / config / send plumbing
// ---------------------------------------------------------------------------
ChattingPacketParserHandler::ChattingPacketParserHandler() {}

ChattingPacketParserHandler& ChattingPacketParserHandler::GetInstance()
{
    static ChattingPacketParserHandler inst;
    return inst;
}

void ChattingPacketParserHandler::SetSendHook(SendHook hook) { g_sendHook = hook; }

void ChattingPacketParserHandler::Init()
{
    auto& cfg = ChannelChattingServerConfigParser::GetInstance();

    SIGNATURE_LOGIN_CONFIG sig{};
    if (cfg.GetSignatureLoginConfig(sig))
    {
        strncpy_s(m_signature, sizeof(m_signature), sig.signature, sizeof(sig.signature) - 1);
        m_signature[sizeof(m_signature) - 1] = '\0';
        strncpy_s(m_key, sizeof(m_key), sig.key, sizeof(sig.key) - 1);
        m_key[sizeof(m_key) - 1] = '\0';
        m_allowedDiffTime = sig.allowedDiffTime;
        unsigned char keyBytes[16];
        if (TwoFishDecrypter::HexToKey(m_key, keyBytes))
            m_decrypter.makeKey(keyBytes, 16);
        m_decrypter.cipherInit();
    }
    else
    {
        // Recovery defaults from REPORT_chatlogic.md §1.3 / §14.3.
        strcpy_s(m_signature, "BNS-CHATTING-START");
        strcpy_s(m_key, "0A1B2C3D4E5F6A7B8C9D0E1F3372011F");
        m_allowedDiffTime = 3000;
        unsigned char keyBytes[16];
        TwoFishDecrypter::HexToKey(m_key, keyBytes);
        m_decrypter.makeKey(keyBytes, 16);
        m_decrypter.cipherInit();
    }

    PAPERING_RULE_CONFIG cp{}, up{};
    if (cfg.GetChannelPaperingRule(cp))
    {
        s_channelBlockingTime = (uint32_t)cp.blockingTime * 1000;
        s_channelPaperingMax  = cp.paperingMax;
        s_channelPaperingTerm = (uint32_t)cp.paperingTerm * 1000;
    }
    if (cfg.GetUserPaperingRule(up))
    {
        s_userPaperEnable   = up.enable;
        s_userBlockingTime  = (uint32_t)up.blockingTime * 1000;
        s_userPaperingMax   = up.paperingMax;
        s_userPaperingTerm  = (uint32_t)up.paperingTerm * 1000;
    }

    TENCENT_EXTENTION_CONFIG te{};
    cfg.GetTencentExtConfig(te);
    s_tencentExtEnable = te.enable;
    USER_SPAM_REPORTING_CONFIG us{};
    cfg.GetUserSpamReportingConfig(us);
    s_userSpamReportingEnable = us.enable;
    OPEN_CHANNEL_SPAMMER_PROTECT_CONFIG sp{};
    if (cfg.GetOpenChannelSpammerProtectConfig(sp))
        s_spammerProtectEnable = sp.enable;   // <OPEN_CHANNEL_SPAMMER_PROTECT ENABLE>
    s_CheckRoomCreateEnable = false;  // not exposed by the config skeleton
}

const char* ChattingPacketParserHandler::GetSignature() const { return m_signature; }
const char* ChattingPacketParserHandler::GetKey() const { return m_key; }
int ChattingPacketParserHandler::GetAllowedDiffTime() const { return m_allowedDiffTime; }

namespace
{
    // Build+send a WritePacket_* through the transport hook.
    template <class PKT>
    bool SendPkt(Session* session, PKT& pkt)
    {
        const int len = pkt.GetLength();
        if (len <= 0) return false;
        std::vector<unsigned char> buf((size_t)len, 0);
        if (!pkt.Write(buf.data())) return false;
        if (g_sendHook) g_sendHook(session, buf.data(), len);
        return true;
    }

    static int SendLoginResult(Session* session, int32_t msgIndex, int result)
    {
        WritePacket_S2C_LOGIN_RESULT out;
        out.msgIndex = (uint32_t)msgIndex;
        out.result   = (uint16_t)result;
        uint16_t next = NextSeed(session->seed);
        out.nextSeed = next;
        session->seed = next;
        const bool ok = SendPkt(session, out);
        if (!ok) return 0;
        LogInfoA("Send S2C_LOGIN_RESULT:uuid(%llu,%llu),session(%p),result(%d)",
                 (unsigned long long)session->uuid.m_serverId,
                 (unsigned long long)session->uuid.m_userId, (void*)session, result);
        return 0;
    }

    static bool IsValidChatName(const wchar_t* name)
    {
        if (!name || name[0] == L'\0') return false;
        return wcslen(name) <= 64;
    }

    static ncUuid MakeUuid(uint64_t serverId, uint64_t userId)
    {
        return ncUuid(serverId, userId);
    }
}

// ---------------------------------------------------------------------------
// §3.1 ProcessPacket
// ---------------------------------------------------------------------------
int ChattingPacketParserHandler::ProcessPacket(Session* session, char* buf, int len)
{
    (void)len;
    InterlockedIncrement(&s_processedPackets);

    if (!session || !buf) return 1;
    unsigned char* p = (unsigned char*)buf;
    if (ReadU16(p) < 6) return 1;
    const int type = (int)ReadU16(p + 2);

    // ScopeSession scope(session) — reference-counted guard in the original.
    // Session::IsLoggedIn() (called on the accepted paths) refreshes its timeout.

    if (session->uuid.IsZero())
    {
        // ---- pre-login gate: only three packet types are accepted ----------
        if (type == 0x4030) return Prerecv_C2S_VERSION_INFO(session, p);
        if (type == 0x4006) return Prerecv_C2S_NP_LOGIN(session, p);
        if (type == 0x4005) return Prerecv_C2S_SIGNATURE_LOGIN(session, p);

        LogInfoA("ProcessPacket: unexpected type 0x%04X on anonymous session(%p)", type, (void*)session);
        if (session->clientType == 2) ChatDomain::RemoveSessionInGate(session);
        else ChatDomain::DisconnectSession(session, 0);
        return 1;
    }

    // login retry while already identified: drop
    if (type == 0x4006 || type == 0x4005)
    {
        LogInfoA("ProcessPacket: duplicate login type 0x%04X on session(%p)", type, (void*)session);
        if (session->clientType == 2) ChatDomain::RemoveSessionInGate(session);
        else ChatDomain::DisconnectSession(session, 0);
        return 1;
    }

    // uuid set but A2G/WebGate authentication still pending
    if (!session->logged)
    {
        if (type != 0x00FF)
        {
            LogInfoA("ProcessPacket: type 0x%04X before authentication completed, session(%p)", type, (void*)session);
            if (session->clientType == 2) ChatDomain::RemoveSessionInGate(session);
            else ChatDomain::DisconnectSession(session, 0);
            return 1;
        }
    }

    // ---- CHECK_SEQ (config default false) ---------------------------------
    if (ChatDomain::GetCheckSeq())
    {
        const int seq = (int)ReadU16(p + 4);
        if (seq != (int)session->seed)
        {
            LogInfoA("ProcessPacket: bad sequence %d (expected %u), session(%p)", seq, session->seed, (void*)session);
            if (session->clientType == 2) ChatDomain::RemoveSessionInGate(session);
            else ChatDomain::DisconnectSession(session, 0);
            return 1;
        }
        session->seed = (uint16_t)seq;
    }

    // stage2
    session->IsValidTraffic();

    if (type == 0x00FF) { session->IsLoggedIn(); return 0; }

    if (PreprocessMessage(session, p)) { session->IsLoggedIn(); return 0; }

    const int ret = HandleMessage(session, type, buf);
    session->IsLoggedIn();

    if (ret == 1)
    {
        LogInfoA("ProcessPacket: unknown packet type 0x%04X from session(%p)", type, (void*)session);
        if (session->clientType == 2) ChatDomain::RemoveSessionInGate(session);
        else ChatDomain::DisconnectSession(session, 0);
    }
    ChatDomain::LogState();
    return ret;
}

// ---------------------------------------------------------------------------
// §3.2 PreprocessMessage — type-keyed request throttling
// ---------------------------------------------------------------------------
namespace
{
    static bool ThrottleRequest(Session* s, unsigned long now)
    {
        if (s->countStartTick == 0 || (now - s->countStartTick) > 1000)
        {
            s->countStartTick = now;
            s->arrivedPacket = 0;
        }
        if (++s->arrivedPacket > 20) { ++s->penaltyCount; return true; }
        return false;
    }
}

bool ChattingPacketParserHandler::PreprocessMessage(Session* session, const unsigned char* buf)
{
    const int type = (int)ReadU16(buf + 2);
    const unsigned long now = GetTickCount();
    switch (type)
    {
    case 0x400B: case 0x4032: case 0x4022: case 0x400D: case 0x4010:
    case 0x4014: case 0x4016: case 0x0018: case 0x002F: case 0x401B:
    case 0x4024: case 0x4027:
        return ThrottleRequest(session, now);
    default:
        return false;
    }
}

// ---------------------------------------------------------------------------
// §3.3 HandleMessage — full dispatch table
// ---------------------------------------------------------------------------
int ChattingPacketParserHandler::HandleMessage(Session* session, int type, char* buf)
{
    const unsigned char* p = (const unsigned char*)buf;
    switch (type)
    {
    case 0x0012: return Recv_C2S_LEAVE_CHANNEL(session, p);
    case 0x0018: return Recv_C2S_CHANNEL_CHATTING(session, p);
    case 0x002C: return Recv_C2S_SET_USER_GAME_INFO(session, p);
    case 0x002F: return Recv_C2S_CHANNEL_CHATTING_EX(session, p);
    case 0x00FF: return 0;                       // keep-alive: no handler
    case 0x4003: return Recv_C2S_GET_CHAT_ID_FROM_GLOBAL(session, p);
    case 0x4005: return Recv_C2S_SIGNATURE_LOGIN(session, p);
    case 0x4006: return Recv_C2S_NP_LOGIN(session, p);
    case 0x4007: return Recv_C2S_WEB_LOGOUT(session, p);
    case 0x400B: return Recv_C2S_CREATE_CHANNEL(session, p);
    case 0x400D: return Recv_C2S_JOIN_CHANNEL(session, p);
    case 0x4010: return Recv_C2S_JOIN_OPEN_CHANNEL(session, p);
    case 0x4014: return Recv_C2S_GET_CHANNEL_MEMBER(session, p);
    case 0x4016: return Recv_C2S_GET_CHANNEL_BANNED_MEMBER(session, p);
    case 0x401B: return Recv_C2S_BAN_FROM_CHANNEL(session, p);
    case 0x4020: return Recv_C2S_UNBAN_FROM_CHANNEL(session, p);
    case 0x4022: return Recv_C2S_SEARCH_CHANNEL(session, p);
    case 0x4024: return Recv_C2S_CHANGE_CHANNEL_OPERATOR(session, p);
    case 0x4027: return Recv_C2S_CHANGE_CHANNEL_PROPERTY(session, p);
    case 0x402A: return Recv_C2S_GET_USER_GAME_INFO(session, p);
    case 0x402D: return Recv_C2S_GET_CHAT_SERVER_ADDR(session, p);
    case 0x4032: return Recv_C2S_CREATE_AND_JOIN_CHANNEL(session, p);
    case 0x4034: return Recv_C2S_SPAMMER_REGIST(session, p);
    case 0x4901: return voice::Handler_Activate(session, 0, (char*)p);
    case 0x4904: return voice::Handler_Deactivate(session, 0, (char*)p);
    case 0x4907: return voice::Handler_Start(session, 0, (char*)p);
    case 0x4910: return voice::Handler_Stop(session, 0, (char*)p);
    case 0x4913: return voice::Handler_Mute(session, 0, (char*)p);
    case 0x4916: return voice::Handler_Unmute(session, 0, (char*)p);
    case 0x4919: return voice::Handler_ChangeProperty(session, 0, (char*)p);
    default:     return 1;
    }
}

// ---------------------------------------------------------------------------
// §4.1 IsValidSignature — TwoFish blob verification
// ---------------------------------------------------------------------------
uint16_t ChattingPacketParserHandler::IsValidSignature(const void* encryptedData, int encryptedLen,
                             uint32_t gameID, uint64_t gameServerID, uint64_t gameUserID, uint32_t msgIndex)
{
    (void)msgIndex;
    unsigned char dec[0x40] = { 0 };
    const int n = m_decrypter.Decrypt(encryptedData, dec, encryptedLen);
    if (n != 0x200) return ChatResult::SIG_DECRYPT_FAILED;

    uint32_t dGame = 0; uint64_t dServer = 0, dUser = 0;
    memcpy(&dGame,  dec + 0x00, 4);
    memcpy(&dServer, dec + 0x04, 8);
    memcpy(&dUser,   dec + 0x0C, 8);
    if (dGame != gameID)       return ChatResult::SIG_GAMEID_MISMATCH;
    if (dServer != gameServerID) return ChatResult::SIG_SERVERID_MISMATCH;
    if (dUser != gameUserID)   return ChatResult::SIG_USERID_MISMATCH;
    if (strcmp(m_signature, (const char*)(dec + 0x20)) != 0)   // signature string at +0x20 (disasm 0xD38A4: lea rdx,[rsp+60h], dec base rsp+40h)
    {
        char hx[65]; for (int i = 0; i < 32; i++) sprintf_s(hx + i * 2, 3, "%02X", dec[0x14 + i]); hx[64] = 0;
        char sh[25]; memcpy(sh, m_signature, 24); sh[24] = 0;
        char decstr[25]; memcpy(decstr, dec + 0x20, 24); decstr[24] = 0;
        LogInfoA("SIGDBG dec14..33=%s m_sig=[%s] dec20=[%s] n=%d len=%d ct=%s", hx, sh, decstr, n, encryptedLen, [&]{ char c2[129]; for (int i = 0; i < 64; i++) sprintf_s(c2 + i * 2, 3, "%02X", ((const unsigned char*)encryptedData)[i]); c2[128] = 0; static char b[129]; memcpy(b, c2, 129); return b; }());
        return ChatResult::SIG_BAD_SIGNATURE;
    }

    int32_t clientTime = 0;
    memcpy(&clientTime, dec + 0x14, 4);                          // unix time at +0x14 (disasm 0xD38C7: mov eax,[rsp+54h])
    const time_t now = time(nullptr);
    long long diff = (long long)now - (long long)clientTime;
    if (diff < 0) diff = -diff;
    if (diff > m_allowedDiffTime) return ChatResult::SIG_TIME_SKEW;
    return 0;
}

// ---------------------------------------------------------------------------
// §4.1 PreprocessLogin<PKT> — shared login identity caching
// ---------------------------------------------------------------------------
template <class PKT>
int ChattingPacketParserHandler::PreprocessLogin(Session* session, const PKT& pkt,
                                                 uint64_t serverId, uint64_t userId)
{
    if (!session->GetHandle()) return 0;

    const wchar_t* name = pkt.chatName;
    if (!name || name[0] == L'\0') { SendLoginResult(session, pkt.msgIndex, ChatResult::BAD_LOGIN_PACKET); return 1; }
    if (wcslen(name) > 64)        { SendLoginResult(session, pkt.msgIndex, ChatResult::NAME_TOO_LONG); return 1; }

    const ncUuid uuid = MakeUuid(serverId, userId);
    if (ChatDomain::CheckDoubleLogin(name, uuid, session->clientType))
    {
        SendLoginResult(session, pkt.msgIndex, ChatResult::DOUBLE_LOGIN);
        return 1;
    }

    session->uuid = uuid;
    session->gameID = pkt.gameID;
    session->gameServerID = serverId;
    wcscpy_s(session->chatName, 65, pkt.chatName ? pkt.chatName : L"");
    wcscpy_s(session->playncName, 65, pkt.playncName ? pkt.playncName : L"");
    wcscpy_s(session->gameName, 65, pkt.gameName ? pkt.gameName : L"");
    session->loginMsgIndex = (int32_t)pkt.msgIndex;

    bool added = false;
    ChatDomain::LoginReq_AddAndLock(uuid, session, &added);
    ChatDomain::LoginReq_Unlock(uuid);   // AddAndLock leaves the stripe held; release before returning (original unlocks after the "added" log)
    return 0;   // no S2C yet: wait for A2G / WebGate authentication
}

// ---------------------------------------------------------------------------
// §4.1 / §4.3 / §4.4 prerecv handlers
// ---------------------------------------------------------------------------
int ChattingPacketParserHandler::Prerecv_C2S_SIGNATURE_LOGIN(Session* session, const unsigned char* buf)
{
    LogInfoA("Recv C2S_SIGNATURE_LOGIN:session(%p)", (void*)session);
    ReadPacket_C2S_SIGNATURE_LOGIN pkt;
    if (!pkt.Read(buf)) return 1;

    if (pkt.encryptedDataLen != 0x40 || pkt.encryptedData == nullptr)
    {
        LogInfoA("Prerecv_C2S_SIGNATURE_LOGIN: missing encrypted blob, session(%p)", (void*)session);
        return SendLoginResult(session, (int32_t)pkt.msgIndex, ChatResult::BAD_LOGIN_PACKET);
    }

    const uint16_t err = IsValidSignature(pkt.encryptedData, pkt.encryptedDataLen,
                                          pkt.gameID, pkt.gameServerID, pkt.gameUserID, pkt.msgIndex);
    if (err != 0)
    {
        LogInfoA("Prerecv_C2S_SIGNATURE_LOGIN: signature check failed, code(%u)", err);
        return SendLoginResult(session, (int32_t)pkt.msgIndex, err);
    }
    if (PreprocessLogin(session, pkt, pkt.gameServerID, pkt.gameUserID) != 0)
        return 0;                                       // error result already sent
    // Original chains into the dispatch handler, which asks the game server:
    return Recv_C2S_SIGNATURE_LOGIN(session, buf);
}

int ChattingPacketParserHandler::Prerecv_C2S_NP_LOGIN(Session* session, const unsigned char* buf)
{
    LogInfoA("Recv C2S_NP_LOGIN:session(%p)", (void*)session);
    ReadPacket_C2S_NP_LOGIN pkt;
    if (!pkt.Read(buf)) return 1;

    session->clientType = pkt.clientType;   // set BEFORE PreprocessLogin
    if (session->clientType == 2)
        ChatDomain::RegisterSessionInGate(MakeUuid(pkt.gameServerID, pkt.gameUserID), session);

    if (PreprocessLogin(session, pkt, pkt.gameServerID, pkt.gameUserID) != 0)
        return 0;                                       // error result already sent
    return Recv_C2S_NP_LOGIN(session, buf);             // -> webgate token auth
}

int ChattingPacketParserHandler::Prerecv_C2S_VERSION_INFO(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_VERSION_INFO pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_VERSION_INFO_RESULT out;
    out.msgIndex = pkt.msgIndex;
    out.result = 0;
    return SendPkt(session, out) ? 0 : 1;
}

// ---------------------------------------------------------------------------
// §4.2 login completion (A2G / WebGate -> this handler)
// ---------------------------------------------------------------------------
bool ChattingPacketParserHandler::AuthenticateUserResult(
        uint64_t gameServerID, uint64_t gameUserID, uint32_t result,
        uint32_t race, uint32_t chattingAvailable,
        uint64_t dbCharacterID, uint64_t externalAccountId)
{
    const ncUuid uuid = MakeUuid(gameServerID, gameUserID);
    Session* session = ChatDomain::LoginReq_FindAndLock(uuid);
    if (!session)
    {
        LogInfoA("AuthenticateUserResult: session not found for uuid(%llu,%llu)",
                 (unsigned long long)gameServerID, (unsigned long long)gameUserID);
        return false;
    }
    ChatDomain::LoginReq_Remove(uuid, 1);
    ChatDomain::LoginReq_Unlock(uuid);

    int outCode = (result != 0) ? (int)result : 0;
    if (result == 0)
    {
        if (ChatDomain::CheckDoubleLogin(session->chatName, uuid, session->clientType))
        {
            outCode = ChatResult::DOUBLE_LOGIN;
        }
        else
        {
            session->logged = true;
            session->race = race;
            session->chattingAvailable = chattingAvailable;
            bool added = false;
            User* user = ChatDomain::UserCache_AddAndLock(uuid, session->chatName, &added);
            if (!user)
            {
                outCode = ChatResult::INTERNAL_FAILURE;
            }
            else
            {
                ChatDomain::SessionMng_Add(session);
                user->state = 1;
                user->flag |= 1u;
                user->flag |= 2u;
                user->clientType = session->clientType;
                user->gameID = session->gameID;
                user->gameServerID = session->gameServerID;
                wcscpy_s(user->playncName, 65, session->playncName);
                wcscpy_s(user->gameName, 65, session->gameName);
                user->dbCharacterID = dbCharacterID;
                ChatDomain::UserCache_Unlock(uuid);
            }
        }
    }
    SendLoginResult(session, session->loginMsgIndex, outCode);
    (void)externalAccountId;
    return outCode == 0;
}

bool ChattingHandler_AuthenticateUserResult(uint64_t gameServerID, uint64_t gameUserID,
                                            uint32_t result, uint32_t race,
                                            uint32_t chattingAvailable,
                                            uint64_t dbCharacterID, uint64_t externalAccountId)
{
    return ChattingPacketParserHandler::AuthenticateUserResult(gameServerID, gameUserID,
                result, race, chattingAvailable, dbCharacterID, externalAccountId);
}

// ---------------------------------------------------------------------------
// §11 KickSession
// ---------------------------------------------------------------------------
int ChattingPacketParserHandler::Send_S2C_KICK(Session* session, int cause)
{
    if (!session) return 0;
    WritePacket_S2C_KICK out;
    out.recvGameUserId = session->uuid.m_userId;
    out.cause = (uint16_t)cause;
    return SendPkt(session, out) ? 0 : 1;
}

void ChattingPacketParserHandler::KickSession(Session* session, int cause)
{
    if (!session) return;
    if (cause == ChatResult::PAPERING || cause == ChatResult::GM_BLOCK || cause == ChatResult::BAD_LOGIN_PACKET)
        ChatDomain::LogState();
    Send_S2C_KICK(session, cause);
    if (session->clientType == 2) ChatDomain::RemoveSessionInGate(session);
    else ChatDomain::DisconnectSession(session, cause);
}

// ---------------------------------------------------------------------------
// §4.2 SendAuthenticationToGameServer / SendAuthenticationToWebGate
// ---------------------------------------------------------------------------
int ChattingPacketParserHandler::Recv_C2S_SIGNATURE_LOGIN(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_SIGNATURE_LOGIN pkt;
    if (!pkt.Read(buf)) return 1;
    LogInfoA("in Recv_C2S_SIGNATURE_LOGIN : session(%p), uuid(%llu,%llu)",
             (void*)session, (unsigned long long)session->uuid.m_serverId,
             (unsigned long long)session->uuid.m_userId);
    if (!ChatDomain::RequestAuthentication(session->gameServerID, session->uuid, session->chatName))
        SendLoginResult(session, session->loginMsgIndex, ChatResult::INTERNAL_FAILURE);
    return 0;
}

int ChattingPacketParserHandler::Recv_C2S_NP_LOGIN(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_NP_LOGIN pkt;
    if (!pkt.Read(buf)) return 1;
    if (!ChatDomain::SendLoginToken(session->uuid, pkt.authnToken, pkt.clientIp))
        SendLoginResult(session, session->loginMsgIndex, ChatResult::INTERNAL_FAILURE);
    return 0;
}

int ChattingPacketParserHandler::Recv_C2S_WEB_LOGOUT(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_WEB_LOGOUT pkt;
    if (!pkt.Read(buf)) return 1;
    const ncUuid uuid = MakeUuid(pkt.gameServerId, pkt.gameUserId);
    Session* target = ChatDomain::SessionMng_FindAndLock(uuid);
    if (target)
    {
        ChatDomain::DisconnectSession(target, 0);
        ChatDomain::SessionMng_Unlock(uuid);
    }
    (void)session;
    return 0;
}

// ---------------------------------------------------------------------------
// §5 chatId / chat-server address
// ---------------------------------------------------------------------------
int ChattingPacketParserHandler::Recv_C2S_GET_CHAT_ID_FROM_GLOBAL(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_GET_CHAT_ID_FROM_GLOBAL pkt;
    if (!pkt.Read(buf)) return 1;

    WritePacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT out;
    out.msgIndex = pkt.msgIndex;
    User* user = ChatDomain::UserCache_FindAndLockName(pkt.chatName);
    if (user)
    {
        out.result = ChatResult::OK;
        out.gameUserId = user->dbCharacterID;
        ChatDomain::UserCache_Unlock(user->uuid);
    }
    else
    {
        out.result = ChatResult::USER_NOT_ONLINE;
        out.gameUserId = 0;
    }
    return SendPkt(session, out) ? 0 : 1;
}

int ChattingPacketParserHandler::Recv_C2S_GET_CHAT_SERVER_ADDR(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_GET_CHAT_SERVER_ADDR pkt;
    if (!pkt.Read(buf)) return 1;

    WritePacket_S2C_GET_CHAT_SERVER_ADDR_RESULT out;
    out.msgIndex = pkt.msgIndex;
    wchar_t ipBuf[0x40] = { 0 };
    uint32_t port = 0;
    const bool ok = ChatDomain::GetServerAddressAndPort(pkt.gameID, pkt.gameServerID,
                                                        ipBuf, 0x3F, &port, 0);
    out.result = ok ? ChatResult::OK : ChatResult::NO_SERVER_ADDRESS;
    if (ok) { out.ip.copy(ipBuf); out.port = port; }
    else    { out.ip.copy(L"");   out.port = 0; }
    return SendPkt(session, out) ? 0 : 1;
}

// ---------------------------------------------------------------------------
// §2 user game info
// ---------------------------------------------------------------------------
int ChattingPacketParserHandler::Recv_C2S_SET_USER_GAME_INFO(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_SET_USER_GAME_INFO pkt;
    if (!pkt.Read(buf)) return 1;
    User* user = ChatDomain::UserCache_FindAndLock(session->uuid);
    if (!user) { KickSession(session, ChatResult::BAD_LOGIN_PACKET); return 0; }
    user->gameInfo.chClass     = pkt.chClass;
    user->gameInfo.chGender    = pkt.chGender;
    user->gameInfo.chLevel     = pkt.chLevel;
    user->gameInfo.chGuild     = pkt.chGuild;
    user->gameInfo.chIsGMaster = pkt.chIsGMaster;
    if (pkt.chGDD && pkt.chGDDLen > 0)
    {
        const int n = pkt.chGDDLen > 128 ? 128 : pkt.chGDDLen;
        memcpy(user->gameInfo.chGDD, pkt.chGDD, (size_t)n);
    }
    ChatDomain::UserCache_Unlock(session->uuid);
    return 0;
}

int ChattingPacketParserHandler::Recv_C2S_GET_USER_GAME_INFO(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_GET_USER_GAME_INFO pkt;
    if (!pkt.Read(buf)) return 1;

    WritePacket_S2C_GET_USER_GAME_INFO_RESULT out;
    out.msgIndex = pkt.msgIndex;
    const ncUuid target(session->gameServerID, pkt.gameUserId);
    User* user = ChatDomain::UserCache_FindAndLock(target);
    if (!user)
    {
        out.result = ChatResult::USER_NOT_ONLINE;
        return SendPkt(session, out) ? 0 : 1;
    }
    out.result      = ChatResult::OK;
    out.gameID      = user->gameID;
    out.chClass     = user->gameInfo.chClass;
    out.chGender    = user->gameInfo.chGender;
    out.chLevel     = user->gameInfo.chLevel;
    out.chGuild     = user->gameInfo.chGuild;
    out.chIsGMaster = user->gameInfo.chIsGMaster;
    out.chGDD.copy(user->gameInfo.chGDD, 128);
    ChatDomain::UserCache_Unlock(target);
    return SendPkt(session, out) ? 0 : 1;
}

// ---------------------------------------------------------------------------
// §6.3 / §6.5 channel create + join
// ---------------------------------------------------------------------------
namespace
{
    static void FillJoinMembers(WritePacket_S2C_JOIN_CHANNEL_RESULT& out,
                                const std::vector<ncUuid>& ids)
    {
        out.member.alloc((int)ids.size());
        for (size_t i = 0; i < ids.size(); ++i)
        {
            User* u = ChatDomain::UserCache_GetUser(ids[i]);
            out.member[(int)i].gameUserId = ids[i].m_userId;
            out.member[(int)i].clientType = u ? u->clientType : 0;
            out.member[(int)i].chatName.copy(u ? u->chatName : L"");
            out.member[(int)i].playncName.copy(u ? u->playncName : L"");
        }
    }
    static void FillJoinMembers(WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT& out,
                                const std::vector<ncUuid>& ids)
    {
        out.member.alloc((int)ids.size());
        for (size_t i = 0; i < ids.size(); ++i)
        {
            User* u = ChatDomain::UserCache_GetUser(ids[i]);
            out.member[(int)i].gameUserId = ids[i].m_userId;
            out.member[(int)i].clientType = u ? u->clientType : 0;
            out.member[(int)i].chatName.copy(u ? u->chatName : L"");
            out.member[(int)i].playncName.copy(u ? u->playncName : L"");
        }
    }
}

int ChattingPacketParserHandler::ProcessJoin(Session* session, const wchar_t* channelName,
                                             const wchar_t* password, uint32_t msgIndex,
                                             int msgType, bool fromUser)
{
    std::vector<ncUuid> empty;
    Channel* channel = ChatDomain::ChannelMng_FindAndLock(channelName);
    if (!channel)
    {
        const uint16_t rc = ChatResult::CHANNEL_NOT_FOUND;
        if (msgType == 0x4032)
        {
            WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT out;
            out.msgIndex = msgIndex; out.result = rc;
            SendPkt(session, out);
        }
        else
        {
            WritePacket_S2C_JOIN_CHANNEL_RESULT out;
            out.msgIndex = msgIndex; out.result = rc;
            SendPkt(session, out);
        }
        return 0;
    }

    const uint32_t channelId = channel->channelId;

    // guild channel: defer to the game server
    if (session->clientType == 0 && (channel->flags & 0x4) && fromUser)
    {
        ChatDomain::ChannelMng_Unlock(channelId);
        session->AddGuildChannelJoinReq(channelName, password, (int)msgIndex, msgType);
        if (ChatDomain::RequestGuildAuthentication(session->gameServerID, session->uuid, channelName, 4))
            return 0;
        WritePacket_S2C_JOIN_CHANNEL_RESULT out;
        out.msgIndex = msgIndex; out.result = ChatResult::GUILD_AUTH_FAILED;
        return SendPkt(session, out) ? 0 : 1;
    }

    if (channel->flags & 0x8)   // closed channel
    {
        ChatDomain::ChannelMng_Unlock(channelId);
        WritePacket_S2C_JOIN_CHANNEL_RESULT out;
        out.msgIndex = msgIndex; out.result = ChatResult::CHANNEL_CLOSED;
        return SendPkt(session, out) ? 0 : 1;
    }

    const int rc = ChatDomain::JoinChannel(channel, session->uuid, session->race, password);
    if (rc != 0 && rc != ChatResult::ALREADY_MEMBER)
    {
        ChatDomain::ChannelMng_Unlock(channelId);
        if (msgType == 0x4032)
        {
            WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT out;
            out.msgIndex = msgIndex; out.result = (uint16_t)rc;
            SendPkt(session, out);
        }
        else
        {
            WritePacket_S2C_JOIN_CHANNEL_RESULT out;
            out.msgIndex = msgIndex; out.result = (uint16_t)rc;
            SendPkt(session, out);
        }
        return 0;
    }

    Session* sess2 = ChatDomain::SessionMng_FindAndLock(session->uuid);
    if (sess2)
    {
        sess2->AddChannel(channelId);
        ChatDomain::SessionMng_Unlock(session->uuid);
    }
    else
    {
        bool empty = false, opChanged = false;
        ChatDomain::LeaveChannel(channel, session->uuid, &empty, &opChanged);
        if (empty) ChatDomain::ChannelMng_Remove(channelId);
        ChatDomain::ChannelMng_Unlock(channelId);
        return 1;
    }

    const uint32_t flags = channel->flags;
    const uint16_t maxMember = channel->maxMember;
    wchar_t pwd[17] = { 0 };
    wcscpy_s(pwd, 17, channel->password);
    const ncUuid opId = channel->opId;
    std::vector<ncUuid> members;
    ChatDomain::Channel_GetMembers(channel, &members);
    const bool voice = (channel->voiceState == 2);
    ChatDomain::ChannelMng_Unlock(channelId);

    const uint8_t isPublic = (flags & 0x1) ? 0 : 1;

    if (msgType == 0x4032)
    {
        WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT out;
        out.msgIndex = msgIndex; out.result = (uint16_t)rc;
        out.channelId = channelId; out.isPublic = isPublic;
        out.password.copy(pwd); out.maxMember = maxMember;
        out.opGameUserId = opId.m_userId;
        FillJoinMembers(out, members);
        SendPkt(session, out);
    }
    else
    {
        WritePacket_S2C_JOIN_CHANNEL_RESULT out;
        out.msgIndex = msgIndex; out.result = (uint16_t)rc;
        out.channelId = channelId; out.isPublic = isPublic;
        out.password.copy(pwd); out.maxMember = maxMember;
        out.opGameUserId = opId.m_userId;
        FillJoinMembers(out, members);
        SendPkt(session, out);
    }
    if (rc == 0)
        ChatDomain::BroadcastUserJoined(channelId, flags, members, session->uuid, voice);
    return 0;
}

int ChattingPacketParserHandler::Recv_C2S_JOIN_CHANNEL(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_JOIN_CHANNEL pkt;
    if (!pkt.Read(buf)) return 1;
    return ProcessJoin(session, pkt.channelName, pkt.password, pkt.msgIndex, 0x400D, true);
}

int ChattingPacketParserHandler::Recv_C2S_JOIN_OPEN_CHANNEL(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_JOIN_OPEN_CHANNEL pkt;
    if (!pkt.Read(buf)) return 1;
    // Open channels are created on demand by the domain layer (AddAndLock2 /
    // AddAndLock(name, isPublic=1)).  The bridge returns the channel id.
    uint32_t channelId = 0;
    const int rc = ChatDomain::JoinOpenChannel(session->uuid, pkt.channelName,
                                               pkt.race, &channelId);
    WritePacket_S2C_JOIN_OPEN_CHANNEL_RESULT out;
    out.msgIndex = pkt.msgIndex;
    out.result = (uint16_t)rc;
    out.channelId = channelId;
    return SendPkt(session, out) ? 0 : 1;
}

namespace
{
    template <class PKT>
    static bool ValidCreateRequest(const PKT& pkt, Session* session)
    {
        if (pkt.race == 0x63) return false;
        if (session->race != 0xFFFF && pkt.race != session->race) return false;
        return true;
    }
}

int ChattingPacketParserHandler::Recv_C2S_CREATE_CHANNEL(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_CREATE_CHANNEL pkt;
    if (!pkt.Read(buf)) return 1;

    WritePacket_S2C_CREATE_CHANNEL_RESULT out;
    out.msgIndex = pkt.msgIndex;
    if (!ValidCreateRequest(pkt, session))
    {
        out.result = ChatResult::RACE_MISMATCH; out.channelId = 0;
        return SendPkt(session, out) ? 0 : 1;
    }
    if (Channel* existing = ChatDomain::ChannelMng_FindAndLock(pkt.channelName))
    {
        const uint32_t id = existing->channelId;
        ChatDomain::ChannelMng_Unlock(id);
        out.result = ChatResult::NAME_EXISTS; out.channelId = 0;
        return SendPkt(session, out) ? 0 : 1;
    }
    if (!ChatDomain::RequestCreateChannel(session->uuid, pkt.channelName,
                                          pkt.isPublic != 0, pkt.isVoice != 0,
                                          pkt.password, pkt.msgIndex,
                                          pkt.gameServerId, pkt.gameUserId, pkt.race,
                                          session->clientType, &out.channelId))
    {
        out.result = ChatResult::INTERNAL_FAILURE; out.channelId = 0;
    }
    else out.result = ChatResult::OK;
    return SendPkt(session, out) ? 0 : 1;
}

int ChattingPacketParserHandler::Recv_C2S_CREATE_AND_JOIN_CHANNEL(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_CREATE_AND_JOIN_CHANNEL pkt;
    if (!pkt.Read(buf)) return 1;

    if (!ValidCreateRequest(pkt, session))
    {
        WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT out;
        out.msgIndex = pkt.msgIndex; out.result = ChatResult::RACE_MISMATCH;
        return SendPkt(session, out) ? 0 : 1;
    }
    if (Channel* existing = ChatDomain::ChannelMng_FindAndLock(pkt.channelName))
    {
        ChatDomain::ChannelMng_Unlock(existing->channelId);
        WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT out;
        out.msgIndex = pkt.msgIndex; out.result = ChatResult::NAME_EXISTS;
        return SendPkt(session, out) ? 0 : 1;
    }
    uint32_t channelId = 0;
    if (!ChatDomain::RequestCreateChannel(session->uuid, pkt.channelName,
                                          pkt.isPublic != 0, pkt.isVoice != 0,
                                          pkt.password, pkt.msgIndex,
                                          pkt.gameServerId, pkt.gameUserId, pkt.race,
                                          session->clientType, &channelId))
    {
        WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT out;
        out.msgIndex = pkt.msgIndex; out.result = ChatResult::INTERNAL_FAILURE;
        return SendPkt(session, out) ? 0 : 1;
    }
    return ProcessJoin(session, pkt.channelName, pkt.password, pkt.msgIndex, 0x4032, true);
}

// ---------------------------------------------------------------------------
// §6.6 leave
// ---------------------------------------------------------------------------
int ChattingPacketParserHandler::LeaveChannel(Session* session, uint32_t channelId, ncUuid uuid)
{
    Channel* channel = ChatDomain::ChannelMng_FindAndLock(channelId);
    if (!channel) return 0;
    bool empty = false, opChanged = false;
    ChatDomain::LeaveChannel(channel, uuid, &empty, &opChanged);
    (void)opChanged;
    WritePacket_S2C_LEFT_CHANNEL out;
    out.recvGameUserId = uuid.m_userId;
    out.channelId = channelId;
    out.gameUserId = uuid.m_userId;
    out.newOpGameUserId = channel->opId.m_userId;
    std::vector<std::pair<ncUuid, std::wstring> > banned;
    ChatDomain::Channel_GetBanned(channel, &banned);
    out.banned.alloc((int)banned.size());
    for (size_t i = 0; i < banned.size(); ++i)
    {
        out.banned[(int)i].gameUserId = banned[i].first.m_userId;
        out.banned[(int)i].chatName.copy((wchar_t*)banned[i].second.c_str());
    }
    std::vector<ncUuid> members;
    ChatDomain::Channel_GetMembers(channel, &members);
    const uint32_t flags = channel->flags;
    ChatDomain::ChannelMng_Unlock(channelId);
    SendPkt(session, out);
    ChatDomain::BroadcastUserLeft(channelId, flags, members, uuid, ncUuid(0, 0));
    if (empty)
    {
        ChatDomain::ChannelMng_Remove(channelId);
        ChatDomain::ChannelMng_IncrementChannelDestroyed();
    }
    return 0;
}

int ChattingPacketParserHandler::Recv_C2S_LEAVE_CHANNEL(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_LEAVE_CHANNEL pkt;
    if (!pkt.Read(buf)) return 1;
    session->RemoveChannel(pkt.channelId);
    return LeaveChannel(session, pkt.channelId, session->uuid);
}

// ---------------------------------------------------------------------------
// §12 channel member / banned member queries
// ---------------------------------------------------------------------------
int ChattingPacketParserHandler::Recv_C2S_GET_CHANNEL_MEMBER(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_GET_CHANNEL_MEMBER pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_CHANNEL_MEMBER out;
    out.msgIndex = pkt.msgIndex;
    out.channelId = pkt.channelId;
    Channel* channel = ChatDomain::ChannelMng_FindAndLock(pkt.channelId);
    if (!channel)
    {
        // WritePacket_S2C_CHANNEL_MEMBER has no result field: an empty member
        // list is the failure indication (matches the original serializer).
        return SendPkt(session, out) ? 0 : 1;
    }
    out.opGameUserId = channel->opId.m_userId;
    std::vector<ncUuid> ids;
    ChatDomain::Channel_GetMembers(channel, &ids);
    out.member.alloc((int)ids.size());
    for (size_t i = 0; i < ids.size(); ++i)
    {
        User* u = ChatDomain::UserCache_GetUser(ids[i]);
        out.member[(int)i].gameUserId = ids[i].m_userId;
        out.member[(int)i].clientType = u ? u->clientType : 0;
        out.member[(int)i].chatName.copy(u ? u->chatName : L"");
        out.member[(int)i].playncName.copy(u ? u->playncName : L"");
    }
    ChatDomain::ChannelMng_Unlock(pkt.channelId);
    return SendPkt(session, out) ? 0 : 1;
}

int ChattingPacketParserHandler::Recv_C2S_GET_CHANNEL_BANNED_MEMBER(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_GET_CHANNEL_BANNED_MEMBER pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_CHANNEL_BANNED_MEMBER out;
    out.msgIndex = pkt.msgIndex;
    out.channelId = pkt.channelId;
    Channel* channel = ChatDomain::ChannelMng_FindAndLock(pkt.channelId);
    if (!channel) return SendPkt(session, out) ? 0 : 1;
    std::vector<std::pair<ncUuid, std::wstring> > banned;
    ChatDomain::Channel_GetBanned(channel, &banned);
    out.banned.alloc((int)banned.size());
    for (size_t i = 0; i < banned.size(); ++i)
    {
        out.banned[(int)i].gameUserId = banned[i].first.m_userId;
        out.banned[(int)i].chatName.copy((wchar_t*)banned[i].second.c_str());
    }
    ChatDomain::ChannelMng_Unlock(pkt.channelId);
    return SendPkt(session, out) ? 0 : 1;
}

// ---------------------------------------------------------------------------
// §12 ban / unban / operator / property / search
// ---------------------------------------------------------------------------
int ChattingPacketParserHandler::Recv_C2S_BAN_FROM_CHANNEL(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_BAN_FROM_CHANNEL pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_BAN_FROM_CHANNEL_RESULT out;
    out.msgIndex = pkt.msgIndex;
    Channel* channel = ChatDomain::ChannelMng_FindAndLock(pkt.channelId);
    if (!channel) out.result = ChatResult::CHANNEL_NOT_FOUND;
    else
    {
        const ncUuid target(pkt.gameServerId, pkt.bannedGameUserId);
        out.result = (uint16_t)ChatDomain::BanFromChannel(channel, session->uuid, target);
        ChatDomain::ChannelMng_Unlock(pkt.channelId);
    }
    return SendPkt(session, out) ? 0 : 1;
}

int ChattingPacketParserHandler::Recv_C2S_UNBAN_FROM_CHANNEL(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_UNBAN_FROM_CHANNEL pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_UNBAN_FROM_CHANNEL_RESULT out;
    out.msgIndex = pkt.msgIndex;
    Channel* channel = ChatDomain::ChannelMng_FindAndLock(pkt.channelId);
    if (!channel) out.result = ChatResult::CHANNEL_NOT_FOUND;
    else
    {
        const ncUuid target(pkt.gameServerId, pkt.unbannedGameUserId);
        out.result = (uint16_t)ChatDomain::UnbanFromChannel(channel, session->uuid, target);
        ChatDomain::ChannelMng_Unlock(pkt.channelId);
    }
    return SendPkt(session, out) ? 0 : 1;
}

int ChattingPacketParserHandler::Recv_C2S_CHANGE_CHANNEL_OPERATOR(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT out;
    out.msgIndex = pkt.msgIndex;
    Channel* channel = ChatDomain::ChannelMng_FindAndLock(pkt.channelId);
    if (!channel) out.result = ChatResult::CHANNEL_NOT_FOUND;
    else
    {
        const ncUuid newOp(pkt.gameServerId, pkt.newOpGameUserId);
        out.result = (uint16_t)ChatDomain::ChangeChannelOperator(channel, session->uuid, newOp);
        ChatDomain::ChannelMng_Unlock(pkt.channelId);
        if (out.result == 0) ChatDomain::BroadcastChannelOperatorChanged(pkt.channelId, newOp);
    }
    return SendPkt(session, out) ? 0 : 1;
}

int ChattingPacketParserHandler::Recv_C2S_CHANGE_CHANNEL_PROPERTY(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_CHANGE_CHANNEL_PROPERTY pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT out;
    out.msgIndex = pkt.msgIndex;
    Channel* channel = ChatDomain::ChannelMng_FindAndLock(pkt.channelId);
    if (!channel) out.result = ChatResult::CHANNEL_NOT_FOUND;
    else
    {
        out.result = (uint16_t)ChatDomain::ChangeChannelProperty(channel, session->uuid,
                         pkt.isPublic, pkt.password, pkt.maxMember, pkt.propertyFlag);
        if (out.result == 0)
            ChatDomain::BroadcastChannelPropertyChanged(pkt.channelId, pkt.isPublic,
                                                        pkt.password, pkt.maxMember, pkt.propertyFlag);
        ChatDomain::ChannelMng_Unlock(pkt.channelId);
    }
    return SendPkt(session, out) ? 0 : 1;
}

int ChattingPacketParserHandler::Recv_C2S_SEARCH_CHANNEL(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_SEARCH_CHANNEL pkt;
    if (!pkt.Read(buf)) return 1;
    std::vector<uint32_t> ids;
    ChatDomain::ChannelMng_Search(pkt.pattern, &ids);
    WritePacket_S2C_SEARCH_CHANNEL_RESULT out;
    out.msgIndex = pkt.msgIndex;
    const size_t begin = pkt.skipCount < ids.size() ? pkt.skipCount : ids.size();
    size_t end = begin + pkt.searchCount;
    if (end > ids.size()) end = ids.size();
    const int n = (int)(end - begin);
    out.matchCount = (uint16_t)n;
    out.channel.alloc(n);
    for (int i = 0; i < n; ++i)
    {
        Channel* c = ChatDomain::ChannelMng_FindAndLock(ids[begin + (size_t)i]);
        out.channel[i].name.copy(c ? c->channelName : L"");
        if (c) ChatDomain::ChannelMng_Unlock(ids[begin + (size_t)i]);
    }
    return SendPkt(session, out) ? 0 : 1;
}

// ---------------------------------------------------------------------------
// §7.1 papering — exact token-bucket algorithm from REPORT_chatlogic.md §7.1
// ---------------------------------------------------------------------------
bool ChattingPacketParserHandler::CheckChannelPapering(void* memberPtr, Session* session,
                                                        uint32_t now, bool& outNewBlock)
{
    ChannelMember* m = (ChannelMember*)memberPtr;
    outNewBlock = false;
    if (m->blockedTime != 0 && (uint32_t)(now - m->blockedTime) < s_channelBlockingTime)
        return true;                                            // A: channel block
    if (s_userPaperEnable && session->blockedTime != 0 &&
        (uint32_t)(now - session->blockedTime) < s_userBlockingTime)
        return true;                                            // B: user block

    const uint32_t elapsed = now - m->lastChatTime;              // C: refill
    m->lastChatTime = now;
    const uint32_t perUnit = s_channelPaperingTerm / (uint32_t)s_channelPaperingMax;
    if (perUnit > elapsed)
    {
        if (m->availableCount > 0) --m->availableCount;
    }
    else if (s_channelPaperingTerm <= elapsed)
    {
        m->availableCount = (uint8_t)s_channelPaperingMax;
    }
    else
    {
        for (uint32_t i = 1; i < (uint32_t)s_channelPaperingMax; ++i)
        {
            if (perUnit * i > elapsed) break;
            if (m->availableCount >= s_channelPaperingMax) break;
            ++m->availableCount;
        }
    }
    if (m->availableCount == 0)                                 // D: exhausted
    {
        outNewBlock = true;
        m->blockedTime = now;
        return true;
    }
    return false;
}

bool ChattingPacketParserHandler::CheckUserPapering(Session* session, uint32_t now, bool& outNewBlock)
{
    outNewBlock = false;
    if (session->blockedTime != 0 &&
        (uint32_t)(now - session->blockedTime) < s_userBlockingTime)
        return true;

    const uint32_t elapsed = now - session->lastChatTime;
    session->lastChatTime = now;
    const uint32_t perUnit = s_userPaperingTerm / (uint32_t)s_userPaperingMax;
    if (perUnit > elapsed)
    {
        if (session->availableCount > 0) --session->availableCount;
    }
    else if (s_userPaperingTerm <= elapsed)
    {
        session->availableCount = (uint8_t)s_userPaperingMax;
    }
    else
    {
        for (uint32_t i = 1; i < (uint32_t)s_userPaperingMax; ++i)
        {
            if (perUnit * i > elapsed) break;
            if (session->availableCount >= s_userPaperingMax) break;
            ++session->availableCount;
        }
    }
    if (session->availableCount == 0)
    {
        outNewBlock = true;
        session->blockedTime = now;
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// §7 chat pipeline (shared by C2S_CHANNEL_CHATTING and ..._EX)
// ---------------------------------------------------------------------------
namespace
{
    static int SendChatFailed(Session* s, uint32_t channelId, uint16_t cause, const wchar_t* text)
    {
        WritePacket_S2C_CHANNEL_CHATTING_FAILED out;
        out.gameUserID = s->uuid.m_userId;
        out.channelId = channelId;
        out.cause = cause;
        out.text.copy(text ? text : L"");
        return SendPkt(s, out) ? 0 : 1;
    }

    static int HandleChat(ChattingPacketParserHandler* handler, Session* session,
                          uint32_t channelId, uint8_t messageType, const wchar_t* text)
    {
        // 1) account-level chat permission
        if (!s_spammerProtectEnable && session->chattingAvailable != 1)
            return SendChatFailed(session, channelId, ChatResult::MUTED_BY_GM, text);

        // 2) resolve the sender (enriches the broadcast / spam report)
        User* user = ChatDomain::UserCache_FindAndLock(session->uuid);
        if (!user) { handler->KickSession(session, ChatResult::BAD_LOGIN_PACKET); return 0; }
        wchar_t gameName[65] = { 0 }, chatName[65] = { 0 }, playncName[65] = { 0 };
        wcscpy_s(gameName, 65, user->gameName);
        wcscpy_s(chatName, 65, user->chatName);
        wcscpy_s(playncName, 65, user->playncName);
        const uint64_t dbCharId = user->dbCharacterID;
        const uint32_t gameID = user->gameID;
        (void)gameName; (void)chatName; (void)playncName; (void)dbCharId; (void)gameID;
        ChatDomain::UserCache_Unlock(session->uuid);

        // 3) resolve the channel
        Channel* channel = ChatDomain::ChannelMng_FindAndLock(channelId);
        if (!channel) { handler->KickSession(session, ChatResult::BAD_LOGIN_PACKET); return 0; }
        if (!channel->broadcast)
        {
            ChatDomain::ChannelMng_Unlock(channelId);
            return SendChatFailed(session, channelId, ChatResult::CHANNEL_NOT_CHAT_ENABLED, text);
        }
        if (s_spammerProtectEnable && (channel->flags & 0x10) == 0 &&
            session->chattingAvailable != 1)
        {
            ChatDomain::ChannelMng_Unlock(channelId);
            return SendChatFailed(session, channelId, ChatResult::MUTED_BY_GM, text);
        }

        // 4) membership
        ChannelMember* member = ChatDomain::Channel_FindMember(channel, session->uuid);
        if (!member)
        {
            ChatDomain::ChannelMng_Unlock(channelId);
            handler->KickSession(session, ChatResult::BAD_LOGIN_PACKET);
            return 0;
        }

        // 5) rate limiting for normal chat only
        if (messageType == 0)
        {
            const uint32_t now = GetTickCount();
            bool newBlock = false;
            if (handler->CheckChannelPapering(member, session, now, newBlock))
            {
                ChatDomain::ChannelMng_Unlock(channelId);
                if (newBlock) handler->KickSession(session, ChatResult::PAPERING);
                else SendChatFailed(session, channelId, ChatResult::PAPERING, text);
                return 0;
            }
            if (s_userPaperEnable && handler->CheckUserPapering(session, now, newBlock))
            {
                ChatDomain::ChannelMng_Unlock(channelId);
                if (newBlock) handler->KickSession(session, ChatResult::PAPERING);
                else SendChatFailed(session, channelId, ChatResult::PAPERING, text);
                return 0;
            }
            if (now - member->blockedTimeByGM < member->blockingTimeByGM)
            {
                ChatDomain::ChannelMng_Unlock(channelId);
                return SendChatFailed(session, channelId, ChatResult::CHANNEL_GM_MUTE, text);
            }
            if (channel->chatGuard.IsChatBusy(now))
            {
                ChatDomain::ChannelMng_Unlock(channelId);
                return SendChatFailed(session, channelId, ChatResult::CHANNEL_BUSY, text);
            }
        }
        ChatDomain::ChannelMng_Unlock(channelId);

        // 8) counters + broadcast
        ChatDomain::ChannelMng_IncrementChatting();
        channel = ChatDomain::ChannelMng_FindAndLock(channelId);
        if (!channel) return 0;
        std::vector<ncUuid> members;
        ChatDomain::Channel_GetMembers(channel, &members);
        channel->chatGuard.Add(GetTickCount());
        ChatDomain::ChannelMng_Unlock(channelId);
        ChatDomain::BroadcastChannelChatting(channelId, members, session->uuid, messageType, text);

        // 9) optional spam reporting
        if (s_userSpamReportingEnable)
        {
            User* user2 = ChatDomain::UserCache_FindAndLock(session->uuid);
            if (user2)
            {
                ChatDomain::SendUserSpamReport(session, user2, text);
                ChatDomain::UserCache_Unlock(session->uuid);
            }
        }
        return 0;
    }
}

int ChattingPacketParserHandler::Recv_C2S_CHANNEL_CHATTING(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_CHANNEL_CHATTING pkt;
    if (!pkt.Read(buf)) return 1;
    LogWriteA(LOG_LEVEL_TRACE, "Recv C2S_CHANNEL_CHATTING: channelId(%u), messageType(%u)",
              pkt.channelId, (unsigned)pkt.messageType);
    return HandleChat(this, session, pkt.channelId, pkt.messageType, pkt.text);
}

int ChattingPacketParserHandler::Recv_C2S_CHANNEL_CHATTING_EX(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_CHANNEL_CHATTING_EX pkt;
    if (!pkt.Read(buf)) return 1;
    return HandleChat(this, session, pkt.channelId, pkt.messageType, pkt.text);
}

// ---------------------------------------------------------------------------
// §10 spam report
// ---------------------------------------------------------------------------
int ChattingPacketParserHandler::Recv_C2S_SPAMMER_REGIST(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_SPAMMER_REGIST pkt;
    if (!pkt.Read(buf)) return 1;
    ChatDomain::QueueSpamReport(session, pkt.spammerChatName, pkt.reason, pkt.message);
    WritePacket_S2C_SPAMMER_REGIST_RESULT out;
    out.msgIndex = pkt.msgIndex;
    out.result = ChatResult::OK;
    return SendPkt(session, out) ? 0 : 1;
}

// ---------------------------------------------------------------------------
// §8 voice chat handlers
// ---------------------------------------------------------------------------
int ChattingPacketParserHandler::Recv_C2S_ACTIVATE_VOICECHAT(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_ACTIVATE_VOICECHAT pkt;
    if (!pkt.Read(buf)) return 1;

    uint32_t applied = pkt.maxSpeaker, result = 0;
    const bool ok = ChatDomain::Voice_Activate(pkt.channelId, pkt.transportType,
                                               pkt.maxSpeaker, pkt.muteType, &applied, &result);
    if (!ok) result = ChatResult::INTERNAL_FAILURE;

    WritePacket_S2C_ACTIVATE_VOICECHAT_RESULT out;
    out.msgIndex = pkt.msgIndex; out.channelId = pkt.channelId;
    out.result = result; out.transportType = pkt.transportType;
    out.maxSpeaker = applied; out.muteType = pkt.muteType;
    SendPkt(session, out);
    if (ok)
        ChatDomain::BroadcastVoiceActivated(pkt.channelId, session->uuid, result,
                                            pkt.transportType, applied, pkt.muteType);
    return 0;
}

int ChattingPacketParserHandler::Recv_C2S_DEACTIVATE_VOICECHAT(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_DEACTIVATE_VOICECHAT pkt;
    if (!pkt.Read(buf)) return 1;
    uint32_t result = 0;
    const bool ok = ChatDomain::Voice_Deactivate(pkt.channelId, &result);
    if (!ok) result = ChatResult::INTERNAL_FAILURE;
    WritePacket_S2C_DEACTIVATE_VOICECHAT_RESULT out;
    out.msgIndex = pkt.msgIndex; out.channelId = pkt.channelId; out.result = result;
    SendPkt(session, out);
    if (ok) ChatDomain::BroadcastVoiceDeactivated(pkt.channelId, session->uuid, result);
    return 0;
}

int ChattingPacketParserHandler::Recv_C2S_START_VOICECHAT(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_START_VOICECHAT pkt;
    if (!pkt.Read(buf)) return 1;
    uint32_t srcId = 0, result = 0;
    char rendezvous[64] = { 0 }, relay[64] = { 0 }, authKey[64] = { 0 };
    uint16_t rendezvousPort = 0, relayPort = 0;
    uint8_t mute = 0;
    const bool ok = ChatDomain::Voice_Start(pkt.channelId, session->uuid, &srcId, &result,
                        rendezvous, (uint16_t)sizeof(rendezvous), &rendezvousPort,
                        relay, (uint16_t)sizeof(relay), &relayPort,
                        authKey, (uint16_t)sizeof(authKey), &mute);
    if (!ok) result = ChatResult::INTERNAL_FAILURE;
    WritePacket_S2C_START_VOICECHAT_RESULT out;
    out.msgIndex = pkt.msgIndex; out.channelId = pkt.channelId; out.result = result;
    out.rendezvousServerAddr.copy(rendezvous);
    out.rendezvousServerPort = rendezvousPort;
    out.relayServerAddr.copy(relay);
    out.relayServerPort = relayPort;
    out.authKey.copy(authKey);
    out.roomId = pkt.channelId; out.srcId = srcId; out.mute = mute;
    SendPkt(session, out);
    if (ok) ChatDomain::BroadcastVoiceStarted(pkt.channelId, session->uuid, srcId, mute);
    return 0;
}

int ChattingPacketParserHandler::Recv_C2S_STOP_VOICECHAT(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_STOP_VOICECHAT pkt;
    if (!pkt.Read(buf)) return 1;
    uint32_t result = 0;
    const bool ok = ChatDomain::Voice_Stop(pkt.channelId, session->uuid, &result);
    if (!ok) result = ChatResult::INTERNAL_FAILURE;
    WritePacket_S2C_STOP_VOICECHAT_RESULT out;
    out.msgIndex = pkt.msgIndex; out.channelId = pkt.channelId; out.result = result;
    SendPkt(session, out);
    if (ok) ChatDomain::BroadcastVoiceStopped(pkt.channelId, session->uuid);
    return 0;
}

int ChattingPacketParserHandler::Recv_C2S_MUTE_USER(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_MUTE_USER pkt;
    if (!pkt.Read(buf)) return 1;
    const ncUuid target(session->gameServerID, pkt.gameUserId);
    uint32_t result = 0;
    const bool ok = ChatDomain::Voice_Mute(pkt.channelId, session->uuid, target, &result);
    if (!ok) result = ChatResult::INTERNAL_FAILURE;
    WritePacket_S2C_MUTE_USER_RESULT out;
    out.msgIndex = pkt.msgIndex; out.channelId = pkt.channelId;
    out.gameUserId = pkt.gameUserId; out.result = result;
    SendPkt(session, out);
    if (ok) ChatDomain::BroadcastUserMuted(pkt.channelId, session->uuid, target);
    return 0;
}

int ChattingPacketParserHandler::Recv_C2S_UNMUTE_USER(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_UNMUTE_USER pkt;
    if (!pkt.Read(buf)) return 1;
    const ncUuid target(session->gameServerID, pkt.gameUserId);
    uint32_t result = 0;
    const bool ok = ChatDomain::Voice_Unmute(pkt.channelId, session->uuid, target, &result);
    if (!ok) result = ChatResult::INTERNAL_FAILURE;
    WritePacket_S2C_UNMUTE_USER_RESULT out;
    out.msgIndex = pkt.msgIndex; out.channelId = pkt.channelId;
    out.gameUserId = pkt.gameUserId; out.result = result;
    SendPkt(session, out);
    if (ok) ChatDomain::BroadcastUserUnmuted(pkt.channelId, session->uuid, target);
    return 0;
}

int ChattingPacketParserHandler::Recv_C2S_CHANGE_VOICECHAT_PROPERTY(Session* session, const unsigned char* buf)
{
    ReadPacket_C2S_CHANGE_VOICECHAT_PROPERTY pkt;
    if (!pkt.Read(buf)) return 1;
    uint32_t applied = pkt.maxSpeaker, result = 0;
    const bool ok = ChatDomain::Voice_ChangeProperty(pkt.channelId, pkt.maxSpeaker,
                        pkt.muteType, pkt.propertyFlag, &applied, &result);
    if (!ok) result = ChatResult::INTERNAL_FAILURE;
    WritePacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT out;
    out.msgIndex = pkt.msgIndex; out.result = (uint16_t)result;
    SendPkt(session, out);
    if (ok)
        ChatDomain::BroadcastVoicePropertyChanged(pkt.channelId, session->uuid,
                                                  applied, pkt.muteType, pkt.propertyFlag);
    return 0;
}
