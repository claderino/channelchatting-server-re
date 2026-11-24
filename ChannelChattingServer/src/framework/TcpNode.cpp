// ============================================================================
// framework/TcpNode.cpp — engine node helpers, TcpNode pool and the
// ListenerServer accept engine.  REPORT_framework.md §4.8/§4.9/§4.11.
// ============================================================================
#include "TcpNode.h"
#include "ServerFramework.h"
#include <cstdlib>

// ---------------------------------------------------------------------------
// Engine node / session allocation (rvas 0x57DD0, 0x57D70, 0x57CE0, 0x57C80)
// ---------------------------------------------------------------------------
IoSessionState* AllocEngineSession(EngineNode* node)
{
    if (!node) return nullptr;
    IoSessionState* s = (IoSessionState*)calloc(1, sizeof(IoSessionState));
    if (!s) return nullptr;
    InitializeCriticalSection(&s->sendInfoLock);
    s->node = node;
    s->sessionSocket = INVALID_SOCKET;
    s->receiveBuffer = new (std::nothrow) char[node->receiveBufferSize > 0 ? node->receiveBufferSize : 1];
    s->sendWsaBuf = new (std::nothrow) WSABUF[16];
    s->sendWsaBufCount = 1;
    if (!s->receiveBuffer || !s->sendWsaBuf)
    {
        delete[] s->receiveBuffer;
        delete[] s->sendWsaBuf;
        DeleteCriticalSection(&s->sendInfoLock);
        free(s);
        return nullptr;
    }
    s->connectEvent.sessionBack = s;
    s->receiveEvent.sessionBack = s;
    s->sendEvent.sessionBack = s;
    InterlockedIncrement((volatile LONG*)&s->disconnectCount); // AllocSession starts at 1
    return s;
}

void FreeEngineSession(IoSessionState* s)
{
    if (!s) return;
    delete[] s->sendWsaBuf;
    delete[] s->receiveBuffer;
    DeleteCriticalSection(&s->sendInfoLock);
    free(s);
}

EngineNode* CreateEngineNode(IoThreadPool* pool, int nodeType, const char* ip, uint16_t port,
                             int recvBuf, int sndBuf)
{
    if (!pool || !ip || strlen(ip) == 0 || strlen(ip) >= 64 || recvBuf <= 0 || sndBuf <= 0)
        return nullptr;
    if (nodeType == 1 && port == 0) return nullptr;

    EngineNode* node = (EngineNode*)calloc(1, sizeof(EngineNode));
    if (!node) return nullptr;
    node->nodeType = nodeType;
    node->nodeSocket = INVALID_SOCKET;
    strncpy_s(node->srcIp, sizeof(node->srcIp), ip, _TRUNCATE);
    node->srcPort = port;
    node->receiveBufferSize = recvBuf;
    node->sendBufferSize = sndBuf;
    node->pool = pool;
    InitializeCriticalSection(&node->freeSendInfoLock);
    InterlockedIncrement((volatile LONG*)&pool->referenceCount);

    // Only a TCP-server node binds/listens; a client node binds each outgoing
    // socket to srcIp:srcPort just before ConnectEx (§7.4).
    if (nodeType == 1 && !RequestTcpListen(node))
    {
        DeleteCriticalSection(&node->freeSendInfoLock);
        InterlockedDecrement((volatile LONG*)&pool->referenceCount);
        free(node);
        return nullptr;
    }
    return node;
}

bool RequestTcpListen(EngineNode* node)
{
    // rva 0x58760 (L89934): getaddrinfo(srcIp, srcPort), bind, listen(1).
    if (!node) return false;
    char portStr[16];
    _itoa_s((int)node->srcPort, portStr, sizeof(portStr), 10);
    addrinfo hints{};
    hints.ai_flags = 0;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    addrinfo* addrs = nullptr;
    if (getaddrinfo(node->srcIp, portStr, &hints, &addrs) != 0 || !addrs) return false;

    node->nodeSocket = CreateOverlappedTcpSocket();
    bool ok = false;
    if (node->nodeSocket != INVALID_SOCKET &&
        node->pool->AssociateSocket(node->nodeSocket) &&
        bind(node->nodeSocket, addrs->ai_addr, (int)addrs->ai_addrlen) == 0 &&
        listen(node->nodeSocket, 1) == 0)
    {
        ok = true;
    }
    freeaddrinfo(addrs);
    if (!ok)
    {
        if (node->nodeSocket != INVALID_SOCKET) closesocket(node->nodeSocket);
        node->nodeSocket = INVALID_SOCKET;
    }
    return ok;
}

void DestroyEngineNode(EngineNode* node)
{
    if (!node) return;
    if (node->nodeSocket != INVALID_SOCKET)
    {
        closesocket(node->nodeSocket);
        node->nodeSocket = INVALID_SOCKET;
    }
    EnterCriticalSection(&node->freeSendInfoLock);
    send_info* si = node->freeSendInfo;
    while (si)
    {
        send_info* next = si->next;
        free(si);
        si = next;
    }
    node->freeSendInfo = nullptr;
    LeaveCriticalSection(&node->freeSendInfoLock);
    DeleteCriticalSection(&node->freeSendInfoLock);
    if (node->pool) InterlockedDecrement((volatile LONG*)&node->pool->referenceCount);
    free(node);
}

send_info* AllocSendInfo(EngineNode* node)
{
    send_info* si = nullptr;
    EnterCriticalSection(&node->freeSendInfoLock);
    si = node->freeSendInfo;
    if (si) node->freeSendInfo = si->next;
    LeaveCriticalSection(&node->freeSendInfoLock);
    if (!si) si = (send_info*)calloc(1, sizeof(send_info));
    if (si) memset(si, 0, sizeof(send_info));
    return si;
}

void FreeSendInfo(EngineNode* node, send_info* si)
{
    if (!si) return;
    EnterCriticalSection(&node->freeSendInfoLock);
    si->next = node->freeSendInfo;
    node->freeSendInfo = si;
    LeaveCriticalSection(&node->freeSendInfoLock);
}

// ---------------------------------------------------------------------------
// IoThreadPool::CreateTcpServer / CreateTcpClient (rva 0x576B0 / 0x57840)
// ---------------------------------------------------------------------------
TcpNode* IoThreadPool::CreateTcpServer(const char* ip, uint16_t port, int recvBuf, int sndBuf,
                                       TcpNodeHandler* handler)
{
    if (!ip || !handler) return nullptr;
    EngineNode* node = CreateEngineNode(this, 1, ip, port, recvBuf, sndBuf);
    if (!node) return nullptr;
    TcpNode* wrapper = new (std::nothrow) TcpNode(node, handler);
    if (!wrapper) { DestroyEngineNode(node); return nullptr; }
    node->wrapper = wrapper;
    InterlockedIncrement((volatile LONG*)&wrapper->referenceCount_); // placeholder
    wrapper->ReleaseReference();
    return wrapper;
}

TcpNode* IoThreadPool::CreateTcpClient(const char* ip, uint16_t port, int recvBuf, int sndBuf,
                                       TcpNodeHandler* handler)
{
    if (!ip || !handler) return nullptr;
    EngineNode* node = CreateEngineNode(this, 2, ip, port, recvBuf, sndBuf);
    if (!node) return nullptr;
    TcpNode* wrapper = new (std::nothrow) TcpNode(node, handler);
    if (!wrapper) { DestroyEngineNode(node); return nullptr; }
    node->wrapper = wrapper;
    InterlockedIncrement((volatile LONG*)&wrapper->referenceCount_);
    wrapper->ReleaseReference();
    return wrapper;
}

// ---------------------------------------------------------------------------
// TcpNode
// ---------------------------------------------------------------------------
TcpNode::TcpNode(void* nodeHandle, TcpNodeHandler* handler)
    : nodeHandle_(nodeHandle), tcpNodeHandler_(handler), referenceCount_(0), destroyed_(0),
      frontTcpSession_(nullptr), backTcpSession_(nullptr), frontFreeTcpSession_(nullptr),
      backFreeTcpSession_(nullptr), freeTcpSessionCount_(0)
{
    InitializeCriticalSection(&tcpSessionLock_);
}

TcpNode::~TcpNode()
{
    DeleteCriticalSection(&tcpSessionLock_);
}

void TcpNode::ReleaseReference()
{
    // Original sentinel: a decrement to -1 destroys the node (§7.8).
    if (InterlockedDecrement((volatile LONG*)&referenceCount_) == -1)
    {
        if (tcpNodeHandler_) tcpNodeHandler_->DestroyTcpNodeHandler(this);
        EngineNode* node = Engine();
        delete this;   // ~TcpNode deletes its CRITICAL_SECTION
        if (node) DestroyEngineNode(node);
    }
}

void TcpNode::PushBackTcpSession(TcpSession* s)
{
    EnterCriticalSection(&tcpSessionLock_);
    s->prevFreeTcpSession_ = nullptr;
    s->nextTcpSession_ = nullptr;
    if (backTcpSession_) backTcpSession_->nextTcpSession_ = s;
    else frontTcpSession_ = s;
    backTcpSession_ = s;
    LeaveCriticalSection(&tcpSessionLock_);
}

TcpSession* TcpNode::PopFrontTcpSession()
{
    EnterCriticalSection(&tcpSessionLock_);
    TcpSession* s = frontTcpSession_;
    if (s)
    {
        frontTcpSession_ = s->nextTcpSession_;
        if (!frontTcpSession_) backTcpSession_ = nullptr;
        s->nextTcpSession_ = nullptr;
    }
    LeaveCriticalSection(&tcpSessionLock_);
    return s;
}

void TcpNode::PushBackFreeTcpSession(TcpSession* s)
{
    EnterCriticalSection(&tcpSessionLock_);
    s->prevFreeTcpSession_ = backFreeTcpSession_;
    s->nextFreeTcpSession_ = nullptr;
    if (backFreeTcpSession_) backFreeTcpSession_->nextFreeTcpSession_ = s;
    else frontFreeTcpSession_ = s;
    backFreeTcpSession_ = s;
    ++freeTcpSessionCount_;
    LeaveCriticalSection(&tcpSessionLock_);
}

bool TcpNode::EraseFreeTcpSession(TcpSession* s)
{
    EnterCriticalSection(&tcpSessionLock_);
    bool found = false;
    TcpSession* cur = frontFreeTcpSession_;
    while (cur)
    {
        if (cur == s)
        {
            if (cur->prevFreeTcpSession_) cur->prevFreeTcpSession_->nextFreeTcpSession_ = cur->nextFreeTcpSession_;
            else frontFreeTcpSession_ = cur->nextFreeTcpSession_;
            if (cur->nextFreeTcpSession_) cur->nextFreeTcpSession_->prevFreeTcpSession_ = cur->prevFreeTcpSession_;
            else backFreeTcpSession_ = cur->prevFreeTcpSession_;
            cur->prevFreeTcpSession_ = cur->nextFreeTcpSession_ = nullptr;
            --freeTcpSessionCount_;
            found = true;
            break;
        }
        cur = cur->nextFreeTcpSession_;
    }
    LeaveCriticalSection(&tcpSessionLock_);
    return found;
}

TcpSession* TcpNode::PopFrontFreeTcpSession()
{
    EnterCriticalSection(&tcpSessionLock_);
    TcpSession* s = frontFreeTcpSession_;
    if (s)
    {
        frontFreeTcpSession_ = s->nextFreeTcpSession_;
        if (!frontFreeTcpSession_) backFreeTcpSession_ = nullptr;
        else frontFreeTcpSession_->prevFreeTcpSession_ = nullptr;
        s->prevFreeTcpSession_ = s->nextFreeTcpSession_ = nullptr;
        --freeTcpSessionCount_;
    }
    LeaveCriticalSection(&tcpSessionLock_);
    return s;
}

int TcpNode::CreateFreeTcpSession(int n)
{
    // rva 0x56AA0 (L87828).
    if (n <= 0 || destroyed_) return -1;
    EngineNode* engine = Engine();
    for (int i = 0; i < n; ++i)
    {
        if (engine->destroyCount > 0) break;
        InterlockedIncrement((volatile LONG*)&engine->maxSessionCount);
        IoSessionState* es = AllocEngineSession(engine);
        if (!es)
        {
            InterlockedDecrement((volatile LONG*)&engine->maxSessionCount);
            break;
        }
        TcpSession* ts = new (std::nothrow) TcpSession(this, es);
        if (!ts || ts->InitSession() != 0)
        {
            delete ts;
            FreeEngineSession(es);
            InterlockedDecrement((volatile LONG*)&engine->maxSessionCount);
            break;
        }
        es->appData = ts;
        InterlockedIncrement((volatile LONG*)&referenceCount_);
        PushBackFreeTcpSession(ts);
    }
    return 0;
}

int TcpNode::ConnectTcpSession(const char* ip, uint16_t port, void* appData)
{
    // rva 0x56E30 (L88086).
    if (destroyed_) return -1;
    TcpSession* ts = PopFrontFreeTcpSession();
    if (!ts) return -1;
    ts->SetAppData(appData);
    bool ok = false;
    if (Engine()->nodeType == 1)
        ok = ts->RequestTcpAccept();
    else
        ok = ts->RequestTcpConnect(ip, port);
    if (!ok)
    {
        ts->SetAppData(nullptr);
        PushBackFreeTcpSession(ts);
        return -1;
    }
    ts->SetInUse(true);
    PushBackTcpSession(ts);
    InterlockedIncrement((volatile LONG*)&Engine()->availableSessionCount);
    return 0;
}

int TcpNode::ConnectTcpSession(int count, const char* ip, uint16_t port, int* results)
{
    int ok = 0;
    for (int i = 0; i < count; ++i)
    {
        int r = ConnectTcpSession(ip, port, nullptr);
        if (results) results[i] = r;
        if (r == 0) ++ok;
    }
    return ok;
}

void TcpNode::TopUpPendingAccepts(int desired)
{
    if (desired <= 0 || destroyed_) return;
    EngineNode* engine = Engine();
    long pending = engine->availableSessionCount - engine->currentSessionCount;
    int toPost = desired - (int)pending;
    for (int i = 0; i < toPost; ++i)
    {
        TcpSession* ts = PopFrontFreeTcpSession();
        if (!ts) break;
        if (!ts->RequestTcpAccept())
        {
            PushBackFreeTcpSession(ts);
            break;
        }
        ts->SetInUse(true);
        PushBackTcpSession(ts);
        InterlockedIncrement((volatile LONG*)&engine->availableSessionCount);
    }
}

int TcpNode::GetCurrentTcpSessionCount() const
{
    EngineNode* e = Engine();
    return e ? (int)e->currentSessionCount : -1;
}
int TcpNode::GetAvailableTcpSessionCount() const
{
    EngineNode* e = Engine();
    return e ? (int)e->availableSessionCount : -1;
}
int TcpNode::GetMaxTcpSessionCount() const
{
    EngineNode* e = Engine();
    return e ? (int)e->maxSessionCount : -1;
}

void TcpNode::OnConnectComplete(TcpSession* ts, const char* ip, uint16_t port, int result)
{
    // rva 0x56FE0 (L88214) + TcpNodeHandlerServerTemplate::ConnectHandler (0xC910).
    if (ip && port) ts->SetDstAddr(ip, port);
    if (tcpNodeHandler_) tcpNodeHandler_->ConnectTcpSessionHandler(this, ts, result);

    EngineNode* engine = Engine();
    if (result == 0)
    {
        // Failed accept/connect: undo the pending-accept accounting and
        // reclaim the pooled TcpSession for the next attempt.
        InterlockedDecrement((volatile LONG*)&engine->availableSessionCount);
        if (engine->destroyCount > 0) InterlockedDecrement((volatile LONG*)&engine->currentSessionCount);
        ts->SetInUse(false);
        PushBackFreeTcpSession(ts);
    }
    // result != 0: the TcpSession stays checked out for the life of the
    // connection and is returned to the pool by OnDisconnect.
}

void TcpNode::OnDisconnect(TcpSession* ts)
{
    // rva 0x57090 (L88265).  Unlink from the active list, notify the app,
    // then return the pooled TcpSession to the free list.
    EnterCriticalSection(&tcpSessionLock_);
    TcpSession* cur = frontTcpSession_;
    TcpSession* prev = nullptr;
    while (cur && cur != ts) { prev = cur; cur = cur->nextTcpSession_; }
    if (cur)
    {
        if (prev) prev->nextTcpSession_ = cur->nextTcpSession_;
        else frontTcpSession_ = cur->nextTcpSession_;
        if (!frontTcpSession_) backTcpSession_ = nullptr;
        cur->nextTcpSession_ = nullptr;
    }
    LeaveCriticalSection(&tcpSessionLock_);

    if (tcpNodeHandler_) tcpNodeHandler_->DisconnectTcpSessionHandler(this, ts);
    EngineNode* engine = Engine();
    InterlockedDecrement((volatile LONG*)&engine->currentSessionCount);
    ts->SetInUse(false);
    PushBackFreeTcpSession(ts);
}

void TcpNode::OnReceive(TcpSession* ts, char* data, int len)
{
    if (tcpNodeHandler_) tcpNodeHandler_->ReceiveDataHandler(this, ts, data, len);
}

void TcpNode::OnSend(TcpSession* ts, Packet* packet, int result)
{
    if (tcpNodeHandler_) tcpNodeHandler_->SendPacketHandler(this, ts, packet, result);
}

void TcpNode::OnDestroyNode()
{
    if (tcpNodeHandler_) tcpNodeHandler_->DestroyTcpNodeHandler(this);
}

int TcpNode::Destroy()
{
    // rva 0x56950 (L87733).
    if (InterlockedCompareExchange((volatile LONG*)&destroyed_, 1, 0) != 0) return 1;
    EngineNode* engine = Engine();
    InterlockedIncrement((volatile LONG*)&engine->destroyCount);
    for (;;)
    {
        TcpSession* ts = PopFrontTcpSession();
        if (!ts) break;
        ts->CloseSocket();
        ts->FlushPendingSends(0);
        if (ts->GetAppData() && tcpNodeHandler_)
            tcpNodeHandler_->DisconnectTcpSessionHandler(this, ts);
        FreeEngineSession(static_cast<IoSessionState*>(ts->sessionHandle_));
        delete ts;
        InterlockedDecrement((volatile LONG*)&referenceCount_);
    }
    for (;;)
    {
        TcpSession* ts = PopFrontFreeTcpSession();
        if (!ts) break;
        FreeEngineSession(static_cast<IoSessionState*>(ts->sessionHandle_));
        delete ts;
        InterlockedDecrement((volatile LONG*)&referenceCount_);
    }
    OnDestroyNode();
    ReleaseReference();
    return 0;
}

// ---------------------------------------------------------------------------
// TcpListener — the ListenerServer accept engine
// ---------------------------------------------------------------------------
TcpListener* TcpListener::Create(IoThreadPool* pool, TcpNodeHandler* handler, const Config& cfg)
{
    if (!pool || !handler || cfg.port == 0) return nullptr;
    return new (std::nothrow) TcpListener(pool, handler, cfg);
}

int TcpListener::Start()
{
    if (m_node) return 0;
    m_node = m_pool->CreateTcpServer(m_cfg.ip.c_str(), m_cfg.port, m_cfg.recvBuf,
                                     m_cfg.sndBuf, m_handler);
    if (!m_node) return -1;
    if (m_node->CreateFreeTcpSession(m_cfg.maxSessions) != 0) { Stop(); return -1; }
    Pump();
    return 0;
}

void TcpListener::Pump()
{
    if (m_node) m_node->TopUpPendingAccepts(m_cfg.maxSessions);
}

void TcpListener::Stop()
{
    if (m_node)
    {
        TcpNode* node = m_node;
        m_node = nullptr;
        node->Destroy();
    }
}

TcpListener::~TcpListener()
{
    Stop();
}

// ---------------------------------------------------------------------------
// TcpClient — minimal client-side node
// ---------------------------------------------------------------------------
TcpClient* TcpClient::Create(IoThreadPool* pool, const char* localIp, uint16_t localPort,
                             int recvBuf, int sndBuf, TcpNodeHandler* handler)
{
    if (!pool || !localIp || !handler) return nullptr;
    TcpClient* c = new (std::nothrow) TcpClient(pool, handler);
    if (!c) return nullptr;
    c->m_node = pool->CreateTcpClient(localIp, localPort, recvBuf, sndBuf, handler);
    if (!c->m_node) { delete c; return nullptr; }
    c->m_node->CreateFreeTcpSession(1);
    return c;
}

int TcpClient::Connect(const char* remoteIp, uint16_t remotePort, void* appData)
{
    if (!m_node || !remoteIp) return -1;
    return m_node->ConnectTcpSession(remoteIp, remotePort, appData);
}

void TcpClient::Close()
{
    if (m_node)
    {
        TcpNode* node = m_node;
        m_node = nullptr;
        node->Destroy();
    }
}
