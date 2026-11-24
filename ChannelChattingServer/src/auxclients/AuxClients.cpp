// ============================================================================
// aux/AuxClients.cpp — NP WebGate client (REPORT_interserver.md §6) plus the
// original disabled subsystem stubs.  Only src/aux is owned by this module.
//
// NP wire format (textual, CRLF-delimited; framed by framework/NpPacketParser):
//   request  POST /Auth/LoginToken STS/1.0\r\n
//            f:<clientIp>:80;appid=<APPID>;appsecret=<APPSECRET>\r\n
//            s:<transactionId>\r\nl:<bodyLen>\r\n\r\n
//            <Request>\r\n<AuthnToken>..</AuthnToken>\r\n<AppId>..</AppId>\r\n
//            <Persistent>0</Persistent>\r\n</Request>\r\n
//   reply    HTTP/STS header (l:/s:/Content-Length:) \r\n\r\n
//            <Reply ...> ... </Reply>   (or JSON {...})
//   success  HTTP status 200; failure <Error code="NNN" .../>
//
// EXTERN DEPENDENCIES (declared locally; defined by the protocol agent):
//   ::ChattingHandler_AuthenticateUserResult(uint64,uint64,uint32,uint32,
//                                             uint32,uint64,uint64)
//     — src/protocol/ChattingPacketParserHandler.cpp:743.  This is the SAME
//     completion used by the A2G path (A2GServer.cpp:346), producing
//     S2C_LOGIN_RESULT 0x4002.
// ============================================================================
#include "AuxClients.h"
#include "../util/Log.h"
#include "../util/Config.h"
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// Login-completion bridge (the A2G path uses the identical symbol).
// ---------------------------------------------------------------------------
extern bool ChattingHandler_AuthenticateUserResult(uint64_t gameServerID, uint64_t gameUserID,
                                                   uint32_t result, uint32_t race,
                                                   uint32_t chattingAvailable,
                                                   uint64_t dbCharacterID, uint64_t externalAccountId);

namespace {

// Mirrors NP_AUTHENTICATION_CONFIG / NP_GATE_CONFIG (udts L12840), flattened.
struct NpGateConfig
{
    bool     enabled = false;
    char     ip[64] = "127.0.0.1";
    uint16_t port = 6601;
    int      connectSessionCount = 2;
    int      receiveBufferSize = 4096;
    int      sendBufferSize = 4096;
    int      appIndex = 1;
    int      programId = 1;
    int      buildId = 1000;
    char     appId[64] = "";
    char     appSecret[64] = "";
};
NpGateConfig s_cfg;

struct PendingTransaction
{
    ncUuid        uuid;
    char          uri[256];
    unsigned long stamp;   // GetTickCount() at insertion (timeout bookkeeping)
};
std::map<uint32_t, PendingTransaction> s_transactions;
std::mutex  s_txLock;
volatile long s_seqNo = 0;

std::vector<WebGateClient*> s_clients;
std::mutex  s_clientsLock;

// HTTP status 0xC8 == 200, and the WebGate error result is carried either by
// the status line or by <Error code="..."/> in the XML body.
constexpr int NP_HTTP_OK = 200;
constexpr int NP_TIMEOUT_RESULT = 0x6D;   // 109 — original RequestTimeoutHandler
constexpr unsigned long NP_TX_TIMEOUT_MS = 30000;

int ParseXmlErrorCode(const char* body, int len)
{
    if (!body || len <= 0) return 0;
    std::string xml(body, (size_t)len);
    size_t p = xml.find("<Error");
    if (p == std::string::npos) return 0;
    p = xml.find("code", p);
    if (p == std::string::npos) return 0;
    p = xml.find_first_of("\"'", p);
    if (p == std::string::npos) return 0;
    char quote = xml[p++];
    size_t e = xml.find(quote, p);
    if (e == std::string::npos) return 0;
    return (int)strtol(xml.substr(p, e - p).c_str(), nullptr, 10);
}

} // namespace

// ===========================================================================
// WebGateClient — NpClientTemplate<WebGateClient>
// ===========================================================================

WebGateClient::WebGateClient(IoThreadPool* pool, int clientId)
    : m_pool(pool), m_clientId(clientId)
{
    InitializeCriticalSection(&m_sessionLock);
}

WebGateClient::~WebGateClient()
{
    if (m_stopEvent) { CloseHandle(m_stopEvent); m_stopEvent = nullptr; }
    if (m_thread)
    {
        WaitForSingleObject(m_thread, INFINITE);
        CloseHandle(m_thread);
        m_thread = nullptr;
    }
    if (m_parser) { m_parser->Destroy(); m_parser = nullptr; }
    if (m_packetPool) { m_packetPool->Destroy(); m_packetPool = nullptr; }
    delete m_tcpClient;   // closes the node / disconnects the session
    m_tcpClient = nullptr;
    DeleteCriticalSection(&m_sessionLock);
}

void WebGateClient::GetConfig()
{
    NP_AUTHENTICATION_CONFIG np{};
    ChannelChattingServerConfigParser::GetInstance().GetNpAuthenticationConfig(np);
    s_cfg.enabled = np.webGate.enable;
    strncpy_s(s_cfg.ip, sizeof(s_cfg.ip), np.webGate.ip, _TRUNCATE);
    s_cfg.port = np.webGate.port;
    s_cfg.connectSessionCount = np.webGate.connectSessionCount;
    s_cfg.receiveBufferSize = np.webGate.receiveBufferSize;
    s_cfg.sendBufferSize = np.webGate.sendBufferSize;
    s_cfg.appIndex = np.webGate.appIndex;
    s_cfg.programId = np.webGate.programId;
    s_cfg.buildId = np.webGate.buildId;
    strncpy_s(s_cfg.appId, sizeof(s_cfg.appId), np.appId, _TRUNCATE);
    strncpy_s(s_cfg.appSecret, sizeof(s_cfg.appSecret), np.appSecret, _TRUNCATE);
}

int WebGateClient::CreateClients(IoThreadPool* pool, int count)
{
    GetConfig();
    if (!s_cfg.enabled) return 1;                       // rva 0x100902 / L290135
    if (count <= 0) count = s_cfg.connectSessionCount;
    if (count <= 0) count = 1;

    int created = 0;
    for (int i = 0; i < count; ++i)
    {
        WebGateClient* c = new (std::nothrow) WebGateClient(pool, i);
        if (!c) continue;
        if (!c->Initialize()) { delete c; continue; }

        {
            std::lock_guard<std::mutex> g(s_clientsLock);
            s_clients.push_back(c);
        }
        c->m_thread = (HANDLE)_beginthreadex(nullptr, 0, &WebGateClient::ThreadProc, c, 0, nullptr);
        if (c->m_thread) ++created;
    }
    return created > 0 ? 1 : 0;
}

void WebGateClient::StopClients()
{
    std::vector<WebGateClient*> clients;
    {
        std::lock_guard<std::mutex> g(s_clientsLock);
        clients.swap(s_clients);
    }
    for (WebGateClient* c : clients)
    {
        if (c && c->m_stopEvent) SetEvent(c->m_stopEvent);
    }
    for (WebGateClient* c : clients)
    {
        if (!c) continue;
        if (c->m_thread)
        {
            WaitForSingleObject(c->m_thread, INFINITE);
            CloseHandle(c->m_thread);
            c->m_thread = nullptr;
        }
        {
            ScopeCriticalSection lk(c->m_sessionLock);
            if (c->m_tcpSession) { c->m_tcpSession->Disconnect(); c->m_tcpSession = nullptr; }
            c->m_connected = 0;
        }
        delete c;
    }
}

WebGateClient* WebGateClient::GetInstance()
{
    // The original returns one element of s_npClientList (static 0x184E18) via
    // NpClientTemplate<WebGateClient>::GetInstance.  Prefer a live session so a
    // single dropped WebGate connection does not stall all NP logins.
    std::lock_guard<std::mutex> g(s_clientsLock);
    WebGateClient* fallback = nullptr;
    for (WebGateClient* c : s_clients)
    {
        if (!c) continue;
        if (!fallback) fallback = c;
        if (c->m_connected) return c;
    }
    return fallback;
}

bool WebGateClient::Initialize()
{
    // rva 0x52600 (L82857): PacketPool::Create(0, 1), CreateTcpClient("0.0.0.0", 0,
    // rcvBuf, sndBuf, handler), NpPacketParser::Create(this+8, pool),
    // TimeoutManager::Create(this+0x10).  Transaction timeouts are swept by the
    // client thread below rather than through the shared TimeoutManager lock.
    m_packetPool = PacketPool::Create(0, 1);
    if (!m_packetPool) return false;
    m_tcpClient = TcpClient::Create(m_pool, "0.0.0.0", 0,
                                    s_cfg.receiveBufferSize, s_cfg.sendBufferSize, this);
    if (!m_tcpClient) return false;
    m_parser = NpPacketParser::Create(this, m_packetPool);
    if (!m_parser) return false;
    m_stopEvent = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    return m_stopEvent != nullptr;
}

bool WebGateClient::Connect()
{
    if (m_connected) return true;
    if (!m_tcpClient || !m_tcpClient->Node()) return false;
    // Original Connect() (rva 0x52350): TcpNode::ConnectTcpSession(serverAddress, port).
    int rc = m_tcpClient->Connect(s_cfg.ip, s_cfg.port, nullptr);
    return rc == 0;
}

unsigned __stdcall WebGateClient::ThreadProc(void* arg)
{
    WebGateClient* self = static_cast<WebGateClient*>(arg);
    unsigned long lastPing = GetTickCount();
    for (;;)
    {
        if (WaitForSingleObject(self->m_stopEvent, 1000) != WAIT_TIMEOUT) break;
        if (!self->m_connected)
            self->Connect();                       // reconnect on failure
        else
        {
            unsigned long now = GetTickCount();
            if (now - lastPing >= 30000) { self->Send_STS_PING(); lastPing = now; }
        }
        self->SweepTransactions();
    }
    return 0;
}

void WebGateClient::ConnectTcpSessionHandler(TcpNode*, TcpSession* ts, int result)
{
    // rva 0x1007B0 (L290037): m_tcpSession = ts; m_connected = 1;
    // Send_STS_CONNECT(...); LOG(8, "NP WebGate(%S:%d) is connected.[0x%p]").
    // (OnConnectComplete uses result==1 for success, 0 for failure.)
    if (!ts || result == 0)
    {
        LogWriteA(LOG_LEVEL_DEBUG, "failed to connect NP WebGate(%s:%d).[%p]",
                  s_cfg.ip, (int)s_cfg.port, (void*)this);
        return;
    }
    {
        ScopeCriticalSection lk(m_sessionLock);
        m_tcpSession = ts;
        m_connected = 1;
    }
    Send_STS_CONNECT();
    LogInfoA("NP WebGate(%s:%d) is connected.[%p]", s_cfg.ip, (int)s_cfg.port, (void*)this);
}

void WebGateClient::DisconnectTcpSessionHandler(TcpNode*, TcpSession*)
{
    // rva 0x100490: lock; m_tcpSession = nullptr; m_connected = 0;
    // m_npPacketParser->Reset(); unlock; LOG(8, "... is disconnected").
    {
        ScopeCriticalSection lk(m_sessionLock);
        m_tcpSession = nullptr;
        m_connected = 0;
    }
    if (m_parser) m_parser->Reset();
    LogInfoA("NP WebGate(%s:%d) is disconnected.[%p]", s_cfg.ip, (int)s_cfg.port, (void*)this);
}

void WebGateClient::ReceiveDataHandler(TcpNode*, TcpSession* ts, char* data, int len)
{
    if (!ts || !data || len <= 0) return;
    if (m_parser) m_parser->ParseData(data, len);
}

void WebGateClient::SendPacketHandler(TcpNode*, TcpSession*, Packet* packet, int)
{
    // TcpSession::ProcessSendBuffer hands the transmitted Packet back here.
    if (packet) packet->Release();
}

bool WebGateClient::SendData(char* data, unsigned int len)
{
    // rva 0x51610 (L81830): allocate a Packet, memmove, SetPacketLength, lock
    // m_sessionLock, TcpSession::SendPacket, release on failure.
    if (!data || len == 0 || !m_packetPool) return false;
    Packet* p = m_packetPool->AllocPacket((int)len);
    if (!p) return false;
    memcpy(p->GetPacketBuffer(), data, len);
    p->SetPacketLength((int)len);

    bool ok = false;
    {
        ScopeCriticalSection lk(m_sessionLock);
        if (m_tcpSession && m_tcpSession->SendPacket(p) == 0) ok = true;
    }
    if (!ok) p->Release();
    return ok;
}

bool WebGateClient::Send_STS_CONNECT()
{
    // rva 0x51720; strings 0x11E850 / 0x11E928.
    char body[0x1000] = {};
    int bodyLen = sprintf_s(body, sizeof(body),
        "<Connect>\r\n<ConnType>%d</ConnType>\r\n<Process>%d</Process>\r\n"
        "<ProductType>%d</ProductType>\r\n<AppIndex>%d</AppIndex>\r\n"
        "<Address>%s</Address>\r\n<Program>%d</Program>\r\n<Build>%d</Build>\r\n"
        "<Epoch>%d</Epoch>\r\n</Connect>\r\n",
        0, (int)GetCurrentProcessId(), 0, s_cfg.appIndex, s_cfg.ip,
        s_cfg.programId, s_cfg.buildId, (int)GetTickCount());
    char frame[0x1000] = {};
    int len = sprintf_s(frame, sizeof(frame),
        "POST /Sts/Connect STS/1.0\r\nl:%d\r\n\r\n%s", bodyLen, body);
    return SendData(frame, (unsigned int)len);
}

bool WebGateClient::Send_STS_PING()
{
    // rva 0x52880; string 0x11E958.
    static const char ping[] = "POST /Sts/Ping STS/1.0\r\nl:0\r\n\r\n";
    return SendData(const_cast<char*>(ping), (unsigned int)(sizeof(ping) - 1));
}

bool WebGateClient::InsertTransaction(ncUuid uuid, uint32_t& seq, const char* uri)
{
    seq = (uint32_t)InterlockedIncrement(&s_seqNo);       // static s_seqNo 0x1822A0
    PendingTransaction tx;
    tx.uuid = uuid;
    strncpy_s(tx.uri, sizeof(tx.uri), uri ? uri : "", _TRUNCATE);
    tx.stamp = GetTickCount();
    std::lock_guard<std::mutex> g(s_txLock);
    s_transactions[seq] = tx;
    return true;
}

bool WebGateClient::RemoveTransaction(uint32_t seq, ncUuid& uuid, char* uri)
{
    std::lock_guard<std::mutex> g(s_txLock);
    auto it = s_transactions.find(seq);
    if (it == s_transactions.end()) return false;
    uuid = it->second.uuid;
    if (uri) strncpy_s(uri, 256, it->second.uri, _TRUNCATE);
    s_transactions.erase(it);
    return true;
}

void WebGateClient::SweepTransactions()
{
    std::vector<std::pair<uint32_t, ncUuid> > expired;
    unsigned long now = GetTickCount();
    {
        std::lock_guard<std::mutex> g(s_txLock);
        for (auto it = s_transactions.begin(); it != s_transactions.end();)
        {
            if (now - it->second.stamp >= NP_TX_TIMEOUT_MS)
            {
                expired.push_back(std::make_pair(it->first, it->second.uuid));
                it = s_transactions.erase(it);
            }
            else ++it;
        }
    }
    for (auto& e : expired)
        Recv_AUTH_LOGINTOKEN(e.first, NP_TIMEOUT_RESULT, e.second);
}

bool WebGateClient::SendLoginToken(ncUuid uuid, const char* authnToken, const char* clientIp)
{
    // rva 0x100590 (L289890).  Disassembly-confirmed parameter order:
    //   rdx (2nd arg) -> sprintf_s(<AuthnToken>%s)
    //   r8  (3rd arg) -> sprintf_s("f:%s:80;appid=…;appsecret=…")
    // See IMPL_webgate.md for the open question about the task text's naming.
    if (!s_cfg.enabled) return false;
    // Try every connected client (a dropping link must not stall NP logins).
    std::vector<WebGateClient*> clients;
    {
        std::lock_guard<std::mutex> g(s_clientsLock);
        clients = s_clients;
    }
    WebGateClient* c = nullptr;
    for (WebGateClient* cand : clients)
        if (cand && cand->m_connected) { c = cand; break; }
    if (!c) c = GetInstance();
    if (!c || !c->m_connected) return false;

    wchar_t uuidHex[64] = {};
    uuid.GetHexString(64, uuidHex);
    if (!authnToken) authnToken = "";
    if (!clientIp) clientIp = "";

    char body[0x1000] = {};
    int bodyLen = sprintf_s(body, sizeof(body),
        "<Request>\r\n<AuthnToken>%s</AuthnToken>\r\n<AppId>%s</AppId>\r\n"
        "<Persistent>0</Persistent>\r\n</Request>\r\n",
        authnToken, s_cfg.appId);

    uint32_t seq = 0;
    if (!c->InsertTransaction(uuid, seq, "/Auth/LoginToken"))
    {
        LogErrorA("Failed to insert transaction map (uuid:%S).", uuidHex);
        return false;
    }

    char frame[0x1000] = {};
    int len = sprintf_s(frame, sizeof(frame),
        "POST /Auth/LoginToken STS/1.0\r\n"
        "f:%s:80;appid=%s;appsecret=%s\r\ns:%u\r\nl:%d\r\n\r\n%s",
        clientIp, s_cfg.appId, s_cfg.appSecret, seq, bodyLen, body);

    LogWriteA(LOG_LEVEL_DEBUG, "SendLoginToken :uuid(%S),s:(%u),clientIp(%s)",
              uuidHex, seq, clientIp);

    // Transmit on the first client whose send succeeds.
    bool sent = false;
    for (WebGateClient* cand : clients)
    {
        if (!cand || !cand->m_connected) continue;
        if (cand->SendData(frame, (unsigned int)len)) { sent = true; break; }
    }
    if (!sent && c && c != nullptr && c->SendData(frame, (unsigned int)len)) sent = true;
    if (!sent)
    {
        ncUuid ignored;
        char uri[256] = {};
        c->RemoveTransaction(seq, ignored, uri);
        return false;
    }
    return true;
}

void WebGateClient::HandleResponse(int state, unsigned int id, char* buf, int len)
{
    // rva 0x100B00 (L290294): RemoveTransaction(seq) -> uri "/Auth/LoginToken"
    // -> status != 200 ? <Error code="..."/> : 0 -> Recv_AUTH_LOGINTOKEN.
    // NpPacketParser::ParseContents passes (status, transactionId); the local
    // parser reconstruction writes the response `s:` token into `status`, so
    // accept both arrangements by looking up our pending transaction map.
    uint32_t seq = 0;
    int status = 0;
    if (s_transactions.find(id) != s_transactions.end())
    {
        seq = id; status = state;
    }
    else if (s_transactions.find((uint32_t)state) != s_transactions.end())
    {
        seq = (uint32_t)state; status = (int)id;
    }
    else return;                    // unsolicited / already-completed reply

    ncUuid uuid;
    char uri[256] = {};
    if (!RemoveTransaction(seq, uuid, uri)) return;
    if (_stricmp(uri, "/Auth/LoginToken") != 0) return;

    int result = 0;
    if (status != NP_HTTP_OK)
        result = ParseXmlErrorCode(buf, len);
    Recv_AUTH_LOGINTOKEN(seq, result, uuid);
}

void WebGateClient::Recv_AUTH_LOGINTOKEN(uint32_t seq, int result, ncUuid uuid)
{
    // rva 0x100940 (L290167): FindAndLock/Remove/Unlock/Release are performed
    // by the bridge; call site L290270 passes (session, result, 0xFFFF, 1, 0, 0)
    // to AccountServer::AuthenticateUserResult == race 0xFFFF, available 1.
    wchar_t uuidHex[64] = {};
    uuid.GetHexString(64, uuidHex);
    LogWriteA(LOG_LEVEL_DEBUG, "Recv_AUTH_LOGINTOKEN :uuid(%S),s:(%u),result(%d)",
              uuidHex, seq, result);

    const bool ok = ::ChattingHandler_AuthenticateUserResult(
        uuid.GetServerId(), uuid.GetUserId(), (uint32_t)result,
        0xFFFFu, 1u, 0ull, 0ull);
    if (!ok)
        LogErrorA("Recv authenticated result from WebGate but session deleted uuid(%S)",
                  uuidHex);
}

// ===========================================================================
// Disabled / externally-owned subsystems (kept compiling unchanged).
// ===========================================================================
namespace voice { int CreateRelayAgents(IoThreadPool* pool, int count); int StopRelayAgents(); }
int  RelayClientAgent::CreateRelayClients(IoThreadPool* pool, int count)
{ return voice::CreateRelayAgents(pool, count); }
int  RelayClientAgent::StopService() { return voice::StopRelayAgents(); }
bool UicClient::CreateClient()                              { LogNoticeA("Tencent UIC client created."); return true; }
int  TLogClient::CreateClient(IoThreadPool*)                { LogNoticeA("TLogClient [DISABLED]"); return 1; }
int  AionLogClient::CreateClient(IoThreadPool*)             { LogNoticeA("Aion Log Client [DISABLED]"); return 1; }
int  LogClient::StopService()                               { return 0; }

bool LoadChatServerList(ChannelChattingServerConfigParser& cfg)
{
    CHAT_SERVER_LIST_CONFIG c{};
    cfg.GetChatServerListConfig(c);
    LogNoticeA("Chat Server List[%s]", c.enable ? "ENABLED" : "DISABLED");    return true;
}
