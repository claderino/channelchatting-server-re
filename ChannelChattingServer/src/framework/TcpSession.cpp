// ============================================================================
// framework/TcpSession.cpp — engine socket IO + completion handling.
// REPORT_framework.md §4.9/§4.10:
//   RequestSend 0x58030, RequestReceive 0x58220, RequestTcpConnect 0x58380,
//   RequestTcpAccept 0x585E0, SendDataTo 0x58BE0, ProcessSendBuffer 0x58E30,
//   ProcessReceiveBuffer 0x59010, ProcessNetwork 0x59120.
// ============================================================================
#include "TcpNode.h"
#include "Session.h"
#include "ServerFramework.h"
#include "../util/Log.h"
#include <mswsock.h>
#include <mstcpip.h>
#include <vector>

// ---------------------------------------------------------------------------
// TcpSession wrapper
// ---------------------------------------------------------------------------
TcpSession::TcpSession(TcpNode* node, void* sessionHandle)
    : tcpNode_(node), sessionHandle_(sessionHandle), dstIp_(nullptr), dstPort_(0),
      appData_(nullptr), prevFreeTcpSession_(nullptr), nextFreeTcpSession_(nullptr),
      nextTcpSession_(nullptr)
{
}

TcpSession::~TcpSession()
{
    delete[] dstIp_;
    dstIp_ = nullptr;
}

int TcpSession::InitSession()
{
    if (!dstIp_)
    {
        dstIp_ = new (std::nothrow) char[0x40];
        if (!dstIp_) return -1;
    }
    memset(dstIp_, 0, 0x40);
    dstPort_ = 0;
    return 0;
}

int TcpSession::SetDstAddr(const char* ip, uint16_t port)
{
    if (!ip || port == 0) return -1;
    size_t n = strnlen(ip, 0x40);
    if (n == 0 || n == 0x40 || !dstIp_) return -1;
    memcpy(dstIp_, ip, n);
    dstIp_[n] = '\0';
    dstPort_ = port;
    return 0;
}

void TcpSession::CloseSocket()
{
    IoSessionState* st = State();
    if (!st) return;
    SOCKET old = st->sessionSocket;
    if (old == INVALID_SOCKET) return;
    if (InterlockedCompareExchange64((volatile LONG64*)&st->sessionSocket,
                                     (LONG64)INVALID_SOCKET, (LONG64)old) == (LONG64)old)
    {
        closesocket(old);
    }
}

void TcpSession::Disconnect()
{
    // rva 0x57420: ++disconnectCount == 1 -> disconnect-reference chain.
    IoSessionState* st = State();
    if (!st) return;
    if (InterlockedIncrement((volatile LONG*)&st->disconnectCount) != 1) return;

    CloseSocket();
    FlushPendingSends(0);

    TcpNode* node = tcpNode_;
    if (node) node->OnDisconnect(this);

    InterlockedDecrement((volatile LONG*)&st->disconnectReference2);
    ResetAfterDisconnect();
}

void TcpSession::ResetAfterDisconnect()
{
    IoSessionState* st = State();
    if (!st) return;
    st->connectEvent.overlapped.Internal = 0;
    st->connectEvent.overlapped.InternalHigh = 0;
    st->receiveEvent.overlapped.Internal = 0;
    st->receiveEvent.overlapped.InternalHigh = 0;
    st->sendEvent.overlapped.Internal = 0;
    st->sendEvent.overlapped.InternalHigh = 0;
    st->disconnectCount = 0;
    st->disconnectReference1 = 0;
    st->disconnectReference2 = 0;
    m_sendInFlight = false;
    m_inUse = false;
    if (dstIp_) memset(dstIp_, 0, 0x40);
    dstPort_ = 0;
    appData_ = nullptr;
}

// ---------------------------------------------------------------------------
// Accept / connect
// ---------------------------------------------------------------------------
bool TcpSession::RequestTcpAccept()
{
    IoSessionState* st = State();
    EngineNode* node = tcpNode_ ? tcpNode_->Engine() : nullptr;
    if (!st || !node || node->nodeSocket == INVALID_SOCKET ||
        st->sessionSocket != INVALID_SOCKET)
        return false;

    SOCKET s = CreateOverlappedTcpSocket();
    if (s == INVALID_SOCKET) return false;
    if (InterlockedCompareExchange64((volatile LONG64*)&st->sessionSocket,
                                     (LONG64)s, (LONG64)INVALID_SOCKET) != (LONG64)INVALID_SOCKET)
    {
        closesocket(s);
        return false;
    }

    // Resolve AcceptEx through WSAIoctl like ConnectEx, so the reconstruction
    // only needs ws2_32.lib (the original imports it from mswsock.dll).
    GUID acceptGuid = WSAID_ACCEPTEX;
    LPFN_ACCEPTEX acceptEx = nullptr;
    DWORD cb = 0;
    if (WSAIoctl(node->nodeSocket, SIO_GET_EXTENSION_FUNCTION_POINTER,
                 &acceptGuid, sizeof(acceptGuid), &acceptEx, sizeof(acceptEx), &cb,
                 nullptr, nullptr) == SOCKET_ERROR || !acceptEx)
    {
        CloseSocket();
        return false;
    }

    DWORD received = 0;
    memset(&st->connectEvent.overlapped, 0, sizeof(OVERLAPPED));
    st->connectEvent.sessionBack = st;
    BOOL ok = acceptEx(node->nodeSocket, s, st->outputBuffer, 0, 0, 128,
                       &received, &st->connectEvent.overlapped);
    if (!ok && WSAGetLastError() != WSA_IO_PENDING)
    {
        CloseSocket();
        return false;
    }
    return true;
}

bool TcpSession::RequestTcpConnect(const char* ip, uint16_t port)
{
    // rva 0x58380 (L89663): obtain ConnectEx, bind to node srcIp:srcPort
    // BEFORE ConnectEx (required by ConnectEx), then connect to the peer.
    IoSessionState* st = State();
    EngineNode* node = tcpNode_ ? tcpNode_->Engine() : nullptr;

    // Create the session socket on first use and bind it to the IOCP (the
    // original allocates the overlapped socket in the session init path).
    if (st->sessionSocket == INVALID_SOCKET)
    {
        SOCKET s = CreateOverlappedTcpSocket();
        st->sessionSocket = s;
        if (node->pool) node->pool->AssociateSocket(s);
    }

    GUID guid = WSAID_CONNECTEX;
    LPFN_CONNECTEX connectEx = nullptr;
    DWORD cb = 0;
    if (WSAIoctl(st->sessionSocket, SIO_GET_EXTENSION_FUNCTION_POINTER,
                 &guid, sizeof(guid), &connectEx, sizeof(connectEx), &cb,
                 nullptr, nullptr) == SOCKET_ERROR || !connectEx)
        return false;

    char portStr[16];
    _itoa_s((int)node->srcPort, portStr, sizeof(portStr), 10);
    addrinfo localHints{};
    localHints.ai_flags = 5; // AI_PASSIVE | AI_NUMERICSERV
    localHints.ai_family = AF_INET;
    localHints.ai_socktype = SOCK_STREAM;
    localHints.ai_protocol = IPPROTO_TCP;
    addrinfo* local = nullptr;
    if (getaddrinfo(node->srcIp, portStr, &localHints, &local) != 0 || !local)
        return false;
    if (bind(st->sessionSocket, local->ai_addr, (int)local->ai_addrlen) == SOCKET_ERROR)
    {
        freeaddrinfo(local);
        return false;
    }
    freeaddrinfo(local);

    _itoa_s((int)port, portStr, sizeof(portStr), 10);
    addrinfo remoteHints{};
    remoteHints.ai_flags = 4; // AI_NUMERICSERV
    remoteHints.ai_family = AF_INET;
    remoteHints.ai_socktype = SOCK_STREAM;
    remoteHints.ai_protocol = IPPROTO_TCP;
    addrinfo* remote = nullptr;
    if (getaddrinfo(ip, portStr, &remoteHints, &remote) != 0 || !remote)
        return false;
    st->addrinfo_ = remote;

    memset(&st->connectEvent.overlapped, 0, sizeof(OVERLAPPED));
    st->connectEvent.sessionBack = st;
    BOOL ok = connectEx(st->sessionSocket, remote->ai_addr, (int)remote->ai_addrlen,
                        nullptr, 0, nullptr, &st->connectEvent.overlapped);
    if (!ok && WSAGetLastError() != WSA_IO_PENDING)
    {
        freeaddrinfo(remote);
        st->addrinfo_ = nullptr;
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Receive / send
// ---------------------------------------------------------------------------
bool TcpSession::RequestReceive()
{
    // rva 0x58220 — exactly one outstanding WSARecv per session.
    IoSessionState* st = State();
    EngineNode* node = tcpNode_ ? tcpNode_->Engine() : nullptr;
    if (!st || !node || st->sessionSocket == INVALID_SOCKET) return false;

    memset(st->receiveBuffer, 0, node->receiveBufferSize);
    st->receiveWsaBuf.len = (ULONG)node->receiveBufferSize;
    st->receiveWsaBuf.buf = st->receiveBuffer;
    memset(&st->receiveEvent.overlapped, 0, sizeof(OVERLAPPED));
    st->receiveEvent.sessionBack = st;

    DWORD bytes = 0, flags = 0;
    int rc = WSARecv(st->sessionSocket, &st->receiveWsaBuf, 1, &bytes, &flags,
                     &st->receiveEvent.overlapped, nullptr);
    return rc == 0 || (rc == SOCKET_ERROR && WSAGetLastError() == WSA_IO_PENDING);
}

int TcpSession::SendDataTo(char* data, int len, void* param)
{
    // rva 0x58BE0.  Return 0 on success.
    IoSessionState* st = State();
    EngineNode* node = tcpNode_ ? tcpNode_->Engine() : nullptr;
    if (!st || !node || !data || len <= 0 || st->sessionSocket == INVALID_SOCKET) return 1;
    if (node->destroyCount > 0 || st->destroyCount > 0 || st->disconnectCount != 0) return 6;

    send_info* si = AllocSendInfo(node);
    if (!si) return 2;
    si->data = data;
    si->length = len;
    si->offset = 0;
    si->param = param;

    EnterCriticalSection(&st->sendInfoLock);
    if (st->backSendInfo) st->backSendInfo->next = si;
    else st->frontSendInfo = si;
    st->backSendInfo = si;
    LeaveCriticalSection(&st->sendInfoLock);

    if (!m_sendInFlight && !RequestSend()) return 5;
    return 0;
}

bool TcpSession::RequestSend()
{
    // rva 0x58030 — gather up to sendBufferSize bytes from the queue.
    IoSessionState* st = State();
    EngineNode* node = tcpNode_ ? tcpNode_->Engine() : nullptr;
    if (!st || !node || st->sessionSocket == INVALID_SOCKET) return false;

    int count = 0;
    int total = 0;
    EnterCriticalSection(&st->sendInfoLock);
    for (send_info* si = st->frontSendInfo; si && count < (int)(sizeof(m_sendWsaStore) / sizeof(m_sendWsaStore[0])); si = si->next)
    {
        int remain = si->length - si->offset;
        if (remain <= 0) continue;
        if (total + remain > node->sendBufferSize) remain = node->sendBufferSize - total;
        if (remain <= 0) break;
        m_sendWsaStore[count].len = (ULONG)remain;
        m_sendWsaStore[count].buf = si->data + si->offset;
        ++count;
        total += remain;
        if (total >= node->sendBufferSize) break;
    }
    LeaveCriticalSection(&st->sendInfoLock);

    if (count == 0) { m_sendInFlight = false; return true; }
    st->sendWsaBuf = m_sendWsaStore;
    st->sendWsaBufCount = count;
    memset(&st->sendEvent.overlapped, 0, sizeof(OVERLAPPED));
    st->sendEvent.sessionBack = st;

    DWORD bytes = 0;
    int rc = WSASend(st->sessionSocket, st->sendWsaBuf, (DWORD)st->sendWsaBufCount,
                     &bytes, 0, &st->sendEvent.overlapped, nullptr);
    if (rc == 0 || (rc == SOCKET_ERROR && WSAGetLastError() == WSA_IO_PENDING))
    {
        m_sendInFlight = true;
        return true;
    }
    return false;
}

int TcpSession::SendPacket(Packet* p)
{
    // rva 0x57450 — caller transfers one Packet reference on success.
    if (!p) return -1;
    int len = p->GetPacketLength();
    char* buf = p->GetPacketBuffer();
    int r = SendDataTo(buf, len, p);
    return (r == 0) ? 0 : -1;
}

bool TcpSession::ProcessReceiveBuffer(DWORD bytes)
{
    // rva 0x59010.
    if (bytes == 0) return false;
    IoSessionState* st = State();
    if (!st || !tcpNode_) return false;
    tcpNode_->OnReceive(this, st->receiveBuffer, (int)bytes);
    return true;
}

bool TcpSession::ProcessSendBuffer(DWORD bytes)
{
    // rva 0x58E30 — drain fully-sent send_info entries and release their Packets.
    if (bytes == 0) return false;
    IoSessionState* st = State();
    EngineNode* node = tcpNode_ ? tcpNode_->Engine() : nullptr;
    if (!st || !node) return false;

    struct Completion { Packet* packet; };
    std::vector<Completion> completed;
    DWORD remaining = bytes;
    bool progress = false;

    EnterCriticalSection(&st->sendInfoLock);
    while (st->frontSendInfo && remaining > 0)
    {
        send_info* si = st->frontSendInfo;
        int left = si->length - si->offset;
        if (left <= 0)
        {
            st->frontSendInfo = si->next;
            if (!st->frontSendInfo) st->backSendInfo = nullptr;
            completed.push_back({ (Packet*)si->param });
            FreeSendInfo(node, si);
            continue;
        }
        if ((DWORD)left > remaining)
        {
            si->offset += (int)remaining;
            remaining = 0;
            progress = true;
            break;
        }
        remaining -= (DWORD)left;
        st->frontSendInfo = si->next;
        if (!st->frontSendInfo) st->backSendInfo = nullptr;
        completed.push_back({ (Packet*)si->param });
        FreeSendInfo(node, si);
        progress = true;
    }
    LeaveCriticalSection(&st->sendInfoLock);

    for (auto& c : completed)
        tcpNode_->OnSend(this, c.packet, 1);
    m_sendInFlight = false;   // send completed; the completion handler re-arms if more is queued
    return progress;
}

void TcpSession::FlushPendingSends(int result)
{
    // rva 0x58930 (disconnect path): flush the queue with result=0.
    IoSessionState* st = State();
    EngineNode* node = tcpNode_ ? tcpNode_->Engine() : nullptr;
    if (!st || !node) return;
    std::vector<Packet*> packets;
    EnterCriticalSection(&st->sendInfoLock);
    while (st->frontSendInfo)
    {
        send_info* si = st->frontSendInfo;
        st->frontSendInfo = si->next;
        if (!st->frontSendInfo) st->backSendInfo = nullptr;
        if (si->param) packets.push_back((Packet*)si->param);
        FreeSendInfo(node, si);
    }
    LeaveCriticalSection(&st->sendInfoLock);
    for (Packet* p : packets) tcpNode_->OnSend(this, p, result);
    m_sendInFlight = false;
}

// ---------------------------------------------------------------------------
// ProcessNetwork — completion dispatch (rva 0x59120, L90631)
// ---------------------------------------------------------------------------
void ProcessNetwork(IOCB_OVERLAPPED* ov, BOOL ok, DWORD bytes)
{
    if (!ov) return;
    // The engine stores a back-pointer to the session immediately after the
    // 0x20-byte OVERLAPPED (connectEvent @+8 -> back ptr @+0x28).
    void* back = *reinterpret_cast<void**>(reinterpret_cast<char*>(ov) + 0x20);
    IoSessionState* st = static_cast<IoSessionState*>(back);
    TcpSession* ts = static_cast<TcpSession*>(st->appData);
    EngineNode* node = st->node;
    if (!ts || !node) return;

    if (&ov->overlapped == &st->connectEvent.overlapped)
    {
        char ip[64] = "0.0.0.0";
        uint16_t port = 0;
        // A refused ConnectEx can complete with ok==TRUE on some stacks; check SO_ERROR.
        int soErr = 0; int soLen = sizeof(soErr);
        if (ok && st->sessionSocket != INVALID_SOCKET)
            getsockopt(st->sessionSocket, SOL_SOCKET, SO_ERROR, (char*)&soErr, &soLen);
        if (ok && soErr == 0 && st->sessionSocket != INVALID_SOCKET)
        {
            if (node->nodeType == 1)
            {
                // SO_UPDATE_ACCEPT_CONTEXT = 0x700B (rva 0x59120, L90631).
                setsockopt(st->sessionSocket, SOL_SOCKET, 0x700B,
                           (const char*)&node->nodeSocket, sizeof(node->nodeSocket));
            }
            else
            {
                // SO_UPDATE_CONNECT_CONTEXT = 0x7010.
                setsockopt(st->sessionSocket, SOL_SOCKET, 0x7010, nullptr, 0);
            }
            // Resolve the peer address with getpeername + getnameinfo.
            sockaddr_in peer{};
            int peerLen = sizeof(peer);
            if (getpeername(st->sessionSocket, (sockaddr*)&peer, &peerLen) == 0)
            {
                char serv[16];
                if (getnameinfo((sockaddr*)&peer, peerLen, ip, sizeof(ip), serv, sizeof(serv),
                                NI_NUMERICHOST | NI_NUMERICSERV) == 0)
                    port = (uint16_t)atoi(serv);
            }
            st->disconnectCount = 0;
            st->disconnectReference2 = 0;
            InterlockedIncrement((volatile LONG*)&node->currentSessionCount);
            InterlockedIncrement((volatile LONG*)&st->disconnectReference2);
            ts->SetDstAddr(ip, port);
            node->wrapper->OnConnectComplete(ts, ip, port, 1);
            if (!ts->RequestReceive())
            {
                ts->Disconnect();
                InterlockedDecrement((volatile LONG*)&st->disconnectReference2);
            }
        }
        else
        {
            node->wrapper->OnConnectComplete(ts, nullptr, 0, 0);
            ts->CloseSocket();
            // Return the session to the free pool so the client can retry
            // (the original re-arms via the INVALID_SOCKET cmpxchg sentinel).
            ts->SetInUse(false);
            node->wrapper->PushBackFreeTcpSession(ts);
        }
        return;
    }

    if (&ov->overlapped == &st->receiveEvent.overlapped)
    {
        if (ok && bytes > 0 && ts->ProcessReceiveBuffer(bytes))
        {
            if (!ts->RequestReceive()) ts->Disconnect();
        }
        else
        {
            ts->Disconnect();
        }
        return;
    }

    if (&ov->overlapped == &st->sendEvent.overlapped)
    {
        if (!ok)
        {
            ts->Disconnect();
            return;
        }
        ts->ProcessSendBuffer(bytes);
        EnterCriticalSection(&st->sendInfoLock);
        bool more = (st->frontSendInfo != nullptr);
        LeaveCriticalSection(&st->sendInfoLock);
        if (more)
        {
            if (!ts->RequestSend()) ts->Disconnect();
        }
        else
        {
            // Release the in-flight send reference (dR1 sentinel path).
            InterlockedDecrement((volatile LONG*)&st->disconnectReference1);
        }
        return;
    }
}
