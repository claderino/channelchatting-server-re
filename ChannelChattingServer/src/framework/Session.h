// ============================================================================
// framework/Session.h — application ServerSession base class.
// Layout follows src/chat/Domain.h (`class Session`, sizeof 0x2d0): framework
// subobjects occupy +0x00..+0x4f and the application fields start at +0x50 at
// exactly the PDB offsets.  Virtuals OnConnect/OnDisconnect/OnReceive/
// ProcessPacket are the hooks the app layer needs (REPORT_framework.md §4.11/§4.12).
// ============================================================================
#pragma once
#include "FrameworkCommon.h"
#include "PacketParser.h"
#include "PacketPool.h"
#include "TcpSession.h"
#include "TimeoutManager.h"
#include "TcpNode.h"
#include "../util/PacketPrimitives.h"

class ServerSession;
class PacketParser;
class TcpSession;
class TimeoutManager;

// ---------------------------------------------------------------------------
// TimeoutHandlerTemplate<ServerSession> (udts.txt L8923, rva 0xEEA0): on expiry,
// detach, retain, Disconnect() (app override sends S2C_KICK), release.
// ---------------------------------------------------------------------------
class SessionTimeoutHandler : public TimeoutManagerHandler
{
public:
    explicit SessionTimeoutHandler(TimeoutManager* mgr) : m_manager(mgr) {}
    void TimeoutHandler(TimeoutManager* manager, Timeout* timeout) override;
    TimeoutManager* GetManager() const { return m_manager; }
private:
    TimeoutManager* m_manager;
};

class ServerSession : public PacketParserHandler
{
public:
    ServerSession(TcpSession* ts, PacketParser* parser);
    virtual ~ServerSession();

    // ReferenceCount (rva 0xC9DE0/0xC9D70): delete when the count reaches 0.
    void Retain();
    void Release();
    long GetReferenceCount() const { return m_refCount; }

    // SessionTemplate surface (§4.12).
    TcpSession* GetHandle() const { return m_session; }
    PacketParser* GetParser() const { return m_parser.Get(); }
    int ParseData(char* data, int len);
    void Disconnect();

    // Timeout integration (Timeout is a view over this object's first 0x28 bytes).
    Timeout* GetTimeout() { return reinterpret_cast<Timeout*>(this); }
    bool AttachTimeout(TimeoutManager* mgr);
    bool DetachTimeout();
    bool UpdateTimeout();
    bool IsTimedOut(unsigned long period) const;

    // Application hooks.
    virtual void OnConnect() {}
    virtual void OnDisconnect() {}
    virtual void OnReceive(char*, int) {}
    virtual void ProcessPacket(char* buf, int len) { (void)buf; (void)len; }

    // PacketParserHandler vtable: sign-extended GetPacketLength is inherited;
    // PacketHandler consumes the Packet reference after dispatch (rva 0x327D0).
    void PacketHandler(PacketParser* parser, Packet* packet) override;

    bool IsLoggedIn() const { return logged != 0; }
    void IsValidTraffic() {}

    // --- framework base, PDB offsets ---------------------------------------
    // Timeout @+0x00 (manager +0x08, stamp +0x10, prev +0x18, next +0x20)
    TimeoutManager* timeoutManager_;   // +0x08
    unsigned long   timeoutTimeStamp_; // +0x10
    unsigned char   _pad0x14[4];       // +0x14
    Timeout*        prevTimeout_;      // +0x18
    Timeout*        nextTimeout_;      // +0x20
    // ReferenceCount @+0x28 (m_refCount @+0x30)
    unsigned char   _refBase[8];       // +0x28
    long            m_refCount;        // +0x30
    // SessionTemplate @+0x38
    TcpSession*     m_session;         // +0x38
    AutoDestroyWrapper<PacketParser> m_parser; // +0x40 (0x10)

    // --- application fields, exactly as src/chat/Domain.h -------------------
    uint64_t   gameServerID;           // +0x050
    ncUuid     uuid;                   // +0x058
    wchar_t    chatName[65];           // +0x068
    wchar_t    playncName[65];         // +0x0ea
    uint32_t   gameID;                 // +0x16c
    wchar_t    gameName[65];           // +0x170
    unsigned char _pad0x1f2[2];        // +0x1f2
    int32_t    loginMsgIndex;          // +0x1f4
    uint32_t   race;                   // +0x1f8
    uint32_t   chattingAvailable;      // +0x1fc
    uint16_t   clientType;             // +0x200
    unsigned char _pad0x202[2];        // +0x202
    unsigned long createdTick;         // +0x204
    uint32_t   loginSeq;               // +0x208
    bool       logged;                 // +0x20c
    unsigned char _pad0x20d[1];        // +0x20d
    uint16_t   seed;                   // +0x20e
    long       penaltyCount;           // +0x210
    unsigned long countStartTick;      // +0x214
    long       arrivedPacket;          // +0x218
    uint32_t   lastChatTime;           // +0x21c
    uint32_t   blockedTime;            // +0x220
    uint8_t    availableCount;         // +0x224
    unsigned char _pad0x225[3];        // +0x225
    unsigned long channelLockIndex;    // +0x228
    unsigned char _pad0x22c[4];        // +0x22c
    // Array<unsigned int,...> channel + two GuildChannelRequestContainer<...>
    // are opaque to the framework; keep their exact byte extents.
    unsigned char channel[0x10];                  // +0x230
    unsigned char m_guildChannelCreateReq[0x48];  // +0x240
    unsigned char m_guildChannelJoinReq[0x48];    // +0x288
};
static_assert(sizeof(ServerSession) == 0x2d0, "ServerSession layout must match Domain.h");

// The application-facing name.  The concrete class is called ServerSession so
// that this framework object file does not collide with the separate
// `class Session` defined by src/chat/Domain.h.
using Session = ServerSession;

// ---------------------------------------------------------------------------
// TcpNodeHandlerServerTemplate<AccountServer,ServerSession> equivalent (§4.11).
// A derived app handler overrides CreateSession() and OnDisconnectSession()
// to install the real ServerSession subclass and application-specific teardown.
// ---------------------------------------------------------------------------
class ServerNodeHandler : public TcpNodeHandler, public PacketParserHandler
{
public:
    ServerNodeHandler(TimeoutManager* timeouts, PacketPool* pool,
                      PacketParserHandler* parserHandler = nullptr)
        : m_timeouts(timeouts), m_pool(pool), m_parserHandler(parserHandler) {}

    void ConnectTcpSessionHandler(TcpNode* node, TcpSession* ts, int result) override;
    void DisconnectTcpSessionHandler(TcpNode* node, TcpSession* ts) override;
    void ReceiveDataHandler(TcpNode* node, TcpSession* ts, char* data, int len) override;
    void SendPacketHandler(TcpNode* node, TcpSession* ts, Packet* packet, int result) override;
    void DestroyTcpNodeHandler(TcpNode* node) override;

    virtual ServerSession* CreateSession(TcpSession* ts, PacketParser* parser);
    virtual void OnDisconnectSession(ServerSession* s) { (void)s; }
    virtual void UpdateTimeout(TcpSession* ts);

    // PacketParserHandler: dispatch to the ServerSession stored in parser->appData.
    void PacketHandler(PacketParser* parser, Packet* packet) override;

    TimeoutManager* GetTimeoutManager() const { return m_timeouts; }
    PacketPool* GetPacketPool() const { return m_pool; }
    PacketParserHandler* GetParserHandler() const { return m_parserHandler; }

protected:
    TimeoutManager* m_timeouts;
    PacketPool* m_pool;
    PacketParserHandler* m_parserHandler;
};
