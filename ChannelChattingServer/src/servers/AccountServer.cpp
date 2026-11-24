// ============================================================================
// servers/AccountServer.cpp — the client listener (report §1.2).  Accept loop
// and u16 framing live in ListenerServer (Servers.cpp); this module owns the
// per-connection chat Session (created on accept, freed on disconnect) and
// bridges the protocol handler's send hook onto the socket.
//
// EXTERN DEPENDENCIES (declared, not defined, here):
//   ChattingPacketParserHandler::GetInstance() / ProcessPacket() /
//   SetSendHook() — implemented by the protocol agent in
//   src/protocol/ChattingPacketParserHandler.cpp.  We do not include
//   ../protocol/ChattingPacketParserHandler.h because that header embeds an
//   incomplete TwoFishDecrypter by value; the declarations below have the
//   same mangled names.
//   class Session (chat domain) — src/chat/Domain.h; same mangled name as the
//   handler's local mirror, layout-identical.
// ============================================================================
#include "AccountServer.h"
#include "../chat/Domain.h"
#include "../chat/Registries.h"
#include "../util/Log.h"
#include <map>
#include <mutex>

// EXTERN declaration of the protocol agent's dispatcher + send hook.
class ChattingPacketParserHandler
{
public:
    static ChattingPacketParserHandler& GetInstance();
    int ProcessPacket(class Session* session, char* buf, int len);
    typedef int (*SendHook)(Session* session, const unsigned char* buffer, int length);
    static void SetSendHook(SendHook hook);
};

static AccountServer* g_accountServer = nullptr;

// session -> connection map (the chat Session has no room for a transport
// back-pointer in the original layout, so the map lives here).
namespace
{
    std::mutex g_sessLock;
    std::map<Session*, ServerConnection*> g_sessConns;
}

AccountServer::AccountServer(uint16_t port, int32_t maxSessions, int32_t recvBuf, int32_t sendBuf)
    : ListenerServer(port, maxSessions, recvBuf, sendBuf)
{
    g_accountServer = this;
    // Original AccountServer uses a 180000 ms timeout (ServerTemplate ctor).
    m_timeoutMs = 180000;
    // Route the handler's WritePacket_* output onto the client sockets.
    ChattingPacketParserHandler::SetSendHook(&AccountServer::TransportSend);
    LogInfoA("AccountServer::NEW succeeded");
}

AccountServer::~AccountServer()
{
    if (g_accountServer == this) g_accountServer = nullptr;
}

AccountServer* AccountServer::GetInstance() { return g_accountServer; }

// ---- transport bridge -------------------------------------------------------
void AccountServer::AttachSession(Session* s, ServerConnection* c)
{
    if (!s || !c) return;
    std::lock_guard<std::mutex> lk(g_sessLock);
    g_sessConns[s] = c;
    SessionMng::GetInstance().IncreaseSessionObjectCount();
}

void AccountServer::DetachSession(Session* s)
{
    if (!s) return;
    ServerConnection* c = nullptr;
    {
        std::lock_guard<std::mutex> lk(g_sessLock);
        auto it = g_sessConns.find(s);
        if (it != g_sessConns.end()) { c = it->second; g_sessConns.erase(it); }
    }
    (void)c;
    if (!s->uuid.IsZero())
    {
        SessionMng::GetInstance().Remove(s);
        UserCache::GetInstance().Remove(s->uuid);
    }
    SessionMng::GetInstance().DecreaseSessionObjectCount();
}

int AccountServer::TransportSend(Session* s, const unsigned char* buf, int len)
{
    ServerConnection* c = nullptr;
    {
        std::lock_guard<std::mutex> lk(g_sessLock);
        auto it = g_sessConns.find(s);
        if (it != g_sessConns.end()) c = it->second;
    }
    if (!c || !g_accountServer) return 0;
    return g_accountServer->SendRaw(c, buf, len) ? len : 0;
}

void AccountServer::CloseSessionTransport(Session* s)
{
    ServerConnection* c = nullptr;
    {
        std::lock_guard<std::mutex> lk(g_sessLock);
        auto it = g_sessConns.find(s);
        if (it != g_sessConns.end()) c = it->second;
    }
    if (c && g_accountServer) g_accountServer->CloseConnection(c);
    if (s) s->Disconnect(0);
}

// ---- module hooks -----------------------------------------------------------
void AccountServer::OnConnected(ServerConnection* c)
{
    // The original allocates the app Session at accept time
    // (SessionTemplate::AllocSession) attached to a live TcpSession; the chat
    // Session's GetHandle() null-check gates login, so hand it a non-null
    // handle (the ServerConnection pointer, opaque to the domain layer).
    Session* s = new Session(reinterpret_cast<TcpSession*>(c), nullptr);
    c->appData = s;
    AttachSession(s, c);
    LogWriteA(LOG_LEVEL_DEBUG, "AccountServer: client connected %s:%u", c->peerIp, c->peerPort);
}

void AccountServer::OnDisconnected(ServerConnection* c)
{
    Session* s = reinterpret_cast<Session*>(c->appData);
    c->appData = nullptr;
    if (s)
    {
        DetachSession(s);
        delete s;
    }
    LogWriteA(LOG_LEVEL_DEBUG, "AccountServer: client disconnected %s:%u", c->peerIp, c->peerPort);
}

void AccountServer::OnFrame(ServerConnection* c, const unsigned char* buf, int len)
{
    // Original: PacketParserHandlerTemplate::PacketHandler -> virtual
    // ProcessPacket(appData, pkt->GetPacketBuffer(), pkt->GetPacketLength()).
    // buf[0..1] = length, buf[2..3] = type; ProcessPacket reads type at +2.
    ChattingPacketParserHandler::GetInstance().ProcessPacket(
        reinterpret_cast<Session*>(c->appData),
        const_cast<char*>(reinterpret_cast<const char*>(buf)),
        len);
}
