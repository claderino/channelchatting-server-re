// ============================================================================
// framework/TcpNode.h — engine node + C++ TcpNode wrapper and node handler.
// Layouts: udts.txt L4382-L4418 (TcpNode), L25182-L25194 (node),
// L4362-L4371 (TcpNodeHandler).  Semantics §4.8/§4.9/§4.11.
// ============================================================================
#pragma once
#include "TcpSession.h"

class IoThreadPool;

struct EngineNode
{
    int32_t  nodeType;              // node_type 1 tcp-server / 2 tcp-client / 3 udp
    SOCKET   nodeSocket;            // listening socket (type 1)
    char     srcIp[64];
    uint16_t srcPort;
    int32_t  receiveBufferSize;
    int32_t  sendBufferSize;
    IoThreadPool* pool;
    TcpNode* wrapper;
    volatile long currentSessionCount;
    volatile long availableSessionCount;
    volatile long maxSessionCount;
    volatile long destroyCount;
    CRITICAL_SECTION freeSendInfoLock;
    send_info* freeSendInfo;
};

// Engine allocation helpers (rva 0x57DD0/0x57D70/0x57CE0/0x57C80).
IoSessionState* AllocEngineSession(EngineNode* node);
void FreeEngineSession(IoSessionState* s);
EngineNode* CreateEngineNode(IoThreadPool* pool, int nodeType, const char* ip, uint16_t port,
                             int recvBuf, int sndBuf);
void DestroyEngineNode(EngineNode* node);
send_info* AllocSendInfo(EngineNode* node);
void FreeSendInfo(EngineNode* node, send_info* si);
bool RequestTcpListen(EngineNode* node);

// Original TcpNodeHandler vtable (§4.11):
//   +0 Connect, +8 Disconnect, +0x10 Receive, +0x18 Send, +0x20 DestroyNode.
class TcpNodeHandler
{
public:
    virtual ~TcpNodeHandler() {}
    virtual void ConnectTcpSessionHandler(TcpNode* node, TcpSession* ts, int result) = 0;
    virtual void DisconnectTcpSessionHandler(TcpNode* node, TcpSession* ts) = 0;
    virtual void ReceiveDataHandler(TcpNode* node, TcpSession* ts, char* data, int len) = 0;
    virtual void SendPacketHandler(TcpNode* node, TcpSession* ts, Packet* packet, int result) = 0;
    virtual void DestroyTcpNodeHandler(TcpNode* node) {}
};

class TcpNode
{
public:
    TcpNode(void* nodeHandle, TcpNodeHandler* handler);   // rva 0x56900
    ~TcpNode();
    int Destroy();                                        // rva 0x56950

    int CreateFreeTcpSession(int n);                      // rva 0x56AA0
    int ConnectTcpSession(int count, const char* ip, uint16_t port, int* results = nullptr); // rva 0x56F70
    int ConnectTcpSession(const char* ip, uint16_t port, void* appData); // rva 0x56E30
    int ConnectTcpSession(const char* ip, uint16_t port) { return ConnectTcpSession(ip, port, nullptr); }

    int GetCurrentTcpSessionCount() const;                // rva 0x572F0
    int GetAvailableTcpSessionCount() const;              // rva 0x57310
    int GetMaxTcpSessionCount() const;                    // rva 0x57330
    int GetFreeTcpSessionCount() const { return freeTcpSessionCount_; }

    // ServerTemplate::Connect(n) top-up (rva 0xD0C0): pending = avail-current.
    void TopUpPendingAccepts(int desired);

    // Completion callbacks invoked by ProcessNetwork (§4.10).
    void OnConnectComplete(TcpSession* ts, const char* ip, uint16_t port, int result);
    void OnDisconnect(TcpSession* ts);
    void OnReceive(TcpSession* ts, char* data, int len);
    void OnSend(TcpSession* ts, Packet* packet, int result);
    void OnDestroyNode();

    EngineNode* Engine() const { return static_cast<EngineNode*>(nodeHandle_); }
    TcpNodeHandler* Handler() const { return tcpNodeHandler_; }

    void PushBackTcpSession(TcpSession* s);
    TcpSession* PopFrontTcpSession();
    void PushBackFreeTcpSession(TcpSession* s);
    bool EraseFreeTcpSession(TcpSession* s);
    TcpSession* PopFrontFreeTcpSession();

    void*       nodeHandle_;          // +0x00
    TcpNodeHandler* tcpNodeHandler_;  // +0x08
    int32_t     referenceCount_;      // +0x10
    int32_t     destroyed_;           // +0x14
    CRITICAL_SECTION tcpSessionLock_; // +0x18 (0x28 -> +0x40)
    TcpSession* frontTcpSession_;     // +0x40
    TcpSession* backTcpSession_;      // +0x48
    TcpSession* frontFreeTcpSession_; // +0x50
    TcpSession* backFreeTcpSession_;  // +0x58
    int32_t     freeTcpSessionCount_; // +0x60

    void ReleaseReference();
};
static_assert(sizeof(TcpNode) == 0x68, "TcpNode layout must match the PDB");

// ---------------------------------------------------------------------------
// ListenerServer's accept engine: creates a TCP-server node, pre-allocates the
// TcpSession pool and keeps `desired` AcceptEx operations outstanding.
// The application layer can delegate ListenerServer::StartService to this.
// ---------------------------------------------------------------------------
class TcpListener
{
public:
    struct Config
    {
        std::string ip = "0.0.0.0";
        uint16_t    port = 0;
        int         recvBuf = 8192;
        int         sndBuf = 8192;
        int         maxSessions = 128;
    };

    static TcpListener* Create(IoThreadPool* pool, TcpNodeHandler* handler, const Config& cfg);
    int  Start();
    void Stop();
    void Pump();   // call from the main loop: top up AcceptEx + sweep timeouts
    TcpNode* Node() const { return m_node; }
    ~TcpListener();

private:
    TcpListener(IoThreadPool* pool, TcpNodeHandler* handler, const Config& cfg)
        : m_pool(pool), m_handler(handler), m_cfg(cfg), m_node(nullptr) {}
    IoThreadPool* m_pool;
    TcpNodeHandler* m_handler;
    Config m_cfg;
    TcpNode* m_node;
};

// ---------------------------------------------------------------------------
// Minimal outbound TCP client: a client-type TcpNode whose sessions bind to
// localIp:localPort before ConnectEx (§7.4 / rva 0x58380).  One outstanding
// recv is posted by ProcessNetwork as soon as ConnectEx completes.
// ---------------------------------------------------------------------------
class TcpClient
{
public:
    static TcpClient* Create(IoThreadPool* pool, const char* localIp, uint16_t localPort,
                             int recvBuf, int sndBuf, TcpNodeHandler* handler);
    int  Connect(const char* remoteIp, uint16_t remotePort, void* appData = nullptr);
    void Close();
    TcpNode* Node() const { return m_node; }
    ~TcpClient() { Close(); }
private:
    TcpClient(IoThreadPool* pool, TcpNodeHandler* handler)
        : m_pool(pool), m_handler(handler), m_node(nullptr) {}
    IoThreadPool* m_pool;
    TcpNodeHandler* m_handler;
    TcpNode* m_node;
};
