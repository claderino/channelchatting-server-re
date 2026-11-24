// ============================================================================
// framework/TcpSession.h — engine `session` (0x198) + C++ TcpSession (0x40).
// Layouts: udts.txt L25199-L25221 and L4428-L4449; semantics §4.8-§4.10.
// One outstanding WSARecv per session, WSASend serialised by sendInfoLock.
// ============================================================================
#pragma once
#include "FrameworkCommon.h"
#include "Packet.h"

struct EngineNode;
class TcpNode;
class Packet;

// Engine session: exactly the original 0x198-byte C struct.  Each of the three
// OVERLAPPED objects is followed at +0x20 by a back-pointer to this struct,
// which is how ProcessNetwork recovers it (rva 0x59120, L90631).
struct IoSessionState
{
    SOCKET         sessionSocket;      // +0x000
    IOCB_OVERLAPPED connectEvent;      // +0x008 (0x28)
    char           outputBuffer[128];  // +0x030
    addrinfo*      addrinfo_;          // +0x0b0
    IOCB_OVERLAPPED receiveEvent;      // +0x0b8 (0x28)
    WSABUF         receiveWsaBuf;      // +0x0e0
    char*          receiveBuffer;      // +0x0f0
    int32_t        dstAddrLen;         // +0x0f8
    unsigned char  _pad0fc[4];         // +0x0fc
    IOCB_OVERLAPPED sendEvent;         // +0x100 (0x28)
    WSABUF*        sendWsaBuf;         // +0x128
    int32_t        sendWsaBufCount;    // +0x130
    unsigned char  _pad134[4];         // +0x134
    CRITICAL_SECTION sendInfoLock;     // +0x138 (0x28)
    send_info*     frontSendInfo;      // +0x160
    send_info*     backSendInfo;       // +0x168
    int32_t        disconnectCount;    // +0x170
    int32_t        disconnectReference1;// +0x174
    int32_t        disconnectReference2;// +0x178
    int32_t        destroyCount;       // +0x17c
    int32_t        destroyReference;   // +0x180
    unsigned char  _pad184[4];         // +0x184
    void*          appData;            // +0x188 -> TcpSession* wrapper
    EngineNode*    node;               // +0x190
};
static_assert(sizeof(IoSessionState) == 0x198, "engine session layout");

class TcpSession
{
public:
    TcpSession(TcpNode* node, void* sessionHandle);
    ~TcpSession();

    void   Disconnect();                                   // rva 0x57420
    int    SendPacket(Packet* p);                          // rva 0x57450
    const char* GetDstIp() const { return dstIp_; }        // rva 0x2DC70
    uint16_t GetDstPort() const { return dstPort_; }       // rva 0x3190
    void   SetAppData(void* p) { appData_ = p; }           // rva 0x31A0
    void*  GetAppData() const { return appData_; }         // rva 0x49140
    int    SetDstAddr(const char* ip, uint16_t port);      // rva 0x57390
    int    InitSession();                                  // rva 0x57350

    IoSessionState* State() const { return static_cast<IoSessionState*>(sessionHandle_); }
    TcpNode* Node() const { return tcpNode_; }

    // Engine helpers (called by ProcessNetwork / TcpNode).
    bool RequestReceive();                                 // rva 0x58220
    bool RequestSend();                                    // rva 0x58030
    bool RequestTcpAccept();                               // rva 0x585E0
    bool RequestTcpConnect(const char* ip, uint16_t port); // rva 0x58380 (bind before ConnectEx)
    int  SendDataTo(char* data, int len, void* param);     // rva 0x58BE0
    bool ProcessReceiveBuffer(DWORD bytes);                // rva 0x59010
    bool ProcessSendBuffer(DWORD bytes);                   // rva 0x58E30
    void FlushPendingSends(int result);                    // rva 0x58930 flush path
    void ResetAfterDisconnect();                           // prepare for pool reuse
    void CloseSocket();                                    // rva 0x57FF0

    bool IsInUse() const { return m_inUse; }
    void SetInUse(bool v) { m_inUse = v; }
    bool IsSendInFlight() const { return m_sendInFlight; }

    TcpNode*    tcpNode_;            // +0x00
    void*       sessionHandle_;      // +0x08 (IoSessionState*)
    char*       dstIp_;              // +0x10 (new char[0x40])
    uint16_t    dstPort_;            // +0x18
    unsigned char _pad1a[6];         // +0x1a
    void*       appData_;            // +0x20 -> Session* (application session)
    TcpSession* prevFreeTcpSession_; // +0x28
    TcpSession* nextFreeTcpSession_; // +0x30
    TcpSession* nextTcpSession_;     // +0x38

private:
    // Bookkeeping kept after the 0x40-byte PDB-compatible prefix.
    bool m_inUse = false;
    bool m_sendInFlight = false;
    WSABUF m_sendWsaStore[16];
};
