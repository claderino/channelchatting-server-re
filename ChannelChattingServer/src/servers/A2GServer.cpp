// ============================================================================
// servers/A2GServer.cpp — game-server link (REPORT_interserver.md §2).
//
//   G2A_GAME_SERVER_ID(1) -> validate/register, reply A2G_PROTOCOL_VERSION(7)
//   G2A_KEEP_ALIVE(2)     -> refresh framework timeout
//   G2A_*_RESULT(0x4004/0x4009) -> correlate pending login / guild requests
//   G2A_LOGOUT_NOTIFY(5) / G2A_CHATTING_AVAILABLE(6) -> AccountServer shims
//
// Wire format: u16 length | u16 type | payload (Packets.h).  Sessions are
// held in the static map<uint64, GameServerSession*> keyed by the u32 ServerId.
// The overwrite / force-disconnect policy follows GAME_SERVER_CONNECTION_RULE.
//
// EXTERN DEPENDENCIES (declared locally, defined by the chat/protocol agent):
//   AccountServer::AuthenticateUserResult / KickUser / ChangeChattingAvailable
//     (declared on AccountServer in Servers.h; report §2.5, §2.7)
//   A2GInterop::{ChattingHandler_AuthenticateUserResult, FindUserSession,
//     ReleaseUserSession, CreateGuildChannel, JoinGuildChannel,
//     SendGuildCreateFail, SendGuildJoinFail}
// ============================================================================
#include "Servers.h"
#include "../protocol/Packets.h"
#include "../util/Log.h"
#include "../util/Config.h"
#include <cwchar>
#include <list>
#include <mutex>

// ---------------------------------------------------------------------------
// Extern shims — the chat module owns these objects; we only name them here.
// ---------------------------------------------------------------------------
namespace A2GInterop
{
    // Login completion bridge exported by the protocol agent
    // (ChattingPacketParserHandler.h:66).  It performs the
    // LoginReqSessionMng::FindAndLock / Remove / Unlock sequence and the
    // AccountServer::AuthenticateUserResult call of report §2.5 internally.
    extern bool ChattingHandler_AuthenticateUserResult(uint64_t gameServerID, uint64_t gameUserID,
                    uint32_t result, uint32_t race, uint32_t chattingAvailable,
                    uint64_t dbCharacterID, uint64_t externalAccountId);

    // SessionMng (report §2.6): locate the still-connected account session.
    extern void* FindUserSession(uint64_t serverId, uint64_t userId);          // -> Session*, retained
    extern void  ReleaseUserSession(void* session);

    // Completion callbacks.
    extern int   CreateGuildChannel(uint64_t serverId, uint64_t userId, const void* req);   // ControlClient::CREATE_GUILD_CHANNEL
    extern int   JoinGuildChannel(uint64_t serverId, uint64_t userId, const void* req);     // ChattingPacketParserHandler::JoinGuildChannel

    // Async failure delivery (msgType==0x4032 => CREATE_AND_JOIN result).
    extern void  SendGuildCreateFail(void* session, int msgId, int result, int msgType);
    extern void  SendGuildJoinFail(void* session, int msgId, int result, int msgType);
}

namespace {
    // Mirrors GUILD_CHANNEL_CREATE_REQ / GUILD_CHANNEL_JOIN_REQ (Domain.h:580/594)
    // and the timeout-carrying Job (Domain.h:218-234).  Domain.h itself is not
    // includable here (it redefines ncUuid and lacks <list>), so we mirror the
    // POD fields verbatim.
    struct GuildCreateReq
    {
        wchar_t channelName[64]; uint8_t isPublic; wchar_t password[16];
        int32_t maxMember, msgId, msgType; uint32_t race;
    };
    struct GuildJoinReq
    {
        wchar_t channelName[64]; wchar_t password[16]; int32_t msgId, msgType;
    };
    struct PendingCreate { ncUuid uuid; Session* session; GuildCreateReq req; unsigned long reqTime; };
    struct PendingJoin  { ncUuid uuid; Session* session; GuildJoinReq  req; unsigned long reqTime; };

    std::list<PendingCreate> g_createReqs;
    std::list<PendingJoin>   g_joinReqs;
    std::mutex               g_reqLock;
    const unsigned long      GUILD_REQ_TIMEOUT_MS = 30000;   // [inferred] Job expiry

    bool SameUuid(const ncUuid& a, uint64_t sid, uint64_t uid)
    { return a.GetServerId() == sid && a.GetUserId() == uid; }

    int LocalType(const unsigned char* buf) { return (int16_t)((uint16_t)buf[2] | ((uint16_t)buf[3] << 8)); }

    template <class... Args>
    void LogA2GSend(int type, uint32_t serverId, const wchar_t* fmt, Args... args)
    {
        wchar_t msg[1024];
        swprintf_s(msg, 1024, fmt, args...);
        LogWriteW(LOG_LEVEL_INFO, L"A2G(type=%d, gs=%u) %s", type, serverId, msg);
    }
}

static A2GServer* g_a2gServer = nullptr;

A2GServer::A2GServer(uint16_t port, int32_t maxSessions, int32_t recvBuf, int32_t sendBuf)
    : ListenerServer(port, maxSessions, recvBuf, sendBuf)
{
    g_a2gServer = this;
    m_timeoutMs = 180000;                       // ServerTemplate(pool,180000,0), report §2.3

    GAME_SERVER_CONNECTION_RULE_CONFIG rule{};
    auto& cfg = ChannelChattingServerConfigParser::GetInstance();
    if (cfg.GetGameServerConnectionRuleConfig(rule) && rule.enable)
    {
        mUseConnectionOverwrite       = rule.connectionOverwrite ? 1 : 0;
        mUseForceDisconnect           = rule.connectionForceDisconnect ? 1 : 0;
        mIsConnectionDetailLogEnable  = rule.detailLogEnable ? 1 : 0;
        LogWriteW(LOG_LEVEL_INFO, L"A2GServer: ConnectionRule enabled (overwrite=%d force=%d detail=%d)",
                  mUseConnectionOverwrite, mUseForceDisconnect, mIsConnectionDetailLogEnable);
    }
    else
        LogWriteW(LOG_LEVEL_INFO, L"A2GServer: ConnectionRule disabled");
    LogInfoA("A2GServer::NEW succeeded");
}

A2GServer::~A2GServer()
{
    if (g_a2gServer == this) g_a2gServer = nullptr;
}

A2GServer* A2GServer::GetInstance() { return g_a2gServer; }

// ---------------------------------------------------------------------------
// Session bookkeeping
// ---------------------------------------------------------------------------
static CRITICAL_SECTION g_gsLock;
static bool             g_gsLockInit = false;
static std::map<uint64_t, GameServerSession*> g_gameServer;

static void EnsureGsLock()
{
    if (!g_gsLockInit) { InitializeCriticalSection(&g_gsLock); g_gsLockInit = true; }
}

void A2GServer::DumpCurrentList()
{
    if (g_gameServer.empty()) { LogInfoA("[A2GServer::dumpCurrentList] Current GameServer Empty"); return; }
    for (const auto& kv : g_gameServer)
        LogInfoA("[A2GServer::dumpCurrentList] Current GameServer ids[%llu]::%u", kv.first, kv.second->ServerId);
}

bool A2GServer::AddGameServer(GameServerSession* gs)
{
    if (!gs) { LogErrorA("[A2GServer::AddGameServer] argument is null"); return false; }
    EnsureGsLock();
    EnterCriticalSection(&g_gsLock);
    DumpCurrentList();
    const uint64_t key = (uint64_t)gs->ServerId;
    auto it = g_gameServer.find(key);
    if (it != g_gameServer.end())
    {
        if (mUseConnectionOverwrite == 1)
        {
            LogWriteW(LOG_LEVEL_DEBUG, L"Overwrite ON  : Try AddGameServer GameServerId[%u]", gs->ServerId);
            GameServerSession* old = it->second;
            if (old && !old->GetDisconnected() && old->conn)
            {
                old->conn->closing = true;
                shutdown(old->conn->sock, SD_BOTH);
                closesocket(old->conn->sock);
                old->conn->sock = INVALID_SOCKET;
            }
            LogInfoA("try Remove GameServer(%u)", old ? old->ServerId : 0);
            RemoveGameServer(old ? old->ServerId : 0);
            DumpCurrentList();
        }
        else
        {
            LogWriteW(LOG_LEVEL_DEBUG, L"Overwrite OFF : Try AddGameServer GameServerId[%u]", gs->ServerId);
            DumpCurrentList();
            LeaveCriticalSection(&g_gsLock);
            return false;
        }
    }
    gs->Retain();                         // map owns one reference
    gs->mUseForceDisconnect = mUseForceDisconnect;
    LogInfoA("Insert GameServer(%u)", gs->ServerId);
    g_gameServer[key] = gs;
    LeaveCriticalSection(&g_gsLock);
    return true;
}

GameServerSession* A2GServer::FindGameServer(uint64_t id)
{
    EnsureGsLock();
    EnterCriticalSection(&g_gsLock);
    auto it = g_gameServer.find(id);
    if (it == g_gameServer.end()) { LeaveCriticalSection(&g_gsLock); return nullptr; }
    GameServerSession* s = it->second;
    s->Retain();
    LeaveCriticalSection(&g_gsLock);
    return s;
}

void A2GServer::RemoveGameServer(uint32_t id)
{
    EnsureGsLock();
    EnterCriticalSection(&g_gsLock);
    auto it = g_gameServer.find((uint64_t)id);
    if (it != g_gameServer.end())
    {
        GameServerSession* s = it->second;
        g_gameServer.erase(it);
        if (s) s->Release();
        LogInfoA("RemoveGameServer removed id::%u", id);
    }
    LeaveCriticalSection(&g_gsLock);
}

// ---------------------------------------------------------------------------
// Listener hooks
// ---------------------------------------------------------------------------
void A2GServer::OnConnected(ServerConnection* c)
{
    auto* gs = new GameServerSession(c);
    gs->Retain();                         // connection owns one reference
    c->appData = gs;
    LogInfoA("A2GServer: GameServer connected from %s:%u", c->peerIp, c->peerPort);
}

void A2GServer::OnDisconnected(ServerConnection* c)
{
    auto* gs = static_cast<GameServerSession*>(c->appData);
    if (!gs) return;
    c->appData = nullptr;
    uint32_t id = gs->ServerId;
    if (id != 0) RemoveGameServer(id);
    gs->SetDisconnected();
    LogInfoA("(GS<->CC)GameServer Disconnected : serverId(%u)", id);
    gs->Release();
}

void A2GServer::OnFrame(ServerConnection* c, const unsigned char* buf, int len)
{
    (void)len;
    auto* gs = static_cast<GameServerSession*>(c->appData);
    A2GServer* self = GetInstance();
    if (!self || !gs)
    {
        if (gs && gs->conn) { gs->conn->closing = true; shutdown(gs->conn->sock, SD_BOTH); }
        LogErrorA("A2GServer is nullptr!");
        return;
    }
    int result = 0;
    switch (LocalType(buf))
    {
    case 0x0001: result = self->Recv_G2A_GAME_SERVER_ID(gs, buf);                  break;
    case 0x0002: result = self->Recv_G2A_KEEP_ALIVE(gs, buf);                      break;
    case 0x0005: result = self->Recv_G2A_LOGOUT_NOTIFY(gs, buf);                   break;
    case 0x0006: result = self->Recv_MSG_G2A_CHATTING_AVAILABLE(gs, buf);          break;
    case 0x4004: result = self->Recv_G2A_AUTHENTICATE_USER_RESULT(gs, buf);        break;
    case 0x4009: result = self->Recv_G2A_AUTHENTICATE_GUILD_RESULT(gs, buf);       break;
    default: break;   // unknown types silently ignored (report §2.3)
    }
    if (result != 0)
        LogWriteW(LOG_LEVEL_ERROR, L"(GS->CC:%d) ProcessPacket Err(%d)", LocalType(buf), result);
}

// ---------------------------------------------------------------------------
// G2A receive handlers
// ---------------------------------------------------------------------------
int A2GServer::Recv_G2A_GAME_SERVER_ID(GameServerSession* gs, const unsigned char* buf)
{
    ReadPacket_G2A_GAME_SERVER_ID pkt;
    if (!pkt.Read(buf))
    {
        LogErrorA("(GS->CC:SERVER_REG) Failed to read packet(type:%d)", LocalType(buf));
        if (gs && gs->conn) { gs->ServerId = 0; gs->conn->closing = true; shutdown(gs->conn->sock, SD_BOTH); }
        return 1;
    }
    LogA2GSend(0x0001, pkt.gameServerID, L"Notify Game Server ID");
    if (pkt.gameServerID == 0)
    {
        // GameServerSession::Disconnect(): only closes socket when ForceDisconnect ON.
        if (!gs->mUseForceDisconnect)
            LogInfoA("ForceDisconnect DISABLED");
        else if (gs->conn)
        {
            gs->conn->closing = true;
            shutdown(gs->conn->sock, SD_BOTH);
            closesocket(gs->conn->sock);
            gs->conn->sock = INVALID_SOCKET;
        }
        LogErrorA("(GS->CC) Invalid Game Server ID: %u", pkt.gameServerID);
        return 0;
    }
    gs->ServerId = pkt.gameServerID;
    gs->GameId = pkt.gameID;
    if (!AddGameServer(gs))
    {
        LogErrorA("(GS->CC:SERVER_REG) Already Game Server ID: %u", pkt.gameServerID);
        if (gs->conn) { gs->ServerId = 0; gs->conn->closing = true; shutdown(gs->conn->sock, SD_BOTH); }
        return 1;
    }
    if (Send_A2G_PROTOCOL_VERSION(gs) != 0)
    {
        LogErrorA("(GS->CC:SERVER_REG) Fail to send protocol version");
        if (gs->conn) { gs->ServerId = 0; gs->conn->closing = true; shutdown(gs->conn->sock, SD_BOTH); }
        return 0;
    }
    LogWriteW(LOG_LEVEL_DEBUG, L"(GS->CC:SERVER_REG) GameServer Connected : gameId(%u), gameServerId(%u)",
              pkt.gameID, pkt.gameServerID);
    return 0;
}

int A2GServer::Recv_G2A_KEEP_ALIVE(GameServerSession*, const unsigned char*)
{
    // The framework's ReceiveDataHandler refreshes the 180 s timeout; here we
    // only emit the detail log.  Original: DEBUG if detail log enabled, TRACE else.
    LogWriteW(mIsConnectionDetailLogEnable ? LOG_LEVEL_DEBUG : LOG_LEVEL_TRACE,
              L"Recv_G2A_KEEP_ALIVE");
    return 0;
}

int A2GServer::Recv_G2A_LOGOUT_NOTIFY(GameServerSession* gs, const unsigned char* buf)
{
    ReadPacket_G2A_LOGOUT_NOTIFY pkt;
    if (!pkt.Read(buf)) { LogWriteW(LOG_LEVEL_DEBUG, L"Failed to read packet(type:%d)", LocalType(buf)); return 1; }
    LogA2GSend(0x0005, gs->ServerId, L"Notify Logout");
    if (!pkt.characterName || !wcslen(pkt.characterName) || !gs->ServerId || !gs->GameId) return 3;
    wchar_t key[65];
    swprintf_s(key, 65, L"%s@%u.%u", (const wchar_t*)pkt.characterName, gs->ServerId, gs->GameId);
    LogWriteW(LOG_LEVEL_DEBUG, L"Notify Logout : %s", key);
    AccountServer::KickUser(key);
    return 0;
}

int A2GServer::Recv_MSG_G2A_CHATTING_AVAILABLE(GameServerSession* gs, const unsigned char* buf)
{
    ReadPacket_G2A_CHATTING_AVAILABLE pkt;
    if (!pkt.Read(buf)) { LogWriteW(LOG_LEVEL_DEBUG, L"Failed to read packet(type:%d)", LocalType(buf)); return 1; }
    LogA2GSend(0x0006, gs->ServerId, L"Change Chatting Available %s", (const wchar_t*)pkt.characterName);
    const uint32_t serverId = gs->ServerId, gameId = gs->GameId;
    if (!pkt.characterName || !wcslen(pkt.characterName) || !serverId || !gameId) return 3;
    wchar_t key[65];
    swprintf_s(key, 65, L"%s@%u.%u", (const wchar_t*)pkt.characterName, serverId, gameId);
    AccountServer::ChangeChattingAvailable(key, (int)pkt.available);
    return 0;
}

int A2GServer::Recv_G2A_AUTHENTICATE_USER_RESULT(GameServerSession* gs, const unsigned char* buf)
{
    ReadPacket_G2A_AUTHENTICATE_USER_RESULT pkt;
    if (!pkt.Read(buf)) { LogWriteW(LOG_LEVEL_DEBUG, L"Failed to read packet(type:%d)", LocalType(buf)); return 1; }
    LogA2GSend(0x4004, gs->ServerId, L"Result authenticate");
    const ncUuid uuid(pkt.gameServerId, pkt.gameUserId);
    // Report §2.5: LoginReqSessionMng lookup -> AccountServer::AuthenticateUserResult.
    // The protocol agent exposes that whole sequence as this bridge function.
    if (!A2GInterop::ChattingHandler_AuthenticateUserResult(
            uuid.GetServerId(), uuid.GetUserId(), pkt.result, pkt.race,
            pkt.available, pkt.dbCharacterId, pkt.externalAccountId))
        LogWriteW(LOG_LEVEL_DEBUG, L"Recv authenticated result but session deleted uuid(%llu,%llu)",
                  uuid.GetServerId(), uuid.GetUserId());
    return 0;
}

int A2GServer::Recv_G2A_AUTHENTICATE_GUILD_RESULT(GameServerSession* gs, const unsigned char* buf)
{
    ReadPacket_G2A_AUTHENTICATE_GUILD_RESULT pkt;
    if (!pkt.Read(buf)) { LogWriteW(LOG_LEVEL_DEBUG, L"Failed to read packet(type:%d)", LocalType(buf)); return 1; }
    LogA2GSend(0x4009, gs->ServerId, L"Result authenticate guild");
    const ncUuid uuid(pkt.gameServerId, pkt.gameUserId);

    void* user = A2GInterop::FindUserSession(uuid.GetServerId(), uuid.GetUserId());
    if (!user) return 0;                       // user already gone
    const wchar_t* name = (const wchar_t*)pkt.channelName;

    if (pkt.cause == 3)                        // CREATE
    {
        GuildCreateReq req{};
        {
            std::lock_guard<std::mutex> lk(g_reqLock);
            auto it = g_createReqs.begin();
            for (; it != g_createReqs.end(); ++it)
                if (SameUuid(it->uuid, uuid.GetServerId(), uuid.GetUserId()) && it->req.channelName[0] &&
                    wcscmp(it->req.channelName, name) == 0) break;
            if (it == g_createReqs.end()) { A2GInterop::ReleaseUserSession(user); return 0; }
            req = it->req;
            g_createReqs.erase(it);            // Take() removes the pending request
        }
        if (pkt.result == 0) return A2GInterop::CreateGuildChannel(uuid.GetServerId(), uuid.GetUserId(), &req);
        LogWriteW(LOG_LEVEL_ERROR, L"Create Fail(%d). no guild member:uuid(%llu,%llu),channelName(%s)",
                  pkt.result, uuid.GetServerId(), uuid.GetUserId(), name);
        A2GInterop::SendGuildCreateFail(user, req.msgId, (int)pkt.result, req.msgType);
        return (int)pkt.result;
    }
    if (pkt.cause == 4)                        // JOIN
    {
        GuildJoinReq req{};
        {
            std::lock_guard<std::mutex> lk(g_reqLock);
            auto it = g_joinReqs.begin();
            for (; it != g_joinReqs.end(); ++it)
                if (SameUuid(it->uuid, uuid.GetServerId(), uuid.GetUserId()) && it->req.channelName[0] &&
                    wcscmp(it->req.channelName, name) == 0) break;
            if (it == g_joinReqs.end()) { A2GInterop::ReleaseUserSession(user); return 0; }
            req = it->req;
            g_joinReqs.erase(it);
        }
        if (pkt.result == 0) return A2GInterop::JoinGuildChannel(uuid.GetServerId(), uuid.GetUserId(), &req);
        LogWriteW(LOG_LEVEL_DEBUG, L"Join Fail(%d). no guild member:uuid(%llu,%llu),channelName(%s)",
                  pkt.result, uuid.GetServerId(), uuid.GetUserId(), name);
        A2GInterop::SendGuildJoinFail(user, req.msgId, (int)pkt.result, req.msgType);
        return (int)pkt.result;
    }
    A2GInterop::ReleaseUserSession(user);
    return -1;
}

// ---------------------------------------------------------------------------
// A2G send helpers (report §2.3/§2.5/§2.6)
// ---------------------------------------------------------------------------
int A2GServer::Send_A2G_PROTOCOL_VERSION(GameServerSession* gs)
{
    WritePacket_A2G_PROTOCOL_VERSION pkt;
    pkt.protocolVersion = 0x00010001;         // minor=1 << 16 | major=1 => pv1.1
    if (gs->GetDisconnected() || !gs->conn) return 5;
    if (!SendPacket(gs->conn, pkt)) return 5;
    LogA2GSend(0x0007, gs->ServerId, L"Protocol version, pv1.1");
    return 0;
}

int A2GServer::Send_A2G_AUTHENTICATE(GameServerSession* gs, const wchar_t* name,
                                     ncUuid uuid, int cause, bool guild)
{
    if (gs->GetDisconnected() || !gs->conn || !name) return 5;
    if (!guild)
    {
        WritePacket_A2G_AUTHENTICATE_USER pkt;
        pkt.characterName.copy(name);
        pkt.gameServerId = uuid.GetServerId();
        pkt.gameUserId = uuid.GetUserId();
        pkt.cause = (uint32_t)cause;
        if (!SendPacket(gs->conn, pkt)) return 5;
        LogA2GSend(0x4003, gs->ServerId, L"Send authenticate, uuid(%llu,%llu)", uuid.GetServerId(), uuid.GetUserId());
    }
    else
    {
        WritePacket_A2G_AUTHENTICATE_GUILD pkt;
        pkt.channelName.copy(name);
        pkt.gameServerId = uuid.GetServerId();
        pkt.gameUserId = uuid.GetUserId();
        pkt.cause = (uint32_t)cause;
        if (!SendPacket(gs->conn, pkt)) return 5;
        LogA2GSend(0x4008, gs->ServerId, L"Send authenticate guild, uuid(%llu,%llu)", uuid.GetServerId(), uuid.GetUserId());
    }
    return 0;
}

bool A2GServer::RequestAuthentication(uint64_t gameServerId, ncUuid uuid, const wchar_t* fullCharName)
{
    A2GServer* self = GetInstance();
    if (!self || !fullCharName) return false;
    GameServerSession* gs = self->FindGameServer(gameServerId);
    if (!gs) { LogErrorA("Can not find the Game server(%I64d)", (long long)gameServerId); return false; }
    const wchar_t* at = wcschr(fullCharName, L'@');
    if (!at) { gs->Release(); return false; }
    const size_t len = (size_t)(at - fullCharName);
    wchar_t name[256] = L"";
    wcsncpy_s(name, 256, fullCharName, len);
    const int rc = self->Send_A2G_AUTHENTICATE(gs, name, uuid, 1, false);
    if (rc != 0)
        LogWriteW(LOG_LEVEL_DEBUG, L"Send A2G_AUTHENTICATE_USER Fail:name(%s),gameServerId(%u)", name, gameServerId);
    gs->Release();
    return rc == 0;
}

bool A2GServer::RequestGuildAuthentication(uint64_t gameServerId, ncUuid uuid,
                                           const wchar_t* channelName, int cause)
{
    A2GServer* self = GetInstance();
    if (!self || !channelName) return false;
    GameServerSession* gs = self->FindGameServer(gameServerId);
    if (!gs) { LogErrorA("Can not find the Game server(%I64d)", (long long)gameServerId); return false; }
    const int rc = self->Send_A2G_AUTHENTICATE(gs, channelName, uuid, cause, true);
    gs->Release();
    return rc == 0;
}

// ---------------------------------------------------------------------------
// GuildChannelRequestContainer + Job timeout (report §2.6 / Domain.h:218)
// ---------------------------------------------------------------------------
void A2GServer::AddGuildChannelCreateReq(Session* session, ncUuid uuid,
        const wchar_t* channelName, uint8_t isPublic, const wchar_t* password,
        int maxMember, int msgId, int msgType, uint32_t race)
{
    if (!channelName) return;
    std::lock_guard<std::mutex> lk(g_reqLock);
    for (auto& e : g_createReqs)
        if (SameUuid(e.uuid, uuid.GetServerId(), uuid.GetUserId()) && e.req.channelName[0] &&
            wcscmp(e.req.channelName, channelName) == 0) return;   // dedupe
    PendingCreate e{};
    e.uuid = uuid; e.session = session; e.reqTime = GetTickCount();
    wcscpy_s(e.req.channelName, 64, channelName);
    e.req.isPublic = isPublic;
    if (password) wcscpy_s(e.req.password, 16, password);
    e.req.maxMember = maxMember; e.req.msgId = msgId; e.req.msgType = msgType; e.req.race = race;
    g_createReqs.push_back(e);
}

void A2GServer::AddGuildChannelJoinReq(Session* session, ncUuid uuid,
        const wchar_t* channelName, const wchar_t* password, int msgId, int msgType)
{
    if (!channelName) return;
    std::lock_guard<std::mutex> lk(g_reqLock);
    for (auto& e : g_joinReqs)
        if (SameUuid(e.uuid, uuid.GetServerId(), uuid.GetUserId()) && e.req.channelName[0] &&
            wcscmp(e.req.channelName, channelName) == 0) return;
    PendingJoin e{};
    e.uuid = uuid; e.session = session; e.reqTime = GetTickCount();
    wcscpy_s(e.req.channelName, 64, channelName);
    if (password) wcscpy_s(e.req.password, 16, password);
    e.req.msgId = msgId; e.req.msgType = msgType;
    g_joinReqs.push_back(e);
}

void A2GServer::CheckRequestTimeouts()
{
    const unsigned long now = GetTickCount();
    std::lock_guard<std::mutex> lk(g_reqLock);
    for (auto it = g_createReqs.begin(); it != g_createReqs.end(); )
    {
        if (now - it->reqTime <= GUILD_REQ_TIMEOUT_MS) { ++it; continue; }
        A2GInterop::SendGuildCreateFail(it->session, it->req.msgId, 0x38F /*911*/, it->req.msgType);
        it = g_createReqs.erase(it);
    }
    for (auto it = g_joinReqs.begin(); it != g_joinReqs.end(); )
    {
        if (now - it->reqTime <= GUILD_REQ_TIMEOUT_MS) { ++it; continue; }
        A2GInterop::SendGuildJoinFail(it->session, it->req.msgId, 0x38F /*911*/, it->req.msgType);
        it = g_joinReqs.erase(it);
    }
}
