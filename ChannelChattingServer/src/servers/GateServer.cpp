// ============================================================================
// servers/GateServer.cpp — uuid-demultiplexing client proxy (report §4).
//
// One TCP connection carries traffic for several logical account sessions.
// The gate extracts the ncUuid from each packet header and routes the frame to
// that account session's normal C2S parser.  Two session lists Per gate:
//   m_preSessionList    — NP_LOGIN sessions not yet bound to a uuid
//   m_accountSessionMap — uuid -> logged-in account session
//
// Header extraction (report §4.3):
//   no-trans packet {u16 len; u16 type; u16 seq}        -> uuid at +6 / +14
//   trans   packet {u16 len; u16 type; u32 seq}        -> uuid at +10 / +18
//
// EXTERN DEPENDENCIES (declared here, implemented by the chat/protocol agent):
//   ChattingPacketParserHandler::GetInstance().ProcessPacket (packet pump),
//   GateServer::RegisterSessionInGate / RemoveSessionInGate are called by the
//   login/logout code; AllocAccountSession/FindFromUuid are the agent's helpers.
// ============================================================================
#include "Servers.h"
#include "../protocol/Packets.h"
#include "../util/Log.h"
#include <mutex>

namespace GateInterop
{
    // A new logical account Session bound to this gate TCP connection.
    extern void* AllocAccountSession(ServerConnection* c, void* gateSession);
    extern void  FreeAccountSession(void* s);
    extern int   ParseClientPacket(void* s, const unsigned char* buf, int len);  // -> Session::ParseData / handler

    // SessionMng lookup by uuid (retained) + refcount helpers.
    extern void* FindUserSessionByUuid(uint64_t serverId, uint64_t userId);
    extern void  ReleaseUserSession(void* s);
    extern void  RetainSession(void* s);

    // AccountServer::DisconnectSessionHandler(NULL, s)
    extern void  AccountDisconnectHandler(void* s, void* server);
}

namespace {
    static GateServer* g_gateServer = nullptr;

    // Reverse index: opaque account session -> its gate TCP connection.  The
    // original reads s->GetSession()->GetAppData(); we keep the same relation
    // explicitly because Session is opaque to this module.
    static std::mutex                          g_indexLock;
    static std::map<void*, ServerConnection*>  g_sessionConn;

    int FrameType(const unsigned char* buf)
    { return (int16_t)((uint16_t)buf[2] | ((uint16_t)buf[3] << 8)); }

    uint64_t U64At(const unsigned char* buf, size_t off)
    {
        uint64_t v; memcpy(&v, buf + off, 8); return v;
    }
    ncUuid GetNcUuidFromNoTransData(const unsigned char* buf)
    { return ncUuid(U64At(buf, 0x06), U64At(buf, 0x0E)); }
    ncUuid GetNcUuidFromTransData(const unsigned char* buf)
    { return ncUuid(U64At(buf, 0x0A), U64At(buf, 0x12)); }

    bool IsTransType(int type)
    {
        switch (type)
        {
        case 0x400B: case 0x400D: case 0x4010: case 0x4014: case 0x4016: case 0x401B:
        case 0x4020: case 0x4022: case 0x4024: case 0x4027:
            return true;
        default:
            return false;
        }
    }
}

GateServer::GateServer(uint16_t port, int32_t maxSessions, int32_t recvBuf, int32_t sendBuf)
    : ListenerServer(port, maxSessions, recvBuf, sendBuf)
{
    g_gateServer = this;
    m_timeoutMs = 900000;                  // ServerTemplate(pool, 900000, 100), report §4.2
    LogInfoA("GateServer::NEW succeeded");
}

GateServer::~GateServer()
{
    if (g_gateServer == this) g_gateServer = nullptr;
}

GateServer* GateServer::GetInstance() { return g_gateServer; }

void GateServer::OnConnected(ServerConnection* c)
{
    auto* gs = new GateSession(c);
    c->appData = gs;
    LogInfoA("GateServer: gate client connected %s:%u", c->peerIp, c->peerPort);
}

void GateServer::OnDisconnected(ServerConnection* c)
{
    auto* gs = static_cast<GateSession*>(c->appData);
    if (!gs) return;
    c->appData = nullptr;

    // Drop every logical session carried by this gate connection (report §4.4).
    EnterCriticalSection(&gs->m_accountLock);
    for (auto it = gs->m_accountSessionMap.begin(); it != gs->m_accountSessionMap.end(); )
    {
        Session* s = it->second;
        it = gs->m_accountSessionMap.erase(it);
        {
            std::lock_guard<std::mutex> lk(g_indexLock);
            g_sessionConn.erase(s);
        }
        GateInterop::ReleaseUserSession(s);
        GateInterop::AccountDisconnectHandler(s, nullptr);
        GateInterop::FreeAccountSession(s);
    }
    LeaveCriticalSection(&gs->m_accountLock);

    EnterCriticalSection(&gs->m_preLock);
    for (auto it = gs->m_preSessionList.begin(); it != gs->m_preSessionList.end(); )
    {
        Session* s = *it;
        it = gs->m_preSessionList.erase(it);
        {
            std::lock_guard<std::mutex> lk(g_indexLock);
            g_sessionConn.erase(s);
        }
        GateInterop::ReleaseUserSession(s);
        GateInterop::AccountDisconnectHandler(s, nullptr);
        GateInterop::FreeAccountSession(s);
    }
    LeaveCriticalSection(&gs->m_preLock);

    delete gs;
    LogInfoA("GateServer: gate client disconnected %s:%u", c->peerIp, c->peerPort);
}

void GateServer::OnFrame(ServerConnection* c, const unsigned char* buf, int len)
{
    (void)len;
    auto* gs = static_cast<GateSession*>(c->appData);
    GateServer* self = GetInstance();
    if (!self || !gs)
    {
        c->closing = true;
        shutdown(c->sock, SD_BOTH);
        LogErrorA("GateServer::GetInstance() is nullptr!");
        return;
    }
    const int type = FrameType(buf);

    ncUuid uuid;
    if (type <= 0x4006)
    {
        if (type == 0x4006)                     // C2S_NP_LOGIN opens a new logical session
        {
            void* acct = GateInterop::AllocAccountSession(c, gs);
            if (!acct) return;
            EnterCriticalSection(&gs->m_preLock);
            gs->m_preSessionList.push_back(static_cast<Session*>(acct));
            GateInterop::RetainSession(acct);
            LeaveCriticalSection(&gs->m_preLock);
            {
                std::lock_guard<std::mutex> lk(g_indexLock);
                g_sessionConn[acct] = c;
            }
            GateInterop::ParseClientPacket(acct, buf, len);   // handled by the normal parser
            return;
        }
        if (type == 0x0012 || type == 0x0018 || type == 0x00FF)
            uuid = GetNcUuidFromNoTransData(buf);             // LEAVE / CHATTING / VOICE
        else return;                                          // dropped
    }
    else
    {
        if (type - 0x4007 > 0x20) return;         // outside 0x4007..0x4027
        if (IsTransType(type))
            uuid = GetNcUuidFromTransData(buf);
        else if (type == 0x4007)
            uuid = GetNcUuidFromNoTransData(buf);              // C2S_WEB_LOGOUT
        else return;                                          // everything else dropped
    }

    EnterCriticalSection(&gs->m_accountLock);
    bool served = gs->m_accountSessionMap.find(uuid) != gs->m_accountSessionMap.end();
    LeaveCriticalSection(&gs->m_accountLock);
    if (!served) return;                         // only uuids registered on this gate are served

    // SessionMng::FindFromUuid(uuid, ss) -> ss.session->ParseData(buf,len)
    void* user = GateInterop::FindUserSessionByUuid(uuid.GetServerId(), uuid.GetUserId());
    if (user) { GateInterop::ParseClientPacket(user, buf, len); GateInterop::ReleaseUserSession(user); }
}

void GateServer::RegisterSessionInGate(ncUuid uuid, Session* s)
{
    if (!s) return;
    ServerConnection* c = nullptr;
    {
        std::lock_guard<std::mutex> lk(g_indexLock);
        auto it = g_sessionConn.find(s);
        if (it == g_sessionConn.end()) return;
        c = it->second;
    }
    auto* gs = c ? static_cast<GateSession*>(c->appData) : nullptr;
    if (!gs) return;

    bool found = false;
    EnterCriticalSection(&gs->m_preLock);
    for (auto it = gs->m_preSessionList.begin(); it != gs->m_preSessionList.end(); ++it)
    {
        if (*it == s)
        {
            gs->m_preSessionList.erase(it);
            GateInterop::ReleaseUserSession(s);    // original: s->Release()
            found = true;
            break;
        }
    }
    LeaveCriticalSection(&gs->m_preLock);
    if (!found) return;

    EnterCriticalSection(&gs->m_accountLock);
    gs->m_accountSessionMap.insert(std::make_pair(uuid, s));
    GateInterop::RetainSession(s);
    LeaveCriticalSection(&gs->m_accountLock);
    LogWriteW(LOG_LEVEL_DEBUG, L"RegisterSessionInGate uuid(%llu,%llu)", uuid.GetServerId(), uuid.GetUserId());
}

void GateServer::RemoveSessionInGate(Session* s)
{
    if (!s) return;
    ServerConnection* c = nullptr;
    {
        std::lock_guard<std::mutex> lk(g_indexLock);
        auto it = g_sessionConn.find(s);
        if (it == g_sessionConn.end()) return;
        c = it->second;
        g_sessionConn.erase(it);
    }
    auto* gs = c ? static_cast<GateSession*>(c->appData) : nullptr;
    if (!gs) return;

    bool removed = false;
    EnterCriticalSection(&gs->m_accountLock);
    for (auto it = gs->m_accountSessionMap.begin(); it != gs->m_accountSessionMap.end(); ++it)
    {
        if (it->second == s)
        {
            gs->m_accountSessionMap.erase(it);
            GateInterop::ReleaseUserSession(s);
            removed = true;
            break;
        }
    }
    LeaveCriticalSection(&gs->m_accountLock);

    if (!removed)
    {
        EnterCriticalSection(&gs->m_preLock);
        for (auto it = gs->m_preSessionList.begin(); it != gs->m_preSessionList.end(); ++it)
        {
            if (*it == s)
            {
                gs->m_preSessionList.erase(it);
                GateInterop::ReleaseUserSession(s);
                removed = true;
                break;
            }
        }
        LeaveCriticalSection(&gs->m_preLock);
    }
    if (removed)
    {
        GateInterop::AccountDisconnectHandler(s, nullptr);
        GateInterop::FreeAccountSession(s);
    }
}
