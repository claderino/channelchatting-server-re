// ============================================================================
// auxclients/AuxClients.h — the outbound client subsystems, all gated by config
// toggles in the shipped XML (all disabled except the NP web gate):
//   WebGateClient   NP authentication web gate (127.0.0.1:6601)  — REPORT_interserver.md §6
//   RelayClientAgent voice-chat relay clients                     — §9 / REPORT_voice.md
//   LogClient / TLogClient / AionLogClient                        — §10
//   UicClient       Tencent content-inspection (UIC/TSS)          — §8
//   ChatTicket*     spam-reporting HTTP                           — §7
//
// WebGateClient is a faithful reconstruction of NpClientTemplate<WebGateClient>:
// it is simultaneously the TcpNodeHandler of a client-side TcpNode and the
// NpPacketParserHandler that receives the textual NP frame bodies.  Each
// instance owns one TCP session to <WEB_GATE IP:PORT>, exactly as the original
// (CreateClients(pool, connectSessionCount) creates `count` such instances;
// NpClientTemplate::Connect calls CreateFreeTcpSession(1) then
// ConnectTcpSession(serverAddress, port) — disasm L82670).
// ============================================================================
#pragma once
#include <cstdint>
#include "../util/PacketPrimitives.h"
#include "../framework/TcpNode.h"        // TcpNodeHandler, TcpSession, TcpClient
#include "../framework/NpPacketParser.h" // NpPacketParserHandler, HEADERTYPE

class IoThreadPool;

class WebGateClient : public TcpNodeHandler, public NpPacketParserHandler
{
public:
    WebGateClient(IoThreadPool* pool, int clientId);
    ~WebGateClient() override;

    // Original: rva 0x1008F0 — GetConfig(); if (!s_isEnable) return 1;
    //           return NpClientTemplate::CreateClients(pool, n, true).
    static int  CreateClients(IoThreadPool* pool, int count);

    // Original: rva 0x100590.  Two string parameters have the ABI order of the
    // binary/caller (2nd = authnToken, 3rd = clientIp); see IMPL_webgate.md and
    // REPORT_chatlogic.md §4.3 for the disasm citations.
    static bool SendLoginToken(ncUuid uuid, const char* authnToken, const char* clientIp);

    // Test/shutdown helper (not present in the original; the original stops its
    // threads through s_stopEvent in ChatServer::Finialize).
    static void StopClients();

    // TcpNodeHandler overrides.
    void ConnectTcpSessionHandler(TcpNode* node, TcpSession* ts, int result) override;
    void DisconnectTcpSessionHandler(TcpNode* node, TcpSession* ts) override;
    void ReceiveDataHandler(TcpNode* node, TcpSession* ts, char* data, int len) override;
    void SendPacketHandler(TcpNode* node, TcpSession* ts, Packet* packet, int result) override;

    // NpPacketParserHandler overrides (textual NP replies).
    void HandleResponse(int state, unsigned int id, char* buf, int len) override;
    void HandleRequest(char* uri, unsigned int id, char* buf, int len) override {}

private:
    static void GetConfig();
    bool Initialize();
    bool Connect();
    bool SendData(char* data, unsigned int len);
    bool Send_STS_CONNECT();
    bool Send_STS_PING();
    bool InsertTransaction(ncUuid uuid, uint32_t& seq, const char* uri);
    bool RemoveTransaction(uint32_t seq, ncUuid& uuid, char* uri);
    void SweepTransactions();
    void Recv_AUTH_LOGINTOKEN(uint32_t seq, int result, ncUuid uuid);

    static unsigned __stdcall ThreadProc(void* arg);
    static WebGateClient* GetInstance();

    IoThreadPool*  m_pool;
    int            m_clientId;
    TcpClient*     m_tcpClient   = nullptr;   // +0xB8 in the original
    PacketPool*    m_packetPool  = nullptr;   // +0xB0
    NpPacketParser* m_parser     = nullptr;   // +0x50
    TcpSession*    m_tcpSession  = nullptr;   // +0x48
    volatile long  m_connected   = 0;         // +0x18
    CRITICAL_SECTION m_sessionLock;           // +0x20
    HANDLE         m_stopEvent   = nullptr;
    HANDLE         m_thread      = nullptr;
};

// Voice-chat relay agent (REPORT_voice.md §3/§4).  The seven static entry
// points are called by ChattingPacketParserHandler; the OnRelayAdm* callbacks
// are invoked from the relay TCP thread through IRelayClient's listener.
// m_impl is a private voice::AgentImpl* (kept void* so this header stays
// independent of the voice subsystem's internal includes).
class RelayClientAgent
{
public:
    static int CreateRelayClients(IoThreadPool* pool, int count);
    static int StopService();

    static int ACTIVATE_VOICECHAT(ncUuid reqUser, int msgIndex, uint32_t channelId,
                                  int transportType, uint32_t maxSpeaker, int muteType);
    static int DEACTIVATE_VOICECHAT(ncUuid reqUser, int msgIndex, uint32_t channelId);
    static int START_VOICECHAT(ncUuid reqUser, int msgIndex, uint32_t channelId);
    static int STOP_VOICECHAT(ncUuid reqUser, int msgIndex, uint32_t channelId);
    static int MUTE_USER(ncUuid reqUser, int msgIndex, uint32_t channelId, ncUuid target);
    static int UNMUTE_USER(ncUuid reqUser, int msgIndex, uint32_t channelId, ncUuid target);
    static int CHANGE_PROPERTY(ncUuid reqUser, int msgIndex, uint32_t channelId,
                               uint32_t maxSpeaker, int muteType, int propertyFlag);

    // RelayClientListener callbacks; usersVector is std::vector<SessionUserInfo>*.
    void OnRelayAdmRoomCreateRes(uint32_t jobId, uint32_t result, uint32_t roomId,
                                 uint32_t f4, void* usersVector);
    void OnRelayAdmRoomDestroyRes(uint32_t jobId, uint32_t result, uint32_t roomId);
    void OnRelayAdmRegisterUserRes(uint32_t jobId, uint32_t result, uint32_t roomId,
                                   uint32_t srcId, uint8_t* authKey16);
    void OnRelayAdmPeerKickRes(uint32_t jobId, uint32_t result, uint32_t roomId, uint32_t srcId);
    void OnRelayAdmRoomDestroyed(uint32_t roomId);
    void OnDisconnected();

    void*       m_impl = nullptr;   // voice::AgentImpl
    int         m_relayId = 0;      // index into s_relayServerList
};
class UicClient { public: static bool CreateClient(); };
class TLogClient { public: static int CreateClient(IoThreadPool* pool); };
class AionLogClient { public: static int CreateClient(IoThreadPool* pool); };
class LogClient { public: static int StopService(); };

// Loads ChatServerList_Server.xml / <CHAT_SERVER_LIST> (REPORT_interserver.md §12).
bool LoadChatServerList(class ChannelChattingServerConfigParser& cfg);
