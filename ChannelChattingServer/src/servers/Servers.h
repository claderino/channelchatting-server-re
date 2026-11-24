// ============================================================================
// servers/ — the five listener classes of the reconstructed ChannelChattingServer.
//
//   AccountServer      (CONNECTION_TYPE 6,  port 10241) — game clients; every
//                      framed packet is handed to ChattingPacketParserHandler.
//   A2GServer          (CONNECTION_TYPE 24, port 10254) — game-server link:
//                      G2A registration/auth/guild/logout + A2G replies.
//   GateServer         (CONNECTION_TYPE 25, port 20241) — uuid-demultiplexing
//                      client proxy (REPORT_interserver.md §4).
//   Watchdog           (CONNECTION_TYPE 255,port 10255) — runtime stats responder.
//   ManagementServer   (CONNECTION_TYPE 23, port 10261) — GM 0x48xx protocol.
//
// Wire format (REPORT_interserver.md §§2.1, 3.2, 5.2): u16 length | u16 type |
// payload.  `length` includes the 4-byte header.  See ../protocol/Packets.h.
//
// Original object model: ServerTemplate<S,SESS> over an IOCP TcpNode with a
// PacketParser (headerLength = 2 = the u16 length).  The reconstruction uses a
// thread-per-connection recv loop with the same framing rule and virtual hooks
// (OnConnected/OnFrame/OnDisconnected) so each module keeps its own dispatch
// table and session map.  See analysis/REPORT_framework.md §4.
// ============================================================================
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include "../util/PacketPrimitives.h"   // ncUuid
// NOTE (compile shim): FrameworkCommon.h:182 currently passes a SOCKET
// (INVALID_SOCKET) to InterlockedCompareExchangePointer without a cast.  We
// include windows.h first (so its own macro exists) and then locally redirect
// that macro only while including the framework header, keeping this module
// compile-clean.  The framework owner can fix the header in place later.
#ifndef _WINSOCK_DEPRECATED_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#endif
#include <winsock2.h>
#include <windows.h>
#undef InterlockedCompareExchangePointer
#define InterlockedCompareExchangePointer(dst, exch, cmp) \
    _InterlockedCompareExchangePointer((volatile PVOID*)(dst), (PVOID)(exch), (PVOID)(cmp))
#include "../framework/ServerFramework.h"
#undef InterlockedCompareExchangePointer
#include "../util/Config.h"
#include "../util/PacketPrimitives.h"   // ncUuid, _P_String, _P_Binary, ...
#include <cstdint>
#include <cstring>
#include <vector>
#include <map>
#include <list>
#include <mutex>
#include <string>

class Session;   // opaque chat-side account session (defined by the chat agent)

// ----------------------------------------------------------------------------
// One accepted TCP connection.  Owns the partial-frame stash ("PacketParser"
// in the original) and the per-module session object in appData.
// ----------------------------------------------------------------------------
struct ServerConnection
{
    SOCKET               sock = INVALID_SOCKET;
    char                 peerIp[64] = {};
    uint16_t             peerPort = 0;
    std::vector<unsigned char> inbox;     // bytes received but not yet dispatched
    void*                appData = nullptr;   // module session (GameServerSession etc.)
    bool                 closing = false;
    std::mutex           sendLock;
};

// ----------------------------------------------------------------------------
// Generic listener: bind/listen + accept loop + u16-length framing.
// Derived classes override OnFrame() (dispatch) and optionally the connect /
// disconnect hooks.  SendPacket<T>() uses a WritePacket_* object's
// GetLength()/Write() pair, matching SendServerPacket (rva 0x6990).
// ----------------------------------------------------------------------------
class ListenerServer : public IConnection
{
public:
    ListenerServer(uint16_t port, int32_t maxSessions, int32_t recvBuf, int32_t sendBuf);
    ~ListenerServer() override;

    int  StartService() override;   // WSAStartup + socket/bind/listen + accept thread
    void StopService() override;    // stop flag + close sockets + join threads

    // Module identity (original: GetServerName(), static wide literals).
    virtual const char* GetServerName() const { return "ListenerServer"; }

    uint16_t m_port;
    int32_t  m_maxSessions, m_recvBuf, m_sendBuf;
    SOCKET   m_listen = INVALID_SOCKET;

    // Public so the module statics can send results through a session's
    // connection without befriending every derived server.
    bool SendRaw(ServerConnection* c, const unsigned char* buf, int len);
    template <class T> bool SendPacket(ServerConnection* c, T& pkt)
    {
        if (!c || c->closing) return false;
        const int len = pkt.GetLength();
        if (len < 4) return false;
        std::vector<unsigned char> buf((size_t)len);
        if (!pkt.Write(buf.data())) return false;
        return SendRaw(c, buf.data(), len);
    }
    void CloseConnection(ServerConnection* c);

protected:
    // --- module hooks -------------------------------------------------------
    virtual void OnConnected(ServerConnection* c) { (void)c; }
    virtual void OnDisconnected(ServerConnection* c) { (void)c; }
    virtual void OnFrame(ServerConnection* c, const unsigned char* buf, int len) = 0;
    virtual void OnIdle() {}                 // called ~1/s by the accept loop

    // --- threading ---------------------------------------------------------
    void AcceptThread();
    void ClientThread(ServerConnection* c);

    volatile bool                 m_stop = false;
    HANDLE                        m_acceptThread = nullptr;
    std::vector<HANDLE>           m_clientThreads;
    std::vector<ServerConnection*> m_conns;
    std::mutex                    m_connsLock;
    unsigned long                 m_timeoutMs = 0;   // framework timeout period
};

// ----------------------------------------------------------------------------
// AccountServer — client listener.  The accept loop feeds each framed packet
// to the packet handler implemented by the protocol agent.
//
// The three statics below are EXTERN DEPENDENCIES: declared here, defined by
// the chat/protocol agent.  (src/chat/Domain.h:437, 465, 469; report §2.5/§2.7.)
// ----------------------------------------------------------------------------
class AccountServer : public ListenerServer
{
public:
    AccountServer(uint16_t port, int32_t maxSessions, int32_t recvBuf, int32_t sendBuf);
    ~AccountServer() override;
    static AccountServer* GetInstance();
    const char* GetServerName() const override { return "AccountServer"; }

    static bool AuthenticateUserResult(class Session* s, unsigned int cause,
                                       unsigned int available, unsigned int result,
                                       unsigned long long dbCharacterId,
                                       unsigned long long externalAccountId);
    static void KickUser(wchar_t* key);
    static void ChangeChattingAvailable(wchar_t* key, int available);

    // channel limits (defaults 256 / 24 per REPORT_chatlogic.md §1.2)
    static uint32_t GetChannelMaxUserLimit();
    static uint32_t GetChannelMaxSpeakerLimit();

    // transport bridge (AccountServer.cpp): session <-> ServerConnection map,
    // send hook for ChattingPacketParserHandler, and the close path used by
    // ChatDomain::DisconnectSession.
    static void AttachSession(Session* s, ServerConnection* c);
    static void DetachSession(Session* s);
    static int  TransportSend(Session* s, const unsigned char* buf, int len);
    static void CloseSessionTransport(Session* s);

    // voice result sends / broadcasts (consumed by the voice bridge)
    static int Send_S2C_ACTIVATE_VOICECHAT_RESULT(ncUuid, int, uint32_t, uint32_t, int, uint32_t, int);
    static int Send_S2C_DEACTIVATE_VOICECHAT_RESULT(ncUuid, int, uint32_t, uint32_t);
    static int Send_S2C_START_VOICECHAT_RESULT(ncUuid, int, uint32_t, uint32_t, char*, uint16_t, char*, uint16_t, unsigned char*, uint32_t, uint32_t, int);
    static int Send_S2C_STOP_VOICECHAT_RESULT(ncUuid, int, uint32_t, uint32_t);
    static int Send_S2C_MUTE_USER_RESULT(ncUuid, int, uint32_t, ncUuid, uint32_t);
    static int Send_S2C_UNMUTE_USER_RESULT(ncUuid, int, uint32_t, ncUuid, uint32_t);
    static int Send_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT(ncUuid, int, uint32_t);
    static int BroadcastVoicechatActivated(uint32_t, ncUuid, int, uint32_t, int);
    static int BroadcastVoicechatDeactivated(uint32_t, ncUuid, int);
    static int BroadcastVoicechatStarted(uint32_t, ncUuid, uint32_t, int);
    static int BroadcastVoicechatStopped(uint32_t, ncUuid);
    static int BroadcastUserMuted(uint32_t, ncUuid, ncUuid);
    static int BroadcastUserUnmuted(uint32_t, ncUuid, ncUuid);
    static int BroadcastVoicechatPropertyChanged(uint32_t, ncUuid, uint32_t, int, int);

protected:
    void OnConnected(ServerConnection* c) override;
    void OnDisconnected(ServerConnection* c) override;
    void OnFrame(ServerConnection* c, const unsigned char* buf, int len) override;
};

// ----------------------------------------------------------------------------
// A2GServer — game-server link (report §2).  The map is keyed by the u32
// ServerId widened to u64 exactly as in the original (udts L9529).
// ----------------------------------------------------------------------------
class GameServerSession
{
public:
    explicit GameServerSession(ServerConnection* c) : conn(c) {}
    ServerConnection* conn = nullptr;
    uint32_t  GameId = 0;
    uint32_t  ServerId = 0;
    volatile LONG Disconnected = 0;   // xchg with 1 in SetDisconnected (report §2.2)
    int       mUseForceDisconnect = 0;    // snapshot of A2GServer flag at registration

    void   Retain()   { ++m_ref; }
    void   Release()  { if (--m_ref <= 0) delete this; }
    bool   GetDisconnected() const { return Disconnected != 0; }
    void   SetDisconnected() { InterlockedExchange(&Disconnected, 1); }
    int    GetRef() const { return m_ref; }
private:
    int    m_ref = 0;
    ~GameServerSession() = default;       // released through Release()
    friend void GameServerSessionRelease(GameServerSession*);
};

class A2GServer : public ListenerServer
{
public:
    A2GServer(uint16_t port, int32_t maxSessions, int32_t recvBuf, int32_t sendBuf);
    ~A2GServer() override;
    static A2GServer* GetInstance();
    const char* GetServerName() const override { return "A2GServer"; }

    // Called from the chat/protocol agent (report §2.5/§2.6).
    static bool RequestAuthentication(uint64_t gameServerId, ncUuid uuid, const wchar_t* fullCharName);
    static bool RequestGuildAuthentication(uint64_t gameServerId, ncUuid uuid,
                                           const wchar_t* channelName, int cause);

    // GuildChannelRequestContainer equivalents (report §2.6): the chat side
    // parks a request here before sending A2G_AUTHENTICATE_GUILD; the G2A
    // result takes it back by channel name.  `session` is the opaque chat
    // Session* used to deliver an async failure result on timeout.
    static void AddGuildChannelCreateReq(Session* session, ncUuid uuid,
                const wchar_t* channelName, uint8_t isPublic, const wchar_t* password,
                int maxMember, int msgId, int msgType, uint32_t race);
    static void AddGuildChannelJoinReq(Session* session, ncUuid uuid,
                const wchar_t* channelName, const wchar_t* password, int msgId, int msgType);

    // Pending guild request timeout sweep (Job::m_reqTime, Domain.h:218-234).
    void CheckRequestTimeouts();

protected:
    void OnConnected(ServerConnection* c) override;
    void OnDisconnected(ServerConnection* c) override;
    void OnFrame(ServerConnection* c, const unsigned char* buf, int len) override;
    void OnIdle() override { CheckRequestTimeouts(); }

private:
    int Recv_G2A_GAME_SERVER_ID(GameServerSession* gs, const unsigned char* buf);
    int Recv_G2A_KEEP_ALIVE(GameServerSession* gs, const unsigned char* buf);
    int Recv_G2A_LOGOUT_NOTIFY(GameServerSession* gs, const unsigned char* buf);
    int Recv_MSG_G2A_CHATTING_AVAILABLE(GameServerSession* gs, const unsigned char* buf);
    int Recv_G2A_AUTHENTICATE_USER_RESULT(GameServerSession* gs, const unsigned char* buf);
    int Recv_G2A_AUTHENTICATE_GUILD_RESULT(GameServerSession* gs, const unsigned char* buf);
    int Send_A2G_PROTOCOL_VERSION(GameServerSession* gs);
    int Send_A2G_AUTHENTICATE(GameServerSession* gs, const wchar_t* name, ncUuid uuid, int cause, bool guild);

    bool AddGameServer(GameServerSession* gs);
    GameServerSession* FindGameServer(uint64_t id);   // caller must Release()
    void RemoveGameServer(uint32_t id);
    void DumpCurrentList();

public:
    // config snapshot from GAME_SERVER_CONNECTION_RULE (report §2.3)
    int mUseConnectionOverwrite = 0;
    int mUseForceDisconnect = 0;
    int mIsConnectionDetailLogEnable = 0;
};

// ----------------------------------------------------------------------------
// GateServer — one TCP connection multiplexes several account sessions.
// m_preSessionList: sessions created by NP_LOGIN, not yet bound to a uuid.
// m_accountSessionMap: uuid -> logged-in account session (report §4.2).
// ----------------------------------------------------------------------------
class GateSession
{
public:
    explicit GateSession(ServerConnection* c) : conn(c) { InitializeCriticalSection(&m_preLock); InitializeCriticalSection(&m_accountLock); }
    ~GateSession() { DeleteCriticalSection(&m_preLock); DeleteCriticalSection(&m_accountLock); }

    ServerConnection* conn = nullptr;
    CRITICAL_SECTION  m_preLock;
    CRITICAL_SECTION  m_accountLock;
    std::vector<Session*> m_preSessionList;
    std::multimap<ncUuid, Session*> m_accountSessionMap;
};

class GateServer : public ListenerServer
{
public:
    GateServer(uint16_t port, int32_t maxSessions, int32_t recvBuf, int32_t sendBuf);
    ~GateServer() override;
    static GateServer* GetInstance();
    const char* GetServerName() const override { return "GateServer"; }

    // Called by the chat module after login / logout (report §4.4).
    static void RegisterSessionInGate(ncUuid uuid, Session* s);
    static void RemoveSessionInGate(Session* s);

protected:
    void OnConnected(ServerConnection* c) override;
    void OnDisconnected(ServerConnection* c) override;
    void OnFrame(ServerConnection* c, const unsigned char* buf, int len) override;
};

// ----------------------------------------------------------------------------
// Watchdog — passive 0x0803 runtime-info responder (report §5).
// ----------------------------------------------------------------------------
class WatchdogSession
{
public:
    explicit WatchdogSession(ServerConnection* c) : conn(c) {}
    ServerConnection* conn = nullptr;
};

class Watchdog : public ListenerServer
{
public:
    Watchdog(uint16_t port, int32_t maxSessions, int32_t recvBuf, int32_t sendBuf);
    ~Watchdog() override;
    static Watchdog* GetInstance();
    const char* GetServerName() const override { return "Watchdog"; }
protected:
    void OnConnected(ServerConnection* c) override;
    void OnDisconnected(ServerConnection* c) override;
    void OnFrame(ServerConnection* c, const unsigned char* buf, int len) override;
};

// ----------------------------------------------------------------------------
// ManagementServer — GM 0x48xx protocol + commandQueue worker (report §3).
// ----------------------------------------------------------------------------
class ManagementSession
{
public:
    explicit ManagementSession(ServerConnection* c) : conn(c) { conn->appData = this; }
    ServerConnection* conn = nullptr;
    uint32_t m_gmUid = 0;              // 0 until C2S_GM_LOGIN (report §3.3)
    void SetGmUId(uint32_t id) { m_gmUid = id; }
};

class ManagementServer : public ListenerServer
{
public:
    ManagementServer(uint16_t port, int32_t maxSessions, int32_t recvBuf, int32_t sendBuf);
    ~ManagementServer() override;
    static ManagementServer* GetInstance();
    const char* GetServerName() const override { return "ManagementServer"; }

    static uint32_t GetNewGmUid();              // InterlockedIncrement, first id = 1
    static void*   FindSession(uint32_t gmUid);
    static void    AddSession(uint32_t gmUid, void* s);
    static void    DeleteSession(void* s);
    static void    QueueCommand(uint16_t key, void* value);
    static void    RemoveCommand(void* value);

protected:
    void OnConnected(ServerConnection* c) override;
    void OnDisconnected(ServerConnection* c) override;
    void OnFrame(ServerConnection* c, const unsigned char* buf, int len) override;

private:
    int Proc_C2S_GM_LOGIN(ManagementSession* s, const unsigned char* buf);
    int Proc_C2S_READY_CHATID(ManagementSession* s, const unsigned char* buf);
    int Proc_C2S_GET_CHATID(ManagementSession* s, const unsigned char* buf);
    int Proc_C2S_LOGIN_STATES_BY_CHATID(ManagementSession* s, const unsigned char* buf);
    int Proc_C2S_LOGIN_STATES_BY_CHATNAME(ManagementSession* s, const unsigned char* buf);
    int Proc_C2S_REQUEST_KICK(ManagementSession* s, const unsigned char* buf);
    int Proc_C2S_DESTROY_CHANNEL(ManagementSession* s, const unsigned char* buf);
    int Proc_C2S_SEARCH_CHANNEL(ManagementSession* s, const unsigned char* buf);
    int Proc_C2S_SEARCH_JOINNED_CHANNEL(ManagementSession* s, const unsigned char* buf);
    int Proc_C2S_CHANGE_CHANNEL_OPERATOR(ManagementSession* s, const unsigned char* buf);
    int Proc_C2S_GET_SIGNATURE_KEY_RANGE(ManagementSession* s, const unsigned char* buf);
    int Proc_C2S_CHANNEL_CHATTING_BY_GM(ManagementSession* s, const unsigned char* buf);
    int Proc_C2S_BLOCK_USER_BY_GM(ManagementSession* s, const unsigned char* buf);
    int Proc_C2S_SET_OPEN_CHANNEL_BROADCAST(ManagementSession* s, const unsigned char* buf);

    static void CommandQueueWorker(void* param);
    static volatile bool s_queueStop;
    static HANDLE        s_queueThread;
};
