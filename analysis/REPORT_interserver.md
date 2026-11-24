# ChannelChattingServer (NCSoft Blade & Soul, Tencent variant) - INTER-SERVER & AUXILIARY MODULES

Reverse-engineering report supporting a faithful C++ reconstruction.
Scope: **A2GServer, ManagementServer, GateServer, Watchdog, WebGate/NP auth, ChatTicket, UIC/TSS, Relay (voice), log clients,
connection framework, configuration, and auxiliary utilities.**

All facts below were derived from the PDB dump (`pdb_dump/udts.txt`, `pdb_dump/functions.txt`, `pdb_dump/enums.txt`) and the
symbolised disassembly (`disasm_readable.txt`). Citations use the form **`rva 0x...`** (image base 0x140000000) and, where useful,
`disasm L<n>` = 1-based line number in `disasm_readable.txt`, `udts L<n>` = line in `udts.txt`, `enums L<n>` = line in `enums.txt`.
Anything marked **[inferred]** is my interpretation of code structure rather than a literal symbol name.

## Table of contents

0. Conventions used throughout
1. Shared connection framework (ServerFramework / ConnectionManager)
2. A2GServer - game-server / chat-server link
3. ManagementServer - GM tool protocol
4. GateServer - uuid-demultiplexing client proxy
5. Watchdog - runtime-statistics responder
6. WebGateClient / NpPacketParser - NP authentication web gate
7. ChatTicket - spam-reporting HTTP client subsystem
8. UIC / TSS SDK integration
9. Relay / voice-chat subsystem
10. Log clients - LogClient, TLogClient, AionLogClient
11. Complete configuration reference
12. Auxiliary utilities

---
## 0. Conventions used throughout

| Item | Convention |
|---|---|
| `LOG(n, fmt…)` | `if (LOG_LIB::IsLoggable(n)) LOG_LIB::WriteW(n, fmt, __FUNCTION__-wide-string, …)`. Level numbers = `LOG_LIB::LOG_LEVEL` (enums L707): 1 EMERGENCY, 2 ALERT, 3 CRITICAL, 4 ERROR, 5 STARTUP, 6 WARNING, 7 NOTICE, 8 INFO, 9 DEBUG, 10 TRACE. |
| `LogA2GSend(type, serverId, fmt…)` | free function (rva 0x1392A0 string refs) used by A2GServer to log a line tagged with packet type + game-server id. |
| Return codes (handlers) | `0` = handled; non-zero is logged by `ProcessPacket` as `"(GS->CC:%d) ProcessPacket Err(%d)"`. |
| Server error codes (`ServerTemplate::StartServiceW`) | `0x47` listen node not created, `0x4E` `CreateFreeTcpSession` failed, `0x5D` timeout-manager alloc failed (then `Beep(0x370,1000)`, return -1). |
| Symbol caveats | The binary is compiled with **ICF** (identical COMDAT folding): tiny functions (ctors/dtors of same shape, list/map helpers) share code, so the *name shown at a call target may belong to a sibling class*. E.g. the ctor called inside `A2GServer::Recv_G2A_AUTHENTICATE_GUILD_RESULT` is printed as `ReadPacket_C2S_LEAVE_CHANNEL::ReadPacket_C2S_LEAVE_CHANNEL` (rva 0x2830) but is really the shared 16-byte zeroing ctor. The `[class]` tag in `functions.txt` is unreliable for the same reason; the signature line is authoritative. |
| Strings | Wide literals referenced by address are shown as `L"…"`. |

---

## 1. Shared connection framework (used by A2G / Gate / Watchdog / Management)

### 1.1 Object model

```
IConnection                                   (0x58)  udts L13685
 ├─ vptr                                      +0x00
 ├─ connection_config_t ConnectionConfig      +0x08   (0x44)
 ├─ int ReferenceCount                         +0x4C
 ├─ int Validity                               +0x50
 └─ connection_service_state_t ServiceState    +0x54   (0 STOPPED,1 STARTED,2 PAUSED, -1 ERROR; enums L722)

ServerTemplate<S, SESS> : IConnection          (0x88)  udts L11457/L14626/L20080/L21199
 ├─ IConnection                                +0x00
 ├─ TcpNodeHandlerServerTemplate<S,SESS>       +0x58   (0x28)  udts L13039
 │   ├─ vptr (TcpNodeHandler)                  +0x58
 │   ├─ AutoDestroyWrapper<IoThreadPool>& m_ioThreadPool   +0x60
 │   ├─ AutoDestroyWrapper<TcpNode> m_tcpNode              +0x68
 │   └─ TimeoutManagerHandlerTemplate<SESS>* m_timeoutManager  +0x70
 ├─ unsigned long m_timeoutPeriod              +0x80   [ms]
 └─ int m_timeoutCount                         +0x84

<derived server, e.g. A2GServer/ManagementServer/Watchdog 0xA0, GateServer 0xA0>
 └─ PacketParserHandlerTemplate<SESS>          +0x88   (0x18)  { vptr; AutoDestroyWrapper<PacketPool> m_packetPool +0x90 }
      + server-specific fields from +0xA0

SessionTemplate<SESS>                          (0x50)  udts L12505
 ├─ Timeout                                    +0x00   (0x28) { vptr; TimeoutManager* mgr +0x08; DWORD tick +0x10; prev +0x18; next +0x20 }
 ├─ ReferenceCount                             +0x28   (0x10)
 ├─ TcpSession* m_session                      +0x38
 └─ AutoDestroyWrapper<PacketParser> m_parser  +0x40
```

`connection_config_t` (udts L12158, 0x44): `int connectionId +0; int connectionType +4; int configType +8; net_t net +0xC; int appData +0x40`
`connection_config_t::net_t` (udts L12411, 0x34): `char srcAddr[16] +0; uint16 srcPort +0x10; char dstAddr[16] +0x12; uint16 dstPort +0x22; int maxSessions +0x24; int connectSessionCount +0x28; int receiveBufferSize +0x2C; int sendBufferSize +0x30`

### 1.2 CONNECTION_TYPE → server class (`ChatServer::MakeConnectionObject`, rva 0xED440)

Jump table (byte index table rva 0xED6F8, target table rva 0xED6DC) over `type-1 ∈ [0,0xFE]`:

| CONNECTION_TYPE | Class created | `new` size | IO thread pool used | Ctor args |
|---|---|---|---|---|
| 6  | `AccountServer` | 0xA8 | **external** (`ChatServer+0x80`) | `(ioThreadPoolExternal)` |
| 23 | `ManagementServer` | 0xA0 | internal (`ChatServer+0x88`) | `(ioThreadPoolInternal)` |
| 24 | `A2GServer` | 0xB0 | internal | `(ioThreadPoolInternal)` → `ServerTemplate(pool, 180000, 0)` |
| 25 | `GateServer` | 0xA0 | internal | `(ioThreadPoolInternal)` |
| 255 | `Watchdog` | 0xA0 | **external** (`ChatServer+0x80`) | `(ioThreadPoolExternal)` |
| any other | `nullptr` | | | |

### 1.3 ServerFramework / ConnectionManager lifecycle

`ServerFramework` (udts L12230, 0x80): `int serviceStop +0x08; int Initialized +0x0C; ServerFrameworkConnectionManager Manager +0x10 (ConnectionManager 0x60 + ServerFramework* Framework +0x60); unique_ptr<ConfigurationManager> m_configurationManager +0x78 (std::list<connection_config_t> configs)`.

```
int ServerFramework::Init(ChannelChattingServerConfigParser& p)            // rva 0x103280
    if (Initialized) return -1;
    signal(SIGINT /*2*/, sigint_handler);
    if (m_configurationManager->Load(p) != 0) { printf("Failed in loading config file."); return -1; }
    Manager.InvalidateAllConnections();
    for (cfg : m_configurationManager->configs)
        if (Manager.AttachConnection(&cfg) == -1) { printf("Failed in creating service: connectionID(%d)", cfg.connectionId); return -1; }
    Manager.DetachInvalidConnections();
    Initialized = 1; return 0;

int ServerFramework::StartServer()                                           // rva 0x102FA0
    for (cfg : configs) if (Manager.StartServiceW(cfg.connectionId) != 1)
        { printf("Failed in starting service: connectionID(%d)", cfg.connectionId); return -1; }
    return 0;                                    // services start in <MODULES> file order

int ServerFramework::StopServer()                                            // rva 0x1030E0
    LOG(10, "%s START"); for (cfg : configs) if (Manager.StopService(cfg.connectionId) != 0)
        { printf/LOG(6, "Failed in stopping service: connectionID(%d)"); return -1; } LOG(10,"%s END"); return 0;

void ServerFramework::MainLoop(unsigned long periodMs /*1000*/)             // rva 0x102D90
    AutoDestroyWrapper<PeriodicTimer> t(PeriodicTimer::Create(periodMs)); LOG(7, "%s() MainLoop Start");
    for (;;) {
        if (t->Wait() != 0) break;                               // timer destroyed → exit
        if (WaitForSingleObject(g_eventHandle.GetHandle(), 0) != WAIT_OBJECT_0) break;
        if (serviceStop == 1) break;
        Manager.Connect();                                       // client-type connections: top up sessions
        Manager.KeepAlive();                                     // every connection's KeepAlive()
        this->KeepAlive();                                       // ChatServer::KeepAlive (no-op, rva 0xEC430)
    }
    LOG(7, "%s() MainLoop Finish");

int ServerFramework::Deinit()                                                // rva 0x102EB0
    if (!Initialized) return 0; Initialized = 0;
    for (cfg : configs) if (Manager.DetachConnection(cfg.connectionId) == -1)
        { printf("Failed in deleting service: connectionID(%d)"); return -1; }
    return 0;
```

`ConnectionManager` (udts L12276, 0x60): `map<int,IConnection*> Connections +0x08; CRITICAL_SECTION ConnectionsLock +0x28; int NumberOfServiceInfos +0x50; connection_service_info_t* ServiceInfos +0x58` (`{connectionId, currentServiceCount, maxServiceCount}`).

```
AttachConnection(const connection_config_t* cfg)        // rva 0x101EB0
    if (!cfg) return -1;  Lock();
    if (!Connections.count(cfg->connectionId)) {
        IConnection* c = MakeConnectionObject(cfg->connectionType);       // virtual, ChatServer override
        if (!c) { Unlock(); return -1; }
        c->Retain(); c->SetConfig(cfg);  Connections[cfg->connectionId] = c;
    }
    c = Connections[cfg->connectionId]; c->SetValidity(1);
    st = c->GetServiceState(); Unlock(); return st;

StartServiceW(int id)                                   // rva 0x101BA0
    Lock(); it = Connections.find(id); if (it == end) { Unlock(); return -1; }
    c = it->second; if ((st = c->GetServiceState()) != STOPPED) { Unlock(); return st; }
    if (c->StartServiceW() != 0) { Unlock(); return -1; }
    for (o : Connections) if (o.first != id && o.second->GetServiceState() == PAUSED(2))
        o.second->PauseConnection(o.second->GetConnectionType(), c);
    c->SetServiceState(STARTED(1)); Unlock(); return 1;

DetachConnection(int id)                                // rva 0x101DB0
    Lock(); find or {Unlock; return -1}; if (c->GetServiceState() != STOPPED) { Unlock(); return -1; }
    Connections.erase(it); c->Release(); Unlock(); return 0;

Connect()                                               // rva 0x101AD0
    Lock(); for (c : Connections) if (c->GetServiceState() != STOPPED) c->Connect(c->ConnectionConfig.net.connectSessionCount); Unlock();
```

`IConnection::Release()` (rva 0x2DB50) deletes the object through vtable slot +0x28 (vector deleting dtor) when the count reaches 0.

### 1.4 `ServerTemplate<S,SESS>` — generic listener behaviour (same code for all four servers)

```
ServerTemplate(AutoDestroyWrapper<IoThreadPool>& pool, int timeoutPeriod, int timeoutCount)     // rva 0x46D0
    IConnection(); TcpNodeHandlerServerTemplate(pool); m_timeoutPeriod = timeoutPeriod; m_timeoutCount = timeoutCount;

int StartServiceW()                                                      // rva 0x5ED0
    const connection_config_t& cfg = ConnectionConfig;
    TcpNode* node = m_ioThreadPool->CreateTcpServer(cfg.net.srcAddr, cfg.net.srcPort,
                                                    cfg.net.receiveBufferSize, cfg.net.sendBufferSize, /*handler=*/this+0x58);
    if (!node) { err = 0x47; goto fail; }
    m_tcpNode.Reset(node);
    if (node->CreateFreeTcpSession(cfg.net.maxSessions) != 0) { err = 0x4E; goto fail; }
    m_timeoutManager = new TimeoutManagerHandlerTemplate<SESS>();           // throws TimeoutManagerHandlerTemplateFail if TimeoutManager::Create fails
    if (!m_timeoutManager) { err = 0x5D; goto fail; }
    m_timeoutManager->Retain();
    LOG(5, "%s::StartService succeeded", GetServerName()); return 0;
fail: LOG(4, "%s::StartService FAILED! (line %d: %d %d %d)", __LINE__, err, WSAGetLastError(), GetLastError()); Beep(0x370, 1000); return -1;

int StopService()                                                        // rva 0x61C0
    m_tcpNode.Reset(nullptr); m_timeoutManager->Release(); LOG(5, "%s::StopService succeeded"); return 0;

void Connect(int n)                                                      // rva 0x6260
    printf("%u: %S = c(%d) a(%d) m(%d)", GetTickCount(), name, node->GetCurrentTcpSessionCount(), node->GetAvailableTcpSessionCount(), node->GetMaxTcpSessionCount());
    if (n > current) node->ConnectTcpSession(n - current, nullptr, 0);     // no-op for pure listeners (dst == NULL)

void KeepAlive()  {}                                                     // rva 0x6370 (shared by A2G/Gate/Watchdog)
```

`TcpNodeHandlerServerTemplate<S,SESS>` callbacks (rva 0x5AB0/0x5BE0/0x5CC0/0x5D80/0x5E50):

```
ConnectTcpSessionHandler(node, tcpSession, int reason)
    if (reason != 0) return;
    LogSystemMessage(L"%s: Client connected.", GetServerName());
    SESS* s = SessionTemplate<SESS>::AllocSession(tcpSession, GetPacketPool(), GetPacketParserHandler());
    if (!s) { tcpSession->Disconnect(); return; }
    s->Retain(); tcpSession->SetAppData(s); m_timeoutManager->AttachTimeout(s);
    LOG(8, "Connect Client:session(%p),ip(%S),port(%d)", s, tcpSession->GetDstIp(), tcpSession->GetDstPort());

DisconnectTcpSessionHandler(node, tcpSession)
    LogSystemMessage(L"%s: Client disconnected.");
    SESS* s = tcpSession->GetAppData(); tcpSession->SetAppData(nullptr);
    if (s) { m_timeoutManager->DetachTimeout(s);
             S* self = dynamic_cast<S*>(this);  self->DisconnectSessionHandler(self, s);   // vtable +0x30
             s->Release(); }

ReceiveDataHandler(node, tcpSession, char* data, int len)
    SESS* s = tcpSession->GetAppData();
    if (!s) { LOG(6, "%s: NULL Session object. TcpSession(%p)", tcpSession); return; }
    m_timeoutManager->UpdateTimeout(s);                       // every received frame refreshes the timeout clock
    if (s->ParseData(data, len) != 0) s->Disconnect();        // parse error ⇒ virtual Disconnect()

SendPacketHandler(node, tcpSession, Packet*, int)            // releases the packet; logs if no app data
UpdateTimeout(TcpSession*)                                   // m_timeoutManager->UpdateTimeout(appData) if present
```

**Session allocation & parsing glue**

```
SessionTemplate<SESS>::AllocSession(TcpSession* ts, PacketPool* pool, PacketParserHandler* h)     // rva 0x6540
    if (!ts || !pool || !h) return nullptr;
    PacketParser* p = PacketParser::Create(/*headerLength=*/2, h, pool);      // ← header = 2 bytes (the u16 length)
    if (!p) return nullptr;
    SESS* s = new (0x60 bytes) SESS(ts, p);                                     // size is per-SESS
    if (!s) { p->Destroy(); return nullptr; }
    p->SetAppData(s); return s;

int SessionTemplate<SESS>::ParseData(char* data, int len)  { return m_parser->ParseData(data, len); }   // rva 0x32390

int PacketParserHandlerTemplate<S>::GetPacketLength(PacketParser* p, char* hdr)                   // rva 0x37F90
    if (!p || !hdr || !p->GetAppData()) return 0;
    return (int16)*(uint16*)hdr;            // frame length = first u16 (signed ⇒ a value ≥ 0x8000 is rejected)

void PacketParserHandlerTemplate<S>::PacketHandler(PacketParser* p, Packet* pkt)                  // rva 0x327D0
    AutoReleaseWrapper<Packet> _(pkt);
    S* app = p->GetAppData(); if (!app) return; app->Retain();
    self->ProcessPacket(app, pkt->GetPacketBuffer(), pkt->GetPacketLength());   // virtual, vtable +0x18
    app->Release();
```

**Timeouts**

```
TimeoutManager::AttachTimeout(Timeout* t)      // rva 0x56680: t->mgr = this; t->tick = GetTickCount(); append at BACK of FIFO (returns -1 if already attached)
TimeoutManager::UpdateTimeout(Timeout* t)      // rva 0x567A0: unlink, t->tick = GetTickCount(), re-append at back
TimeoutManager::DetachTimeout(Timeout* t)      // rva 0x56710: unlink, t->mgr = nullptr
TimeoutManager::CheckTimeout(ULONG period, ULONG maxCount)   // rva 0x56870
    lock; for (t = front; t; t = t->next) { if (GetTickCount() - t->tick <= period) break;
               handler->TimeoutHandler(this, t); if (--maxCount == 0) break; } unlock;

TimeoutManagerHandlerTemplate<SESS>::TimeoutHandler(TimeoutManager* m, Timeout* t)     // rva 0x6750
    SESS* s = dynamic_cast<SESS*>(t); if (s && m == m_disconnectManager) { DetachTimeout(s); s->Retain(); s->Disconnect(); s->Release(); }
```

⇒ A session that has received nothing for `m_timeoutPeriod` ms is first **detached** from the timeout FIFO and then `SESS::Disconnect()` is called. It is re-armed only when `UpdateTimeout` runs (i.e. on the next received frame / connect).

**Server names** (static wide strings returned by `GetServerName`): `L"A2GServer"` (0x13C4F0), `L"AccountServer"` (0x13CB28), `L"GateServer"` (0x13D688), `L"ManagementServer"` (0x13D8F8), `L"Watchdog"` (0x13E070).

### 1.5 `<MODULES>` → `connection_config_t` (`ConfigurationManager::Load`, rva 0xFFC70)

```
int ConfigurationManager::Load(ChannelChattingServerConfigParser& p)
    vector<SERVER_MODULE_CONFIG> mods;
    if (!p.GetServerModuleConfigs(mods)) { LOG(4, "Failed in loading the modules config."); return 0; }   // NOTE: still returns 0 (success)
    configs.clear();
    for (m : mods) {
        connection_config_t c = {};                      // zero-filled
        c.connectionId        = m.connectionId;          // CONNECTION_ID
        c.connectionType      = m.connectionType;        // CONNECTION_TYPE
        c.configType          = 1;                       // [inferred] 1 = server/listener
        strcpy_s(c.net.srcAddr, 16, m.hostAddress);      // IP attribute, default "0.0.0.0"
        c.net.srcPort         = (uint16)m.port;          // PORT (int in XML, truncated to u16)
        c.net.maxSessions          = m.maxSessions;      // MAX_SESSIONS
        c.net.connectSessionCount  = m.connectSessionCount;
        c.net.receiveBufferSize    = m.rcvBufSize;
        c.net.sendBufferSize       = m.sendBufSize;
        configs.push_back(c);
    }
    return 0;
```

`SERVER_MODULE_CONFIG` (udts L15870, 0x2C): `char hostAddress[16] +0; int connectionId +0x10; int connectionType +0x14; int port +0x18; int maxSessions +0x1C; int connectSessionCount +0x20; int rcvBufSize +0x24; int sendBufSize +0x28`.

---

## 2. A2GServer — game-server ↔ chat-server link (CONNECTION_TYPE 24, port 10254)

### 2.1 Wire format of the A2G link

All inter-server frames on this link are: **`u16 length; u16 type; <body>`** — there is **no sequence field** (the `ReadPacket_*`/`WritePacket_*`
classes for A2G/G2A have only `_length` and `_type` header members, unlike the C2S/S2C packets which carry `_seq`).
`length` counts the **whole frame including the 4-byte header**. Serialisers are hand-written:

* `WritePacket_X::GetLength()` computes `4 + Σ field sizes`; `Write(u8* p)` writes the fields and returns `p == start + _length`.
* `ReadPacket_X::Read(const u8* p)`: reads `u16 _length`, `u16 _type`, then fields in order; before each `_P_String` it checks
  `p + 2 + 2*charCount <= start + _length`; returns **true only if exactly `start + _length` bytes were consumed**.
* `_P_String` on the wire = `u16 charCount` + `charCount` UTF-16LE code units (**no terminator**); the reader `malloc`s `2*count+2`, copies, and NUL-terminates.
* Frame delivery: `SendPacket<T>(TcpSession*, T&, PacketPool*)` (rva 0x6990) = `len = t.GetLength(); p = pool->AllocPacket(len); t.Write(p->GetPacketBuffer()); p->SetPacketLength(len); session->SendPacket(p)`.

| Packet (PDB class) | type | Body after header | GetLength / size |
|---|---|---|---|
| `WritePacket_A2G_PROTOCOL_VERSION` | **0x0007** | `u32 protocolVersion` | 8 |
| `WritePacket_A2G_AUTHENTICATE_USER` | **0x4003** | `_P_String characterName; u64 gameServerId; u64 gameUserId; u32 cause` | 26 + 2·wcslen |
| `WritePacket_A2G_AUTHENTICATE_GUILD` | **0x4008** | `_P_String channelName; u64 gameServerId; u64 gameUserId; u32 cause` | 26 + 2·wcslen |
| `ReadPacket_G2A_GAME_SERVER_ID` | **0x0001** | `u32 gameID; u32 gameServerID` | 14 |
| `ReadPacket_G2A_KEEP_ALIVE` | **0x0002** | *(empty)* | 4 |
| `ReadPacket_G2A_LOGOUT_NOTIFY` | **0x0005** | `_P_String characterName` | 6 + 2·n |
| `ReadPacket_G2A_CHATTING_AVAILABLE` | **0x0006** | `_P_String characterName; u32 available` | 10 + 2·n |
| `ReadPacket_G2A_AUTHENTICATE_USER_RESULT` | **0x4004** | `_P_String characterName; u64 gameServerId; u64 gameUserId; u64 dbCharacterId; u64 externalAccountId; u32 cause; u32 result; u32 available; u32 race; u32 reserved1; u32 reserved2` | 50 + 2·n |
| `ReadPacket_G2A_AUTHENTICATE_GUILD_RESULT` | **0x4009** | `_P_String channelName; u64 gameServerId; u64 gameUserId; u32 cause; u32 result` | 30 + 2·n |

(udts L4742–L4830, L8595–L9075, L9766, L9906, L11620, L11848, L12335; serializers rva 0x1FD0, 0x20A0, 0x20F0, 0x2380, 0x23F0, 0x24A0, 0x2650, 0x2890, 0x29F0, 0x2B70, 0x2BB0, 0x2BE0.)
Result packets use `request_type + 1` (0x4003→0x4004, 0x4008→0x4009). `WritePacket_G2A_*` classes exist in the PDB as field-only
structs (no methods) — the server never sends G2A packets; they document the peer's format.

`cause` values observed: **1 = user authentication request**, **3 = guild channel CREATE**, **4 = guild channel JOIN** (see §2.4).

### 2.2 Class layout

```
class `anonymous-namespace'::GameServerSession : SessionTemplate<GameServerSession>       (0x60)  udts L13818
    int      Disconnected         +0x50     // xchg with 1 in SetDisconnected()
    uint32   GameId               +0x54
    uint32   ServerId             +0x58
    int      mUseForceDisconnect  +0x5C     // copy of A2GServer::mUseForceDisconnect at registration

class A2GServer : ServerTemplate<A2GServer, GameServerSession>, PacketParserHandlerTemplate<GameServerSession>   (0xB0)  udts L9529
    static map<uint64, GameServerSession*> gameServer   (rva 0x17E6E0)   // key = (uint64)GameServerSession::ServerId
    static CriticalSection cs                           (rva 0x17E6B0)
    static A2GServer* instance                          (rva 0x1754D8)
    int mUseConnectionOverwrite          +0xA0
    int mUseForceDisconnect              +0xA4
    int mIsConnectionDetailLogEnable     +0xA8
```

Functions (udts L9529; functions.txt): `A2GServer ctor 0xF64E0`, `dtor 0xF6470`, `GetInstance 0x3A60`, `GetServerName 0x3A70`,
`GetPacketPool 0x3A80`, `GetPacketParserHandler 0x4F5C0`, `DisconnectSessionHandler 0x3AA0`, `SetServerId 0x3C10`, `SetGameId 0x3C30`,
`AddGameServer 0xF6DF0`, `FindGameServer 0xF6070`, `RemoveGameServer 0xF61F0`, `SetConnectionOverwrite 0xF63F0`,
`SetConnectionForceDisconnect 0xF6370`, `SetConnectionDetailLogEnable 0xF62F0`, `RequestAuthentication 0xF7590`,
`RequestGuildAuthentication 0xF74A0`, `Recv_G2A_GAME_SERVER_ID 0xF77B0`, `Recv_G2A_KEEP_ALIVE 0xF6130`,
`Recv_G2A_AUTHENTICATE_USER_RESULT 0xF82B0`, `Send_A2G_AUTHENTICATE_USER 0xF6C20`, `Recv_G2A_LOGOUT_NOTIFY 0xF7A10`,
`Recv_MSG_G2A_CHATTING_AVAILABLE 0xF6A20`, `Send_A2G_PROTOCOL_VERSION 0xF68F0`, `Recv_G2A_AUTHENTICATE_GUILD_RESULT 0xF7C40`,
`Send_A2G_AUTHENTICATE_GUILD 0xF6750`, `ProcessPacket 0xF85C0`.
`GameServerSession`: `Disconnect 0x3850` (virtual, Timeout slot 1), `ClientDisconnect 0x39F0` (slot 2), accessors 0xF5EF0–0xF5FB0.

### 2.3 Construction & dispatch

```
A2GServer::A2GServer(AutoDestroyWrapper<IoThreadPool>& pool)          // rva 0xF64E0
    ServerTemplate(pool, /*timeoutPeriod=*/180000 /*3 min*/, /*timeoutCount=*/0);
    PacketParserHandlerTemplate();  mUseConnectionOverwrite = mUseForceDisconnect = mIsConnectionDetailLogEnable = 0;
    if (!instance) instance = this;
    GAME_SERVER_CONNECTION_RULE_CONFIG rule;
    if (ChannelChattingServerConfigParser::GetInstance().GetGameServerConnectionRuleConfig(rule) && rule.isEnable == 1) {
        LOG(8, "ConnectionRule …");
        SetConnectionOverwrite(rule.isConnectionOverwrite);
        SetConnectionForceDisconnect(rule.isUseForceDisconnect);
        SetConnectionDetailLogEnable(rule.isEnableDetailConnectonLog);
    } else LOG(8, "ConnectionRule … disabled");
    printf("A2GServer::NEW succeeded.");

~A2GServer()                                                          // rva 0xF6470: instance = nullptr

void A2GServer::ProcessPacket(GameServerSession* gs, char* buf, int len)      // rva 0xF85C0  (disasm L280650)
    A2GServer* self = GetInstance();
    if (!self) { gs->Disconnect(); LOG(6, "A2GServer is nullptr!"); return; }
    int result = 0;
    uint16 type = *(uint16*)(buf + 2);                 // +0 = length, +2 = type
    switch (type) {
        case 0x0001: result = Recv_G2A_GAME_SERVER_ID(gs, buf);                break;
        case 0x0002: result = Recv_G2A_KEEP_ALIVE(gs, buf);                    break;
        case 0x0005: result = Recv_G2A_LOGOUT_NOTIFY(gs, buf);                 break;
        case 0x0006: result = Recv_MSG_G2A_CHATTING_AVAILABLE(gs, buf);        break;
        case 0x4004: result = Recv_G2A_AUTHENTICATE_USER_RESULT(gs, buf);      break;
        case 0x4009: result = Recv_G2A_AUTHENTICATE_GUILD_RESULT(gs, buf);     break;
        default: break;                               // unknown types are silently ignored
    }
    if (result != 0) LOG(4, "(GS->CC:%d) ProcessPacket Err(%d)", type, result);
```

### 2.4 Game-server registration & session bookkeeping

```
int Recv_G2A_GAME_SERVER_ID(GameServerSession* gs, const u8* buf)             // rva 0xF77B0  (disasm L279680)
    ReadPacket_G2A_GAME_SERVER_ID pkt;                                          // gameID, gameServerID
    if (!pkt.Read(buf)) {
        LOG(4, "(GS->CC:SERVER_REG) Failed to read packet(type:%d)", type);
        if (gs) gs->ClientDisconnect();
        return 1;
    }
    LogA2GSend(type, pkt.gameServerID, L"Notify Game Server ID");     // (the session's own id is still 0 at this point)
    if (pkt.gameServerID == 0) {                                   // unsigned compare < 1
        gs->Disconnect();                                          // only closes the socket when ForceDisconnect is enabled
        LOG(4, "(GS->CC) Invalid Game Server ID: %d", pkt.gameServerID);
        return 0;
    }
    SetServerId(gs, pkt.gameServerID);
    SetGameId(gs, pkt.gameID);
    if (!AddGameServer(gs)) {
        LOG(4, "(GS->CC:SERVER_REG) Already Game Server ID: %d", pkt.gameServerID);
        gs->ClientDisconnect();
        return 1;
    }
    if (Send_A2G_PROTOCOL_VERSION(gs) != 0) {
        LOG(4, "(GS->CC:SERVER_REG) Fail to send protocol version");
        gs->ClientDisconnect();
        return 0;
    }
    LOG(8, "(GS->CC:SERVER_REG) GameServer Connected : gameId(%u), gameServerId(%u)", pkt.gameID, pkt.gameServerID);
    return 0;

int Send_A2G_PROTOCOL_VERSION(GameServerSession* gs)                          // rva 0xF68F0
    uint16 major = 1, minor = 1;
    WritePacket_A2G_PROTOCOL_VERSION pkt; pkt.protocolVersion = (minor << 16) | major;     // = 0x00010001
    if (gs->GetDisconnected()) return 5;
    if (!SendServerPacket(gs->GetSession(), pkt)) return 5;
    LogA2GSend(0x0007, gs->GetServerId(), L"Protocol version, pv%u.%u", major, minor);      // "pv1.1"
    return 0;

bool AddGameServer(GameServerSession* gs)                                     // rva 0xF6DF0
    if (!gs) { LOG(6, "[%s] argument is null", "A2GServer::AddGameServer"); return false; }
    cs.Enter();
    dumpCurrentList();       // for each (id, s): LOG(8,"[%s] Current GameServer ids[%d]::%d(address:%S, port:%u)") (or without address); "Current GameServer Empty"
    it = gameServer.find((uint64)gs->GetServerId());
    if (it != end) {
        if (mUseConnectionOverwrite == 1) {
            LOG(9, "Overwrite ON  : Try AddGameServer GameServerId[%d]", id);
            GameServerSession* old = it->second;
            if (old && !old->GetDisconnected() && old->GetSession()) old->GetSession()->Disconnect();
            LOG(8, "try Remove GameServer(%d)", old->GetServerId());
            RemoveGameServer(old->GetServerId());
            dumpCurrentList();
        } else {
            LOG(9, "Overwrite OFF : Try AddGameServer GameServerId[%d]", id); dumpCurrentList();
            cs.Leave(); return false;
        }
    }
    gs->Retain();                              // the map owns one reference
    gs->SetForceDisconnect(mUseForceDisconnect);
    LOG(8, "Insert GameServer(%d)", gs->GetServerId());
    gameServer[gs->GetServerId()] = gs;        // std::map<uint64,…>::insert
    cs.Leave(); return true;

GameServerSession* FindGameServer(uint64 id)        // rva 0xF6070: cs.Enter; find; if found { s = it->second; Leave; s->Retain(); return s } Leave; return nullptr
void RemoveGameServer(uint32 id)                    // rva 0xF61F0: cs.Enter; find((uint64)id); if found { s->Release(); erase; LOG(8,"RemoveGameServer removed id::%d") } Leave
```

Session teardown:

```
void GameServerSession::Disconnect()            // rva 0x3850 — called by the TimeoutHandler (no traffic for 180 s) and on parse errors
    LOG(6, "disconnect GameServerSession(Disconnect, Timeout) : gameId(%u), serverId(%u)");
    if (mUseForceDisconnect == 0) { LOG(8, "ForceDisconnect DISABLED"); return; }        // timed-out session is left open!
    if (m_session && m_session->GetDstIp()[0]) LOG(8, "… disconnect GameServerSession(ServerDisconnect) : gameId, serverId, from address(%S), port(%u)")
    else                                       LOG(8, "… from port(%u)");
    m_session->Disconnect();

void GameServerSession::ClientDisconnect()     // rva 0x39F0 — called for protocol violations
    LOG(6, "disconnect GameServerSession(ClientDisconnect) : gameId(%u), serverId(%u)");
    SetServerId(0);                             // ⇒ DisconnectSessionHandler will not touch the map
    m_session->Disconnect();

void A2GServer::DisconnectSessionHandler(A2GServer*, GameServerSession* gs)     // rva 0x3AA0
    if (gs && gs->GetSession()) LOG(8, "GameServer Disconnecting(address:%S, port:%u)") else LOG(8, "GameServer Disconnecting");
    uint32 id = gs->GetServerId();
    if (id != 0) RemoveGameServer(id);
    gs->SetDisconnected();
    LOG(8, "(GS<->CC)GameServer Disconnected : serverId(%u)", id);
```

`Recv_G2A_KEEP_ALIVE` (rva 0xF6130): if `gs` is non-null, logs `Recv_G2A_KEEP_ALIVE(game:%u, server:%u)` at DEBUG when
`mIsConnectionDetailLogEnable == 1`, otherwise at TRACE. Always returns 0. (The keep-alive's real effect is the framework's `UpdateTimeout`.)

### 2.5 User authentication (login) — chat asks the game server to vouch for a character

```
static bool A2GServer::RequestAuthentication(uint64 gameServerId, ncUuid uuid, wchar_t* fullCharName)     // rva 0xF7590
    GameServerSession* gs = GetInstance()->FindGameServer(gameServerId);
    if (!gs) { LOG(6, "Can not find the Game server(%I64d)", gameServerId); return false; }
    size_t len = wcslen(fullCharName);
    wchar_t* at = wcsstr(fullCharName, L"@");
    if (!at) { gs->Release(); return false; }
    len -= wcslen(at);                                   // index of '@'
    wchar_t name[256] = L""; wcsncpy_s(name, 256, fullCharName, len);       // strip "@serverId.gameId" suffix
    if (Send_A2G_AUTHENTICATE_USER(gs, name, uuid, /*cause=*/1) != 0) {
        LOG(8, "Send A2G_AUTHENTICATE_USER Fail:name(%s),gameServerId(%u)", name, gameServerId);
        gs->Release(); return false;
    }
    gs->Release(); return true;

int Send_A2G_AUTHENTICATE_USER(GameServerSession* gs, const wchar_t* name, ncUuid uuid, int cause)        // rva 0xF6C20
    WritePacket_A2G_AUTHENTICATE_USER pkt; pkt.characterName = name;
    pkt.gameServerId = uuid.lo; pkt.gameUserId = uuid.hi; pkt.cause = cause;      // ncUuid = {u64 gameServerId @+0, u64 gameUserId @+8}
    if (gs->GetDisconnected()) return 5;
    if (!SendServerPacket(gs->GetSession(), pkt)) return 5;
    LogA2GSend(0x4003, gs->GetServerId(), L"Send authenticate, uuid(%s)", hex(uuid));
    LOG(10, "Send Game authenticate, uuid(%s)", hex(uuid));
    return 0;

int Recv_G2A_AUTHENTICATE_USER_RESULT(GameServerSession* gs, const u8* buf)            // rva 0xF82B0  (disasm L280437)
    ReadPacket_G2A_AUTHENTICATE_USER_RESULT pkt;
    if (!pkt.Read(buf)) { LOG(8, "Failed to read packet(type:%d)", type); return 1; }
    LogA2GSend(type, gs->GetServerId(), L"Result authenticate");
    LOG_A(8, "Recv_G2A_AUTHENTICATE_USER_RESULT : %s", StringToHex(buf, pkt._length));
    ncUuid uuid(pkt.gameServerId, pkt.gameUserId);
    LoginReqSessionMng* mng = LoginReqSessionMng::GetInstance();
    Session* user = mng->FindAndLock(uuid);                     // the waiting client session
    if (!user) { LOG(8, "Recv authenticated result but session deleted uuid(%s)", hex(uuid)); return 0; }
    mng->Remove(uuid, 1);
    mng->Unlock(uuid);
    AccountServer::AuthenticateUserResult(user, pkt.cause, pkt.available, pkt.result, pkt.dbCharacterId, pkt.externalAccountId);
    user->Release();
    return 0;
```

Caller (chat side, other module): `ChattingPacketParserHandler::SendAuthenticationToGameServer(Session* s, wchar_t* fullName)` (rva 0xDAE90):
`if (!s || !fullName) return 0; if (!A2GServer::RequestAuthentication(s->gameServerId /*Session+0x50*/, s->uuid /*+0x58*/, fullName)) Send_S2C_LOGIN_RESULT(s, s->[0x1F4], 1000);`

### 2.6 Guild channel authentication (create / join)

Requests are parked on the user's `Session` (chat side) and matched back by channel name when the game server answers.

```
template<class REQ> class GuildChannelRequestContainer<REQ>           (0x48)  udts L9641 / L10516
    std::list<REQ> m_reqList;      // +0x00
    CriticalSection m_cs;          // +0x18
    void Add(const REQ& r)         // rva 0x2EED0 (CREATE) / 0x290B0 (JOIN): lock; if (Find(&r.channelName) != end) return /*dedupe*/; push_back(r)
    iterator Find(const wchar_t* name)   // rva 0x4E00: lock; linear wcscmp on req.channelName; returns end() if absent
    bool Take(const wchar_t* name, REQ& out)   // rva 0x3EF0 / 0x3FF0: lock; it = Find(name); if (it == end) return false; out = *it; erase(it); return true

struct GUILD_CHANNEL_CREATE_REQ   (0xB4)  udts L4841
    wchar_t channelName[64] +0x00;  uint8 isPublic +0x80;  wchar_t password[16] +0x82;
    int32 maxMember +0xA4;  int32 msgId +0xA8;  int32 msgType +0xAC;  uint32 race +0xB0
struct GUILD_CHANNEL_JOIN_REQ     (0xA8)  udts L4873
    wchar_t channelName[64] +0x00;  wchar_t password[16] +0x80;  int32 msgId +0xA0;  int32 msgType +0xA4

bool A2GServer::RequestGuildAuthentication(uint64 gameServerId, ncUuid uuid, const wchar_t* channelName, int cause)   // rva 0xF74A0
    gs = GetInstance()->FindGameServer(gameServerId);
    if (!gs) { LOG(6, "Can not find the Game server(%I64d)", gameServerId); return false; }
    rc = Send_A2G_AUTHENTICATE_GUILD(gs, channelName, uuid, cause);
    gs->Release(); return rc == 0;

int Send_A2G_AUTHENTICATE_GUILD(GameServerSession* gs, const wchar_t* channelName, ncUuid uuid, int cause)    // rva 0xF6750
    (same shape as Send_A2G_AUTHENTICATE_USER with WritePacket_A2G_AUTHENTICATE_GUILD; logs "Send authenticate guild, uuid(%s)"; 0 ok / 5 not sent)
```

Requesters (chat side):

* **CREATE** — `ControlClient::CREATE_CHANNEL(...)` (rva 0x10635F call site):
  `session->AddGuildChannelCreateReq(channelName, isPublic, password, a, b, c, race)` then
  `A2GServer::GetInstance()->RequestGuildAuthentication(session->gameServerId, session->uuid, channelName, /*cause=*/3)`.
* **JOIN** — `ChattingPacketParserHandler::ProcessJoin(...)` (rva 0xDC714 call site; taken when the channel's flag `& 4` is set and the user is not a member):
  `session->AddGuildChannelJoinReq(channelName, password, msgId, msgType)` then `RequestGuildAuthentication(…, /*cause=*/4)`.

Result handling:

```
int Recv_G2A_AUTHENTICATE_GUILD_RESULT(GameServerSession* gs, const u8* buf)          // rva 0xF7C40  (disasm L280008)
    ReadPacket_G2A_AUTHENTICATE_GUILD_RESULT pkt;     // channelName, gameServerId, gameUserId, cause, result
    if (!pkt.Read(buf)) { LOG(8, "Failed to read packet(type:%d)", type); return 1; }
    LogA2GSend(type, gs->GetServerId(), L"Result authenticate guild");
    ncUuid uuid(pkt.gameServerId, pkt.gameUserId);
    ScopeSession ss;
    if (!SessionMng::GetInstance()->FindFromUuid(uuid, ss)) return 0;          // user already gone
    switch (pkt.cause) {
    case 3:                                                                     // CREATE
        GUILD_CHANNEL_CREATE_REQ req;
        if (!ss.session->TakeGuildChannelCreateReq(pkt.channelName, req)) return 0;      // no pending request ⇒ ignore
        if (pkt.result == 0)                                                    // game server confirms guild membership
            return ControlClient::CREATE_GUILD_CHANNEL(uuid, req);
        LOG(4, "Create Fail(%d). no guild member:uuid(%s),channelName(%s)", pkt.result, hex(uuid), req.channelName);
        if (req.msgType == 0x4032)      // C2S_CREATE_AND_JOIN_CHANNEL
            AccountServer::Send_S2C_CREATE_AND_JOIN_CHANNEL_RESULT(ss.session, req.msgId, /*result*/pkt.result, 0u, 0, /*channelName*/nullptr, 0, ncUuid(0,0), /*members*/{});
        else
            AccountServer::Send_S2C_CREATE_CHANNEL_RESULT(ss.session, req.msgId, /*result*/pkt.result, 0u);
        return pkt.result;
    case 4:                                                                     // JOIN
        GUILD_CHANNEL_JOIN_REQ req;
        if (!ss.session->TakeGuildChannelJoinReq(pkt.channelName, req)) return 0;
        if (pkt.result == 0) return ChattingPacketParserHandler::GetInstance()->JoinGuildChannel(uuid, req);
        LOG(8, "Join Fail(%d). no guild member:uuid(%s),channelID(%x),channelName(%s)", pkt.result, hex(uuid), 0, req.channelName);
        if (req.msgType == 0x4032) ChattingPacketParserHandler::GetInstance()->Send_S2C_CREATE_AND_JOIN_CHANNEL_RESULT(ss.session, req.msgId, /*result*/pkt.result, 0u, 0, nullptr, 0, ncUuid(0,0), {});
        else                         ChattingPacketParserHandler::GetInstance()->Send_S2C_JOIN_CHANNEL_RESULT(ss.session, req.msgId, /*result*/pkt.result, 0u, 0, nullptr, 0, ncUuid(0,0), {});
        return pkt.result;
    default: return -1;
    }
```

Signatures (udts): `AccountServer::Send_S2C_CREATE_AND_JOIN_CHANNEL_RESULT(Session*, int msgId, int result, unsigned int, int, const wchar_t* channelName, int, ncUuid, Array<ncUuid,ncUuid,1,0>&)`,
`AccountServer::Send_S2C_CREATE_CHANNEL_RESULT(Session*, int msgId, int result, unsigned int)`,
`ChattingPacketParserHandler::Send_S2C_CREATE_AND_JOIN_CHANNEL_RESULT(…same 9 params…)`, `ChattingPacketParserHandler::Send_S2C_JOIN_CHANNEL_RESULT(…same 9 params…)`.
In the failure paths every parameter after `result` is passed as zero / null / empty.

### 2.7 Session-level notifications from the game server

```
int Recv_MSG_G2A_CHATTING_AVAILABLE(GameServerSession* gs, const u8* buf)        // rva 0xF6A20
    ReadPacket_G2A_CHATTING_AVAILABLE pkt;                                      // characterName, available
    if (!pkt.Read(buf)) { LOG(8, "Failed to read packet(type:%d)", type); return 1; }
    LogA2GSend(type, gs->GetServerId(), L"Change Chatting Available %s", pkt.characterName);
    uint32 serverId = gs->GetServerId(), gameId = gs->GetGameId();
    if (!wcslen(pkt.characterName) || !serverId || !gameId) return 3;           // session not registered
    wchar_t key[65]; swprintf_s(key, 65, L"%s@%d.%d", pkt.characterName, serverId, gameId);
    AccountServer::ChangeChattingAvailable(key, pkt.available);
    return 0;

int Recv_G2A_LOGOUT_NOTIFY(GameServerSession* gs, const u8* buf)                // rva 0xF7A10
    ReadPacket_G2A_LOGOUT_NOTIFY pkt;                                           // characterName
    if (!pkt.Read(buf)) { LOG(8, "Failed to read packet(type:%d)", type); return 1; }
    LogA2GSend(type, gs->GetServerId(), L"Notify Logout %s", pkt.characterName);
    if (!wcslen(pkt.characterName) || !gs->GetServerId() || !gs->GetGameId()) return 3;
    wchar_t key[65]; swprintf_s(key, 65, L"%s@%d.%d", pkt.characterName, gs->GetServerId(), gs->GetGameId());
    LOG(8, "Notify Logout : %s", key);
    AccountServer::KickUser(key);
    return 0;
```

⇒ The canonical account key used between game server and chat server is **`"<characterName>@<serverId>.<gameId>"`**.

### 2.8 A2G summary flows

```
GameServer                              A2GServer (chat)
   |---- G2A_GAME_SERVER_ID(1){gameID, gameServerID} --->|   validate id≠0; set ids; AddGameServer (overwrite rule); 
   |<--- A2G_PROTOCOL_VERSION(7){0x00010001} ------------|   on any failure → ClientDisconnect()
   |---- G2A_KEEP_ALIVE(2) ----------------------------->|   (refreshes 180 s timeout)
   |<--- A2G_AUTHENTICATE_USER(0x4003){name, gsId, guId, cause=1}
   |---- G2A_AUTHENTICATE_USER_RESULT(0x4004) --------->|   LoginReqSessionMng lookup → AccountServer::AuthenticateUserResult
   |<--- A2G_AUTHENTICATE_GUILD(0x4008){chan, gsId, guId, cause=3|4}
   |---- G2A_AUTHENTICATE_GUILD_RESULT(0x4009){chan, …, cause, result} → Take pending REQ → create/join or failure notice
   |---- G2A_LOGOUT_NOTIFY(5){name} -------------------->|   AccountServer::KickUser("name@sid.gid")
   |---- G2A_CHATTING_AVAILABLE(6){name, available} ---->|   AccountServer::ChangeChattingAvailable("name@sid.gid", available)
```

---

## 3. ManagementServer — GM tool protocol (CONNECTION_TYPE 23, port 10261)

### 3.1 What it is

The management port speaks a **subset of the ordinary client protocol**: the same `ReadPacket_C2S_*` / `WritePacket_S2C_*` classes used for
players, restricted to the "GM" op-codes `0x4801..0x481B`. A GM console connects, sends `C2S_GM_LOGIN`, and then issues commands.
Each command is answered with a matching `S2C_*_RESULT` carrying the request's `msgIndex` + the session's `gmUid` + a `u16 result`.

### 3.2 Wire format of GM packets

Frame = `u16 length; u16 type; …` (length includes the 4-byte header). Unlike player packets, the header region after `type` is:

```
C2S GM request :  u16 length | u16 type | u16 _seq | u32 msgIndex | u32 gmUid | <fields…>
S2C GM result  :  u16 length | u16 type | u32 msgIndex | u32 gmUid | <fields…> | u16 result
```

* `_seq` is stored in an `int32_t` member but **read as u16 from the wire** (e.g. `ReadPacket_C2S_READY_CHATID::Read` rva 0x345C0 reads
  `u16,u16,u16,u32,u64,u64`).
* `C2S_GM_LOGIN` is header-only (12-byte class: `_length,_type,_seq`).
* `C2S_CHANNEL_CHATTING_BY_GM` is the one request **without `msgIndex`**: `u16 _seq | u32 gmUid | u64 gameServerId | u64 gameUserId | _P_String channelName | _P_String text`.
* `_P_String` = `u16 charCount` + UTF-16LE; `_P_Binary` = `u16 byteCount` + bytes [inferred from GetLength/Write of sibling packets];
  `_P_VarArray<T>` = `u16 count` + `count × sizeof-wire(T)` (fixed-size elements, no per-element length).

Packet layouts (udts line → fields after the 4-byte frame header):

| Packet | udts | Fields |
|---|---|---|
| `ReadPacket_C2S_GM_LOGIN` (0x4801) | L5020 | *(none)* |
| `WritePacket_S2C_GM_LOGIN_RESULT` (0x4802) | L8910 | `u32 @+8 (PDB name msgIndex — the handler stores the assigned **gmUid** here); u16 result` — frame length 10 |
| `ReadPacket_C2S_READY_CHATID` (0x4803) | L13590 | `u16 _seq; u32 msgIndex; u64 gameServerId; u64 gameUserId` |
| `WritePacket_S2C_READY_CHATID_RESULT` (0x4804) | L10543 | `u32 msgIndex; u64 gameServerId; u64 gameUserId; u16 result` |
| `ReadPacket_C2S_GET_CHATID` (0x4805) | L12365 | `u16 _seq; u32 msgIndex; _P_String chatName` |
| `WritePacket_S2C_GET_CHATID_RESULT` (0x4806) | L9416 | `u32 msgIndex; _P_String chatName; u64 gameServerId; u64 gameUserId; u16 result` |
| `ReadPacket_C2S_LOGIN_STATES_BY_CHATID` (0x4807) | L8623 | `u16 _seq; u32 msgIndex; u32 gmUid; u64 gameServerId; u64 gameUserId` |
| `WritePacket_S2C_LOGIN_STATES_BY_CHATID_RESULT` (0x4808) | L9176 | `u32 msgIndex; u32 gmUid; u64 gameServerId; u64 gameUserId; _P_String chatName; u16 result` |
| `ReadPacket_C2S_LOGIN_STATES_BY_CHATNAME` (0x4809) | L11997 | `u16 _seq; u32 msgIndex; u32 gmUid; _P_String chatName` |
| `WritePacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT` (0x480A) | L11302 | same shape as 0x4808 |
| `ReadPacket_C2S_REQUEST_KICK` (0x480B) | L11348 | `u16 _seq; u32 msgIndex; u32 gmUid; u64 gameServerId; u64 gameUserId` |
| `WritePacket_S2C_REQUEST_KICK_RESULT` (0x480C) | L10984 | `u32 msgIndex; u32 gmUid; u64 gameServerId; u64 gameUserId; u16 result` |
| `ReadPacket_C2S_DESTROY_CHANNEL` (0x480D) | L13805 | `u16 _seq; u32 msgIndex; u32 gmUid; _P_String channelName` |
| `WritePacket_S2C_DESTROY_CHANNEL_RESULT` (0x480E) | L5166 | `u32 msgIndex; u32 gmUid; _P_String channelName; u16 result` |
| `ReadPacket_C2S_SEARCH_CHANNEL_BY_GM` (0x480F) | L8608 | `u16 _seq; u32 msgIndex; u32 gmUid; _P_String pattern; u16 skipCount; u16 searchCount` |
| `WritePacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT` (0x4810) | L13535 | `u32 msgIndex; u32 gmUid; u16 matchCount; _P_VarArray<{_P_String name}> channel` |
| `ReadPacket_C2S_SEARCH_JOINNED_CHANNEL` (0x4811) | L9446 | `u16 _seq; u32 msgIndex; u32 gmUid; u64 gameServerId; u64 gameUserId` |
| `WritePacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT` (0x4812) | L10750 | `u32 msgIndex; u32 gmUid; u64 gameServerId; u64 gameUserId; u16 matchCount; _P_VarArray<{_P_String name}> channel` |
| `ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM` (0x4813) | L8748 | `u16 _seq; u32 msgIndex; u32 gmUid; _P_String channelName; u64 newOpGameServerId; u64 newOpGameUserId` |
| `WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT` (0x4814) | L11250 | `u32 msgIndex; u32 gmUid; _P_String channelName; u64 newOpGameServerId; u64 newOpGameUserId; u16 result` |
| `ReadPacket_C2S_GET_SIGNATURE_KEY_RANGE` (0x4815) | L8675 | `u16 _seq; u32 msgIndex; u32 gmUid` |
| `WritePacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT` (0x4816) | L12448 | `u32 msgIndex; u32 gmUid; _P_Binary Key; _P_Binary signature; u32 range; u16 result` |
| `ReadPacket_C2S_CHANNEL_CHATTING_BY_GM` (0x4817) | L11584 | `u16 _seq; u32 gmUid; u64 gameServerId; u64 gameUserId; _P_String channelName; _P_String text` |
| `WritePacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED` (0x4818) | L9135 | `u32 gmUid; _P_String channelName; u16 cause; _P_String text` |
| `ReadPacket_C2S_BLOCK_USER_BY_GM` (0x4819) | L10302 | `u16 _seq; u32 msgIndex; u32 gmUid; u64 gameServerId; u64 gameUserId; _P_String channelName; u32 blockingTime` |
| `WritePacket_S2C_BLOCK_USER_BY_GM_RESULT` (0x481A) | L9494 | `u32 msgIndex; u32 gmUid; u16 result` |
| `ReadPacket_C2S_SET_OPEN_CHANNEL_BROADCAST` (0x481B) | L9150 | `u16 _seq; u32 msgIndex; u32 gmUid; u8 broadcast` |
| `WritePacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT` (0x481C) | L9302 | `u32 msgIndex; u32 gmUid; u8 broadcast; u16 result` |

Odd op-codes are requests, the following even op-code is the result. (`S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT` is type 0x481C — outside the switch range,
which only covers requests.)

### 3.3 Class layout & construction

```
class `anonymous-namespace'::ManagementSession : SessionTemplate<ManagementSession>   (0x58)  udts L21010
    uint32 m_gmUid +0x50            // 0 until C2S_GM_LOGIN

class ManagementServer : ServerTemplate<ManagementServer, ManagementSession>, PacketParserHandlerTemplate<ManagementSession>   (0xA0)  udts L21147
    static CommandQueue commandQueue   (rva 0x17E8D8)    // std::map<uint16,void*> — vestigial: nothing inserts into it in this build
    static ManagementServer* instance  (rva 0x175BA8)
    static uint32 gmUid                (rva 0x1763B0)    // atomic counter, starts 0
    static map<uint32,void*> m_sessionMap (rva 0x17E8F8) // gmUid → ManagementSession*
```

```
ManagementServer::ManagementServer(AutoDestroyWrapper<IoThreadPool>& pool)        // rva 0xC9F10
    ServerTemplate(pool, /*timeoutPeriod=*/3600000 /*1 h*/, /*timeoutCount=*/0);
    PacketParserHandlerTemplate(); if (!instance) instance = this; m_sessionMap.erase(begin, end);

void ManagementServer::DisconnectSessionHandler(ManagementServer*, ManagementSession* s)   // rva 0x37B10
    DeleteSession(s);            // erase every m_sessionMap entry whose value == s
    commandQueue.Remove(s);      // erase every commandQueue entry whose value == s (always a no-op)

uint32 GetNewGmUid()             // rva 0x37AE0: return InterlockedIncrement(&gmUid)   → first id is 1
void* FindSession(uint32 gmUid)  // rva 0x2EC90: m_sessionMap.find(gmUid) → value or nullptr
void AddSession(uint32 gmUid, void* s)   // rva 0x37B50: m_sessionMap.insert({gmUid, s})
```

### 3.4 Dispatch (`ManagementServer::ProcessPacket`, rva 0xCCD90)

```
void ProcessPacket(ManagementSession* s, char* buf, int len)
    int16 type = *(int16*)(buf + 2);
    switch (type) {                                   // jump table rva 0xCCFC8 over type-0x4801, 27 entries
      case 0x4801: Proc_C2S_GM_LOGIN(s, buf);                       break;
      case 0x4803: Proc_C2S_READY_CHATID(s, buf);                   break;
      case 0x4805: Proc_C2S_GET_CHATID(s, buf);                     break;
      case 0x4807: Proc_C2S_LOGIN_STATES_BY_CHATID(s, buf);         break;
      case 0x4809: Proc_C2S_LOGIN_STATES_BY_CHATNAME(s, buf);       break;
      case 0x480B: Proc_C2S_REQUEST_KICK(s, buf);                   break;
      case 0x480D: Proc_C2S_DESTROY_CHANNEL(s, buf);                break;
      case 0x480F: Proc_C2S_SEARCH_CHANNEL(s, buf);                 break;
      case 0x4811: Proc_C2S_SEARCH_JOINNED_CHANNEL(s, buf);         break;
      case 0x4813: Proc_C2S_CHANGE_CHANNEL_OPERATOR(s, buf);        break;
      case 0x4815: Proc_C2S_GET_SIGNATURE_KEY_RANGE(s, buf);        break;
      case 0x4817: Proc_C2S_CHANNEL_CHATTING_BY_GM(s, buf);         break;
      case 0x4819: Proc_C2S_BLOCK_USER_BY_GM(s, buf);               break;
      case 0x481B: Proc_C2S_SET_OPEN_CHANNEL_BROADCAST(s, buf);     break;
      default: break;                                 // ignored; handler return values are discarded
    }
```

Every handler starts with `ReadPacket_X pkt; if (!pkt.Read(buf)) return 1;` and ends by returning 0 (some paths return 1/5, all ignored).
**No handler checks that the connection has logged in or that `pkt.gmUid` equals the session's `m_gmUid`** — the gmUid in the request is used as-is.

### 3.5 GM login (`Proc_C2S_GM_LOGIN`, rva 0xCBA00)

```
int Proc_C2S_GM_LOGIN(void* s, const u8* buf)
    ReadPacket_C2S_GM_LOGIN pkt; if (!pkt.Read(buf)) return 1;        // payload must be exactly {u16 seq}
    uint32 id = GetNewGmUid();                                        // no credential check of any kind
    ((ManagementSession*)s)->SetGmUId(id);
    AddSession(id, s);                                                // m_sessionMap[id] = s
    WritePacket_S2C_GM_LOGIN_RESULT out;                              // { u32 gmUid @+8, u16 result @+0xC }
    out.gmUid = id; out.result = 0;
    if (!SendServerPacket(((ManagementSession*)s)->GetSession(), out)) return 5;
    LogS2GSend(pkt._type, id, L"GM Login");
    return 0;
```

Result frame: `[u16 len=10][u16 0x4802][u32 gmUid][u16 result=0]` (`WritePacket_S2C_GM_LOGIN_RESULT::Write` rva 0x278E0 writes `u32` then `u16`; GetLength = 10). The GM client must use this `gmUid` in subsequent requests;
asynchronous-style replies (`ControlClient::*_RESULT`) are routed with `ManagementServer::FindSession(gmUid)`.

### 3.6 Command semantics

Common helper shape (all return 0 on success, 5 if the send fails):

```
int Send_S2C_X_RESULT(void* s, u16 msgIndex, u32 gmUid, …, int result)
    WritePacket_S2C_X_RESULT p; p.msgIndex = msgIndex; p.gmUid = gmUid; p.<fields> = …; p.result = (u16)result;
    LogS2GSend(p._type, gmUid, L"<text>");
    return SendServerPacket(((ManagementSession*)s)->GetSession(), p) ? 0 : 5;
```

| Op | Handler (rva) | Behaviour |
|---|---|---|
| 0x4803 READY_CHATID | `Proc_C2S_READY_CHATID` 0xCB830 | `u = UserCache::FindAndLock(ncUuid(gsId,guId))`; reply `{msgIndex, u's gameServerId/gameUserId (echoed), result}`: `0` if a `User` is cached for that character, `1000` if not. |
| 0x4805 GET_CHATID | `Proc_C2S_GET_CHATID` 0xCBB30 | If `!IsValidChatName(chatName)` → result **102**. Else `UserCache::FindAndLock(chatName)`: found → **0**, not found → **1000**. Echoes `chatName`. |
| 0x4807 LOGIN_STATES_BY_CHATID | 0xCB5E0 | `UserCache::FindAndLock(uuid)`: found → `{uuid, user->characterName (User+0x10, ≤64 wchars), result = user->[0x240]}`; else `{uuid, L"", 0}`. Returns 1. |
| 0x4809 LOGIN_STATES_BY_CHATNAME | 0xCB240 | Empty `chatName` → `{uuid 0, chatName, 0}`. Else lookup by name: found → `{user->uuid, chatName, user->[0x240]}`, else `{uuid 0, chatName, 0}`. Returns 1. |
| 0x480B REQUEST_KICK | 0xCCC00 | `UserCache::FindAndLock(uuid)` not found → result **912** (0x390). Else `ControlClient::REQUEST_KICK(msgIndex, gmUid, uuid)` which does `KickSession(userSession, 0x391)` and replies result **0** (**912** again if the session vanished). |
| 0x480D DESTROY_CHANNEL | 0xCCA70 | Empty `channelName` or `ChannelMng::FindAndLock(name) == null` → result **700** (0x2BC). Else `ControlClient::DESTROY_CHANNEL(msgIndex, gmUid, channelName, channelId)` = `AccountServer::BroadcastDestroyChannel(channelId, 0)`; `LogDestroyChannel(channelId)`; LOG(8,"Destroy Success:channelID(%x)"); reply result 0. Handler returns 1 on this path. |
| 0x480F SEARCH_CHANNEL | 0xCABF0 | Empty `pattern` → result `{matchCount 0}`. Else `Array<uint32> ids; ChannelMng::Search(pattern, ids); n = ids.size()`; `count = (skipCount == 0) ? n : (skipCount < n ? min(n - skipCount, searchCount) : 0)`; for `i < count`: `ch = ChannelMng::FindAndLock(ids[skipCount+i])` → append `ch->name`. Reply `{msgIndex, gmUid, matchCount = n, channel[]}`. |
| 0x4811 SEARCH_JOINNED_CHANNEL | 0xCBE10 | `uuid.IsZero()` or user not cached → `{msgIndex, gmUid, gsId, guId, matchCount 0}`. Else `ControlClient::SEARCH_JOINNED_CHANNEL(msgIndex, gmUid, uuid)`: `userSession->GetChannels(&ids)`, resolves each id to a channel name and replies `{…, matchCount, channel[]}`. |
| 0x4813 CHANGE_CHANNEL_OPERATOR | 0xCC840 | Empty `channelName` / channel not found → result **700**. Else `ControlClient::CHANGE_CHANNEL_OPERATOR(msgIndex, gmUid, channelName, ncUuid(newOp))`: `rc = ChangeChannelOperator(ch, ch->operator /*Channel+0xC0*/, newOp)`; `rc != 0` → reply `rc`; else collect members + banned list, `AccountServer::BroadcastChannelOperatorChanged(channelId, ch->[0x90], members, banned, newOp, oldOp, true)`, reply **0**. |
| 0x4815 GET_SIGNATURE_KEY_RANGE | 0xCBD80 | `ControlClient::GET_SIGNATURE_KEY_RANGE(msgIndex, gmUid)`: replies `{Key = AccountServer::GetKey(), signature = AccountServer::GetSignature(), range = AccountServer::GetAllowedDiffTime(), result 0}`. |
| 0x4817 CHANNEL_CHATTING_BY_GM | 0xCC090 | Empty `channelName` → `Send_S2C_CHANNEL_CHATTING_BY_GM_FAILED(s, channelName, 700, text)`. GM character not in `UserCache` → FAILED(**4095**). Channel not found → FAILED(**4095**). GM not a member of the channel → unlock, FAILED(**4095**). Otherwise: `LogClient::SendLog(user->[0x114], 3, L"%d,%s,%d,%I64u,%I64u,%s,%u,%s,%s,,,,%s", stamp, 3, user->[0x248], guId, user->[0x92] (plaync name), channelId, channelName, user->characterName, …, text)`; `ChannelMng::IncrementChatting()`; `ch->GetMembers(&members)`; `ch->chatGuard(+0xF0).Add(GetTickCount())`; `ChattingPacketParserHandler::BroadcastChannelChatting(channelId, members, uuid, /*_MessageType=*/1 /*SYSTEM*/, text)`; returns 1. |
| 0x4819 BLOCK_USER_BY_GM | 0xCA370 | Channel not found / target user not cached / target not a member → result **4095** (0xFFF), each after unlocking. Else `m = member; m->[0x1C] = GetTickCount(); m->[0x20] = GetTickCount() + blockingTime*1000;` unlock; `LogS2GSend(type, gmUid, L"Blocking userId(%I64u) : curr(%s) blockingTime(%d)", …)`; reply result **0**. |
| 0x481B SET_OPEN_CHANNEL_BROADCAST | 0xCA190 | `ChannelMng::SetChannelBroadcast(pkt.broadcast != 0)`; reply `{msgIndex, gmUid, broadcast = ChannelMng::GetChannelBroadcast(), result 0}`. |

### 3.7 `ControlClient` — the command executor (static class, udts L11917)

All `ControlClient::*_RESULT(u16 msgIndex, u32 gmUid, …)` share this epilogue:
`void* s = ManagementServer::FindSession(gmUid); if (!s) return 4; return ManagementServer::GetInstance()->Send_S2C_*_RESULT(s, msgIndex, gmUid, …);`

```
ControlClient::REQUEST_KICK(msgIndex, gmUid, uuid)                       // rva 0x105B80
    if (SessionMng::FindFromUuid(uuid, ss) && ss.session) { KickSession(ss.session, 0x391); return REQUEST_KICK_RESULT(…, 0); }
    return REQUEST_KICK_RESULT(…, 0x390);

ControlClient::DESTROY_CHANNEL(msgIndex, gmUid, channelName, channelId) // rva 0x105AF0
    AccountServer::BroadcastDestroyChannel(channelId, 0); LogDestroyChannel(channelId);
    LOG(8, "Destroy Success:channelID(%x)"); DESTROY_CHANNEL_RESULT(…, channelId, 0); return 0;

ControlClient::CHANGE_CHANNEL_OPERATOR(msgIndex, gmUid, channelName, newOp)   // rva 0x105800
    ch = ChannelMng::FindAndLock(channelName);
    if (!ch) { CHANGE_CHANNEL_OPERATOR_RESULT(…, newOp, 0x2BC); return 0; }
    rc = ChangeChannelOperator(ch, ch->operator, newOp);
    if (rc) { Unlock(ch->id); return CHANGE_CHANNEL_OPERATOR_RESULT(…, newOp, rc); }
    … GetMembers / GetBannedList … ; Unlock(ch->id);
    AccountServer::BroadcastChannelOperatorChanged(ch->id, ch->[0x90], members, banned, newOp, oldOperator, true);
    return CHANGE_CHANNEL_OPERATOR_RESULT(…, newOp, 0);

ControlClient::GET_SIGNATURE_KEY_RANGE(msgIndex, gmUid)                  // rva 0x104A60
    char signature[0x17]; strcpy_s(signature, 0x17, AccountServer::GetInstance()->GetSignature());
    char key[0x40];       strcpy_s(key, 0x40, AccountServer::GetInstance()->GetKey());
    return GET_SIGNATURE_KEY_RANGE_RESULT(msgIndex, gmUid, key, signature, AccountServer::GetInstance()->GetAllowedDiffTime(), 0);

ControlClient::SEARCH_JOINNED_CHANNEL(msgIndex, gmUid, uuid)             // rva 0x1048F0
    vector<uint32> ids; if (SessionMng::FindFromUuid(uuid, ss) && ss.session) ss.session->GetChannels(&ids);
    return SEARCH_JOINNED_CHANNEL_RESULT(msgIndex, gmUid, uuid, ids);   // rva 0x104660: names via ChannelMng::FindAndLock per id
```

Channel creation helpers used by both the chat module and the UIC flow:

```
ControlClient::CREATE_CHANNEL(ncUuid owner, channelName, u8 isPublic, u8 isVoice, password, int maxMember, int msgId, int msgType, u32 race, u16 clientType)  // rva 0x106150
    if (clientType == 0 || msgType == 0) return CreateChannel(owner, channelName, isPublic, isVoice, password, maxMember, msgId, msgType, race);   // plain path
    // guild path
    if (!SessionMng::FindFromUuid(owner, ss) || !ss.session) { LOG(6, "Create Channel Fail(clientDisconnected):channelName(%s)"); return 4; }
    ss.session->AddGuildChannelCreateReq(channelName, isPublic, password, maxMember, msgId, msgType, race);
    if (!A2GServer::GetInstance()->RequestGuildAuthentication(owner.gameServerId, owner, channelName, /*cause=*/3)) {
        GUILD_CHANNEL_CREATE_REQ req;
        if (ss.session->TakeGuildChannelCreateReq(channelName, req))                 // un-park the request
            if (req.msgType == 0x4032) AccountServer::Send_S2C_CREATE_AND_JOIN_CHANNEL_RESULT(ss.session, req.msgId, /*result*/0x38F /*911*/, 0u, 0, nullptr, 0, ncUuid(0,0), {});
            else                       AccountServer::Send_S2C_CREATE_CHANNEL_RESULT(ss.session, req.msgId, 0x38F, 0u);
        return 0;
    }
    return 0;

ControlClient::CREATE_GUILD_CHANNEL(ncUuid owner, const GUILD_CHANNEL_CREATE_REQ& req)   // rva 0x106090  (called from Recv_G2A_AUTHENTICATE_GUILD_RESULT)
    return CreateChannel(owner, req.channelName, req.isPublic, /*isVoice=*/1, req.password, req.maxMember, req.msgId, req.msgType, req.race);

ControlClient::DO_UIC_CREATE_CHANNEL(const UicReqRoomCreate& r)          // rva 0x1064D0  (continuation after UIC name inspection, see §9)
    ScopeSession ss(r.m_session); LOG(9, "DO_UIC_CREATE_CHANNEL : session(%p), uuid(%s)");
    int rc = -1;
    if (Channel* ch = ChannelMng::FindAndLock(r.m_channelName)) {
        ChannelMng::Unlock(ch->id);
        if (r.m_type == 0x400B /*C2S_CREATE_CHANNEL*/) return ChattingPacketParserHandler::Send_S2C_CREATE_CHANNEL_RESULT(ss.session, r.m_msgIndex, /*result*/0x2C1 /*705*/, 0u);
        return ChattingPacketParserHandler::JoinExistChannel(ss.session->uuid, r.m_channelName, r.m_password, r.m_type, r.m_msgIndex, /*bool*/true);
    }
    rc = CREATE_CHANNEL(ss.session->uuid, r.m_channelName, r.m_isPublic, r.m_isGuild, r.m_password, r.m_maxMember, r.m_msgIndex, r.m_type, r.m_race, r.m_clientType);
    … (then verifies the channel now exists and that its operator equals the session uuid) …
    return rc;
```

### 3.8 Quirks worth reproducing / knowing

* **GM login is unauthenticated**; the management port must be network-isolated in production.
* `WritePacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED::GetLength` (rva 0x36E80) adds `4 + 4 + 2·len(channelName) + 2 + 2 + 2·len(text)` but its
  `Write` (rva 0x36F70) emits `len,type(4) + gmUid(4) + chanCount(2) + chars + cause(2) + textCount(2) + chars` — the `cause` field is not
  counted, so `Write`'s `ptr == start+_length` self-check fails and it returns false. `Send_S2C_CHANNEL_CHATTING_BY_GM_FAILED` therefore always
  returns 5 and **the failure notice is never put on the wire** in the original binary.
* `ManagementServer::gmUid` is a process-wide atomic; `LogS2GSend` in several handlers logs the *current* global value rather than the request's.

---

## 4. GateServer — uuid-demultiplexing client proxy (CONNECTION_TYPE 25, port 20241 "GatePort")

### 4.1 Purpose

One TCP connection from a client carries traffic for **several logical account sessions**. The gate identifies the target `Session` by the
`ncUuid` embedded in each packet and feeds the bytes to that session's normal `Session::ParseData` (i.e. the regular C2S handler). It is
the "gate" port advertised as `GatePort` in `ChatServerList_Server.xml` (`_ConnType`: 400 CLIGATE, 401 GAMEGATE, 402 WEBGATE).

### 4.2 Layout

```
class GateSession : SessionTemplate<GateSession>               (0xE0)  udts L13935
    CRITICAL_SECTION m_preSessionLock            +0x50
    vector<Session*>   m_preSessionList          +0x78     // account sessions created by C2S_NP_LOGIN, not yet bound to a uuid
    CRITICAL_SECTION m_accountSessionLock        +0x98
    multimap<ncUuid, Session*> m_accountSessionMap +0xC0  // uuid → logged-in account session(s)

class GateServer : ServerTemplate<GateServer, GateSession>, PacketParserHandlerTemplate<GateSession>   (0xA0)  udts L14728
    static GateServer* s_instance   (rva 0x1763A8)
```

```
GateServer::GateServer(pool)                                     // rva 0xCD940
    ServerTemplate(pool, /*timeoutPeriod=*/900000 /*15 min*/, /*timeoutCount=*/100);
    PacketParserHandlerTemplate(); if (!s_instance) s_instance = this;
StartServiceW()  { return ServerTemplate::StartServiceW(); }    // rva 0xCD8B0
KeepAlive()      { ServerTemplate::KeepAlive(); }               // rva 0xCD070
```

### 4.3 Receive path

```
void GateServer::ReceiveDataHandler(TcpNode*, TcpSession* ts, char* data, int len)      // rva 0xCD7E0 (overrides the template hook)
    GateSession* gs = ts->GetAppData();
    if (!gs) { LOG(6, "%s: NULL Session object. TcpSession(%p)"); return; }
    this->m_timeoutManager->UpdateTimeout(ts);          // vtable +0x38 of TcpNodeHandlerServerTemplate
    gs->ParseData(data, len);                           // → PacketParser → PacketHandler → GateServer::ProcessPacket

void GateServer::ProcessPacket(GateSession* gs, char* buf, int len)                     // rva 0xCDB00
    GateServer* self = GetInstance(); if (!self) { gs->Disconnect(); return; }
    uint16 type = *(uint16*)(buf + 2);
    ncUuid uuid;
    if (type <= 0x4006) {
        if (type == 0x4006) {                                   // C2S_NP_LOGIN → open a new logical account session on this connection
            Session* acct = AllocAccountSession(gs->GetSession());
            if (!acct) return;
            ScopeSession ss; ss.SetSession(acct);
            EnterCriticalSection(&gs->m_preSessionLock);
            gs->m_preSessionList.push_back(acct);
            acct->Retain();
            LeaveCriticalSection(&gs->m_preSessionLock);
            acct->ParseData(buf, len);                          // the login packet is handled by the normal Session parser
            return;
        }
        if (type == 0x0012 /*C2S_LEAVE_CHANNEL*/ || type == 0x0018 /*C2S_CHANNEL_CHATTING*/ || type == 0x00FF /*C2S_ACTIVATE_VOICECHAT*/)
            uuid = GetNcUuidFromNoTransData(buf);
        else return;                                            // dropped
    } else {
        if (type - 0x4007 > 0x20) return;
        switch (type) {                                         // jump table rva 0xCDEB0 / index table 0xCDEBC
            case 0x400B: case 0x400D: case 0x4010: case 0x4014: case 0x4016: case 0x401B:
            case 0x4020: case 0x4022: case 0x4024: case 0x4027:
                uuid = GetNcUuidFromTransData(buf);   break;    // CREATE_CHANNEL, JOIN_CHANNEL, JOIN_OPEN_CHANNEL, GET_CHANNEL_MEMBER,
                                                                // GET_CHANNEL_BANNED_MEMBER, BAN_FROM_CHANNEL, UNBAN_FROM_CHANNEL,
                                                                // SEARCH_CHANNEL, CHANGE_CHANNEL_OPERATOR, CHANGE_CHANNEL_PROPERTY
            case 0x4007:
                uuid = GetNcUuidFromNoTransData(buf); break;    // C2S_WEB_LOGOUT
            default: return;                                    // everything else is dropped by the gate
        }
    }
    EnterCriticalSection(&gs->m_accountSessionLock);
    if (gs->m_accountSessionMap.find(uuid) != end) {            // only uuids registered on this gate connection are served
        ScopeSession ss;
        if (SessionMng::GetInstance()->FindFromUuid(uuid, ss)) ss.session->ParseData(buf, len);
    }
    LeaveCriticalSection(&gs->m_accountSessionLock);
```

Header layouts assumed by the two extractors (this is where the "seq width varies" rule is visible):

```
ncUuid GetNcUuidFromNoTransData(char* buf)     // rva 0xCD090: header {u16 len; u16 type; u16 seq} = 6 bytes
    return ncUuid(*(u64*)(buf + 0x06), *(u64*)(buf + 0x0E));       // gameServerId @6, gameUserId @14
ncUuid GetNcUuidFromTransData(char* buf)       // rva 0xCD0E0: header {u16 len; u16 type; u32 seq} = 10 bytes
    return ncUuid(*(u64*)(buf + 0x0A), *(u64*)(buf + 0x12));       // gameServerId @10, gameUserId @18
```

### 4.4 Session bookkeeping (called from the chat module after login/logout)

```
Session* GateServer::AllocAccountSession(TcpSession* ts)                   // rva 0xCD9E0
    appData = ts->GetAppData(); if (!appData) return nullptr;
    h = ChattingPacketParserHandler::GetInstance();                    // the *player* packet handler
    parser = PacketParser::Create(/*headerLength=*/2, h, h->GetPacketPool());
    if (!parser) return nullptr;
    Session* s = new (0x2D0) Session(ts, parser);                      // the regular account Session class
    if (!s) { parser->Destroy(); return nullptr; }
    parser->SetAppData(s); s->Retain(); return s;
void GateServer::FreeAccountSession(Session* s)  { s->Release(); }        // rva 0xCD040

void GateServer::RegisterSessionInGate(ncUuid uuid, Session* s)           // rva 0xCD3C0
    gs = s->GetSession()->GetAppData(); if (!gs) return;
    Session* found = nullptr;
    EnterCriticalSection(&gs->m_preSessionLock);
    for (it in gs->m_preSessionList) if (*it == s) { found = s; gs->m_preSessionList.erase(it); s->Release(); break; }
    LeaveCriticalSection(&gs->m_preSessionLock);
    if (found) {
        EnterCriticalSection(&gs->m_accountSessionLock);
        gs->m_accountSessionMap.insert(make_pair(uuid, s));
        s->Retain();
        LeaveCriticalSection(&gs->m_accountSessionLock);
    }

void GateServer::RemoveSessionInGate(Session* s)                          // rva 0xCD130
    gs = s->GetSession()->GetAppData(); if (!gs) return;
    lock m_accountSessionLock; find entry with value == s;
      if found: erase; s->Release(); AccountServer::GetInstance()->DisconnectSessionHandler(NULL, s) [vtable+0x30]; Unlock; FreeAccountSession(s); return;
    lock m_preSessionLock; find s in m_preSessionList;
      if found: erase; s->Release(); AccountServer disconnect handler; Unlock; FreeAccountSession(s);

void GateServer::DisconnectSessionHandler(GateServer*, GateSession* gs)   // rva 0xCD580 — the gate TCP connection dropped
    if (!gs) return;
    lock m_accountSessionLock; for every (uuid, s) in gs->m_accountSessionMap (erasing as it goes):
        s->Release(); AccountServer::GetInstance()->DisconnectSessionHandler(NULL, s); FreeAccountSession(s);      Unlock
    lock m_preSessionLock;     for every s in gs->m_preSessionList (erasing as it goes):
        s->Release(); AccountServer disconnect handler; FreeAccountSession(s);                                      Unlock
```

### 4.5 `QqManager` (udts L14710) — Tencent QQ-id ↔ character binding

```
class QqManager (0x48)  { CRITICAL_SECTION m_qqLock +0; map<ncUuid,uint32> m_qqidMap +0x28; static QqManager* s_instance (rva 0x1763B8); }
GetInstance()                       // rva 0x80A0: lazy singleton (new 0x48), ctor initialises the lock and clears the map
bool InsertQqid(ncUuid, u32 qqid)   // rva 0x101750: if (qqid == 0) return false; lock; ok = m_qqidMap.insert({uuid, qqid}).second; unlock;
                                    //                  if (!ok) LOG(6, "InsertQqid fail :uuid(%s),qqid(%u)"); return ok
bool GetQqid(ncUuid, u32* out)      // rva 0x101400: lock; find → *out = value, true; else false
u32  GetQqid(ncUuid)                // rva 0x101350: value or 0
bool CheckQqid(ncUuid, u32 qqid)    // rva 0x1014B0: true iff map[uuid] == qqid; else LOG(6,"CheckQqid fail(QQID Mismatch :uuid(%s),qqid(%u),mqqid(%u)")
bool DeleteQqid(ncUuid)             // rva 0x101610: erase; false + LOG(6,"CheckQqid fail(QQID delete fail :uuid(%s)") if absent
void DeleteInstance()               // rva 0x4E810
```

Callers: `UicClient::Notify` / `UicClient::NotifyExtChat` (the UIC callback payload carries the QQ id that is bound to the character, §9).

---

## 5. Watchdog — runtime-statistics responder (CONNECTION_TYPE 255, port 10255)

### 5.1 What it does

Despite the name, this module is a **passive query endpoint for an external supervisor** (the "M" side). The chat server never initiates
traffic on it and has no application-level keep-alive; an external agent connects and polls. Exactly one request type is accepted.

```
class `anonymous-namespace'::WatchdogSession : SessionTemplate<WatchdogSession>   (0x50)  udts L21001 — no extra members
class Watchdog : ServerTemplate<Watchdog, WatchdogSession>, PacketParserHandlerTemplate<WatchdogSession>  (0xA0)  udts L20058
    static Watchdog* instance   (rva 0x176468)
```

```
Watchdog::Watchdog(AutoDestroyWrapper<IoThreadPool>& pool)       // rva 0x1041A0
    ServerTemplate(pool, /*timeoutPeriod=*/7200000 /*2 h*/, /*timeoutCount=*/0);
    PacketParserHandlerTemplate(); if (!instance) instance = this;
    // NOTE: created on the EXTERNAL io thread pool (see §1.2)
```

### 5.2 Protocol

```
M → A  M2A_GET_RUN_TIME_INFO     (type 0x0803)   [u16 len=6][u16 type=0x0803][u16 msgIndex]
A → M  A2M_GET_RUN_TIME_INFO_RESULT (type 0x0803 — same type id!)
       [u16 len][u16 type=0x0803][u16 msgIndex][u16 result][u32 subWCRev][u32 tickCount][i64 time][u16 count][u32 info[count]…]
       GetLength = 26 + 4*count        (rva 0x4F2E0);  Write rva 0x4F3A0;  ReadPacket_M2A_GET_RUN_TIME_INFO::Read rva 0x4F1B0
```

(udts L24322 `ReadPacket_M2A_GET_RUN_TIME_INFO {i32 _length; i32 _type; u16 msgIndex}`, L24332 `WritePacket_A2M_GET_RUN_TIME_INFO_RESULT {…; u16 msgIndex +8; u16 result +0xA; u32 subWCRev +0xC; u32 tickCount +0x10; i64 time +0x18; _P_VarArray<_S_info{u32 value}> info +0x20}`, L24392 `WritePacket_M2A_GET_RUN_TIME_INFO`.)

```
void Watchdog::ProcessPacket(WatchdogSession* s, char* buf, int len)        // rva 0x1042E0
    if ((int16)*(u16*)(buf + 2) != 0x0803) return;                         // anything else is silently ignored
    ReadPacket_M2A_GET_RUN_TIME_INFO req;
    WritePacket_A2M_GET_RUN_TIME_INFO_RESULT res;
    if (!req.Read(buf)) {
        LOG(6, "ReadPacket_M2A_GET_RUN_TIME_INFO::Read failed.");
        res.result = 0xFFFF; res.info.alloc(0);                            // msgIndex left 0, other header fields 0
        if (!SendServerPacket(s->GetSession(), res)) LOG(6, "Sending WritePacket_A2M_GET_RUN_TIME_INFO_RESULT failed.");
        return;
    }
    uint32 roomA, roomB, roomC;  RelayClientAgent::GET_ROOM_INDEX(roomA, roomB, roomC);   // static, see §10
    res.msgIndex  = req.msgIndex;
    res.result    = 0;
    res.subWCRev  = s_svnRev;                     // build revision constant
    res.tickCount = GetTickCount();
    res.time      = _time64(nullptr);
    res.info.alloc(11);
    res.info[0]  = SessionMng::GetInstance()->GetSize();
    res.info[1]  = SessionMng::GetInstance()->GetSessionObjectCount();
    res.info[2]  = CriticalSection::nLockGlobal;
    res.info[3]  = ChannelMng::GetInstance()->GetSize();
    res.info[4]  = ChannelMng::GetInstance()->GetChannelCreated();
    res.info[5]  = ChannelMng::GetInstance()->GetChannelDestroyed();
    res.info[6]  = ChannelMng::GetInstance()->GetChannelChatting();
    res.info[7]  = ChattingPacketParserHandler::GetProcessedPackets();
    res.info[8]  = roomA;   res.info[9] = roomB;   res.info[10] = roomC;    // = GET_ROOM_INDEX out-params 1, 2, 3 in order
    if (!SendServerPacket(s->GetSession(), res)) LOG(6, "Sending WritePacket_A2M_GET_RUN_TIME_INFO_RESULT failed.");
```

The only frames the Watchdog ever emits are these replies (there is no `Send_*` method on the class). With the stock config
(`MAX_SESSIONS=5`, `CONNECT_SESSION_COUNT=1`) a single poller is expected.

---

## 6. WebGateClient / NpPacketParser — NP authentication web gate

### 6.1 Config (`NP_AUTHENTICATION_CONFIG`, udts L12840)

```
struct NP_AUTHENTICATION_CONFIG {              // 0x1A4
    char appId[65]        +0x000;              // XML <NP_AUTHENTICATION APPID=…>
    char appSecret[257]   +0x041;              // XML <NP_AUTHENTICATION APPSECRET=…>
    NP_GATE_CONFIG gameGateClient +0x144;      // unused by this module (other gate)
    NP_GATE_CONFIG webGateClient  +0x174;      // XML <WEB_GATE IP= PORT= CONNECT_SESSION_COUNT= RECEIVE_BUFFER_SIZE= SEND_BUFFER_SIZE= APPINDEX= PROGRAMID= BUILDID=>
};
struct NP_GATE_CONFIG {                        // 0x30
    bool isEnable +0; char serverAddress[16] +1; int port +0x14; int connectSessionCount +0x18;
    int rcvBufSize +0x1C; int sendBufSize +0x20; int appIndex +0x24; int programId +0x28; int buildId +0x2C;
};
```

`WebGateClient::GetConfig()` (rva 0x100370): calls `GetNPAuthenticationConfig(cfg)`, then
`NpClientTemplate<WebGateClient>::SetConfig(cfg.webGateClient.serverAddress, cfg.webGateClient.port, connectSessionCount,
rcvBufSize, sendBufSize, appIndex, programId, buildId)` (sets `s_config` at rva 0x183C40 and globals 0x183C50..0x183C68),
`SetNpAppId(cfg.appId)`, `SetNpAppSecret(cfg.appSecret)`, `s_isEnable = cfg.webGateClient.isEnable`.
`WebGateClient::CreateClients(pool, n)` (rva 0x1008F0): `GetConfig(); if (!s_isEnable) return 1; return NpClientTemplate::CreateClients(pool, n, true);`

`NpClientTemplate<WebGateClient>` layout (udts L20891, 0xD0): `TcpNodeHandler +0, NpPacketParserHandler +8, TimeoutManagerHandler +0x10;
int m_connected +0x18; CRITICAL_SESSION m_sessionLock +0x20; TcpSession* m_tcpSession +0x48; NpPacketParser* m_npPacketParser +0x50;
map<npTransaction*,ncUuid> m_transactionMap +0x58; CRITICAL_SECTION m_transactionLock +0x78; IoThreadPool* m_ioThreadPool +0xA0;
int m_ioThreadCount +0xA8; PacketPool* m_packetPool +0xB0; TcpNode* m_tcpNode +0xB8; TimeoutManager* m_transactionManager +0xC0;
int m_clientId +0xC8`. Statics: `s_config` 0x183C40, `s_npClientList` 0x184E18, `s_seqNo` 0x1822A0, reconnect/ping/timeout thread handles
0x182250/0x182258/0x182260, stop event 0x182268, `s_appId` 0x183D70, `s_appSecret` 0x183C70.

Lifecycle:
```
CreateClients(pool, n, isClient=true)   // rva 0x51140: for each of n: new WebGateClient(pool, clientId); StartServiceW(); on failure StopService()
StartServiceW()                         // rva 0x51DB0: Initialize(); _beginthreadex(Reconnect); Connect(); _beginthreadex(Ping); _beginthreadex(CheckTimeout)
Initialize()                            // rva 0x52600: PacketPool::Create(rcvBufSize, sendBufSize);
                                        //   IoThreadPool::CreateTcpClient("0.0.0.0" /*or s_config.serverAddress*/, port, rcvBuf, sendBuf, this);
                                        //   NpPacketParser::Create(this handler, pool); TimeoutManager::Create(this)
Connect()                               // rva 0x52350: m_tcpNode->CreateFreeTcpSession(s_config.connectSessionCount); TcpNode::ConnectTcpSession(host, port)
Reconnect(void*)                        // rva 0x523D0: loop on s_stopEvent → Connect()
Ping(void*)                             // rva 0x52490: loop on s_stopEvent → Send_STS_PING()
CheckTimeout(void*)                     // rva 0x52550: loop on s_stopEvent → m_transactionManager->CheckTimeout(timeout, maxCount)
ConnectTcpSessionHandler(...)           // rva 0x518F0 (base) / 0x1007B0 (WebGateClient override):
                                        //   on success: m_tcpSession = session; m_connected = 1; Send_STS_CONNECT(…, 0x192, …);
                                        //   LOG(8, "NP WebGate(%S:%d) is connected.[0x%p]"); on failure LOG(9, "failed to connect NP WebGate…")
DisconnectTcpSessionHandler(...)        // rva 0x100490: lock; m_tcpSession = nullptr; m_connected = 0; m_npPacketParser->Reset(); unlock;
                                        //   LOG(8, "NP WebGate(%S:%d) is disconnected.[0x%p]")
```

### 6.2 NP wire framing (exact, recovered from `NpPacketParser::ParseHeader` 0xFEAB0 / `ParseData` 0xFF000 / `ParseContents` 0xFE9D0)

The NP protocol is a **textual, HTTP-like, CRLF-delimited** exchange carried over TCP (no 6-byte binary header on this link).
`ParseData` accumulates bytes in `m_prevPacket` (parser+0x30) until it finds a terminator:

| Terminator found | `m_parseMode` (parser+0x08) | Meaning |
|---|---|---|
| `\r\n\r\n` | `PARSE_HEADER = 1` | end of an NP header block; the following bytes are a body |
| `</Reply>` | `PARSE_CONTENTS = 2` | end of an XML reply body |
| `</Message>` | `PARSE_CONTENTS = 2` | end of an XML message body |
| `}` | `PARSE_CONTENTS = 2` | end of a JSON body |

The bytes before the terminator are copied into a `Packet`, then:
* mode 1 → `ParseHeader(buf, len)`: tokenises lines with `strtok_s(..., "\r\n", &ctx)` and tokens within a line with
  `strtok_s(..., " \t\n\r", &ctx)`;
* mode 2 → `ParseContents(buf, len)`: if the body starts with `{` (JSON) or `<` (XML), calls the registered
  `NpPacketParserHandler` callback with `(status = headerInfo.status or uri, transactionId, body, bodyLen)`:
  - `HEADERTYPE_RESPONSE(2)` → `vtable+0` callback with `(headerInfo.transactionId /*+0x14*/, headerInfo.status /*+0x10*/, body, len)`;
  - `HEADERTYPE_REQUEST(1)`  → `vtable+8` callback with `(headerInfo.uri pointer /*+0x08*/, uriLength = headerInfo.status /*+0x10*/, body, len)`.

`HeaderInfo` (parser+0x10, udts L4470): `HEADERTYPE type +0; char* uri +8; int status +0x10; int transactionId +0x14; int contentlength +0x18`.

**Request header** — first token must be `POST` (4 chars):
```
POST <uri> <protocol>\r\n
s:<transactionId>\r\n         (or "t:<transactionId>")
l:<contentLength>\r\n
\r\n
<body>
```
When the header ends, `type = HEADER_REQUEST (1)`. (`GET` is recognised but ignored; no fields parsed.)

**Response header** — first token `HTTP` or `STS`:
```
HTTP <status> …\r\n            (also "STS <status>")
Content-Length:<n>\r\n         (or "l:<n>")
s:<transactionId>\r\n          (or "t:<transactionId>")
\r\n
<body>
```
When the header ends, `type = HEADER_RESPONSE (2)`.

### 6.3 Outbound frames (all built with `sprintf_s` into 0x1000-byte buffers and sent verbatim by `SendData`)

**STS connect** (`Send_STS_CONNECT`, rva 0x51720; format at 0x11E850, frame at 0x11E928):
```
POST /Sts/Connect STS/1.0\r\nl:<bodyLen>\r\n\r\n
<Connect>\r\n<ConnType>%d</ConnType>\r\n<Process>%d</Process>\r\n<ProductType>%d</ProductType>\r\n
<AppIndex>%d</AppIndex>\r\n<Address>%s</Address>\r\n<Program>%d</Program>\r\n<Build>%d</Build>\r\n<Epoch>%d</Epoch>\r\n</Connect>\r\n
```
(the ints come from `s_config.appIndex/programId/buildId` and `GetTickCount()`/`GetCurrentProcessId()`/`gethostaddr()`).

**STS ping** (rva 0x52880, string 0x11E958): `POST /Sts/Ping STS/1.0\r\nl:0\r\n\r\n` — sent periodically by the Ping thread.

**Auth login-token request** (`WebGateClient::SendLoginToken(ncUuid, clientIp, authnToken)`, rva 0x100590):
Body XML (format at 0x11E220):
```
<Request>\r\n<AuthnToken>%s</AuthnToken>\r\n<AppId>%s</AppId>\r\n<Persistent>0</Persistent>\r\n</Request>\r\n
```
Full frame (format at 0x11E310, `f:` field at 0x11E310+: `f:%s:%d;appid=%s;appsecret=%s`):
```
POST /Auth/LoginToken STS/1.0\r\n
f:<clientIp>:80;appid=<APPID>;appsecret=<APPSECRET>\r\n
s:<transactionId>\r\n
l:<bodyLen>\r\n
\r\n
<Request>…</Request>\r\n
```
Sequence: build body → `InsertTransaction(uuid, seq, "/Auth/LoginToken")` → build full frame → `LOG_A(9, "SendLoginToken :uuid(%s),s:(%d),clientIp(%s)")` → `SendData(frame, len)`.
If no WebGate client is enabled, or the transaction cannot be inserted, it returns false and the caller sends `S2C_LOGIN_RESULT(result=1000)`.

### 6.4 Transaction bookkeeping

`NpClientTemplate::InsertTransaction(ncUuid, u32& seq, const char* uri)` (rva 0x512F0):
```
lock m_transactionLock;
t = new npTransaction(/*tid=*/InterlockedIncrement(&s_seqNo), /*uri=*/"/Auth/LoginToken");   // 0x12C bytes
m_transactionMap.insert({t, uuid});  *seq = t->tid;
m_transactionManager->AttachTimeout(t);    // tracked for timeout
unlock; return true;
```
`RemoveTransaction(u32 seq, ncUuid& uuid, char* uri)` (rva 0x51410): find transaction with `tid == seq`; `DetachTimeout(t)`; copy out
`uuid` (map value) and `uri` (t+0x2C, 256 bytes); erase from map; unlock; return true.
`npTransaction : Timeout` (udts L20108, 0x12C): `u32 tid +0x28; char uri[256] +0x2C`.

### 6.5 NP login response → account login

```
WebGateClient::HandleResponse(int status, uint seq, char* body, int len)     // rva 0x100B00 (override)
    ncUuid uuid; char uri[256];
    if (!RemoveTransaction(seq, uuid, uri)) return;
    if (_stricmp(uri, "/Auth/LoginToken") != 0) return;
    if (status != 200) {                                  // 0xC8 = STATUS_OK
        TiXmlElement* err = xmlDoc.RootElement()->FirstChildElement("Error");
        if (err) err->Attribute("code", &resultCode);      // read <Error code="…"/>
    } else resultCode = 0;
    Recv_AUTH_LOGINTOKEN(seq, resultCode, uuid);

WebGateClient::Recv_AUTH_LOGINTOKEN(uint seq, int result, ncUuid uuid)        // rva 0x100940
    LoginReqSessionMng* m = LoginReqSessionMng::GetInstance();
    Session* s = m->FindAndLock(uuid);
    if (!s) { LOG(4, "Recv authenticated result from WebGate but session deleted uuid(%s)"); return; }
    m->Remove(uuid, 1); m->Unlock(uuid); s->Release();
    LOG(9, "Recv_AUTH_LOGINTOKEN :uuid(%s),s:(%d),result(%d)", hex, seq, result);
    AccountServer::AuthenticateUserResult(s, /*unused*/0, /*available*/0xFFFF, result, /*dbCharId*/0, /*externalId*/0);
```

Client side of the NP login (chat packet `C2S_NP_LOGIN`, type 0x4006; `ReadPacket_C2S_NP_LOGIN`, udts L11081):
```
Prerecv_C2S_NP_LOGIN(Session* s, const u8* buf)                    // rva 0xE4810
    pkt.Read(buf); uuid = ncUuid(pkt.gameServerId, pkt.gameUserId);
    s->clientType (u16 @+0x200) = pkt.clientType;                 // _ClientType: 0 INGAME, 1 EXGAME, 2 WEB (enums L758)
    if (s->clientType == 2 /*WEB*/) GateServer::GetInstance()->RegisterSessionInGate(uuid, s);
    PreprocessLogin<ReadPacket_C2S_NP_LOGIN>(s, uuid, s->gameName, pkt);
        // checks session handle, IsValidChatName(s->+0x30) → S2C_LOGIN_RESULT(…, code);
        // AccountServer::CheckDoubleLogin(name, uuid, clientType) → S2C_LOGIN_RESULT(…, 0x6A) if duplicate;
        // copies gameServerId/gameUserId/uuid/name/clientType into the Session; LOG(9,"PreprocessLogin Suceess : uuid(%s)")

Recv_C2S_NP_LOGIN(Session* s, int msgIndex, char* buf)             // rva 0xDAF30
    pkt.Read(buf); SendAuthenticationToWebGate(s, pkt.clientIp /*char* @+0x50*/, pkt.authnToken /*char* @+0x48*/);
        // SendAuthenticationToWebGate (rva 0xDADF0):
        //   if (!s || !token) return 0;
        //   if (!WebGateClient::SendLoginToken(s->uuid, clientIp, authnToken))
        //       Send_S2C_LOGIN_RESULT(s, s->[0x1F4], 1000);
        //   return 0;
```

`Recv_C2S_WEB_LOGOUT` (rva 0xD34A0): `LOG("Web logout")` via `LogC2SRecv`, then `GateServer::GetInstance()->RemoveSessionInGate(s)`.

### 6.6 TwoFish game-packet decrypter — **not** keyed by APPSECRET

`ChattingPacketParserHandler::InitTwoFish()` (rva 0xD3550) and `Decrypt(in, out)` (rva 0xD3510):

```
bool InitTwoFish()
    if (this->gameDecrypter /*+0x20*/) return false;                       // already initialised
    memset(this+0x30, 0, 0x18); memset(this+0x48, 0, 0x41);
    SIGNATURE_LOGIN_CONFIG cfg;
    if (!ChannelChattingServerConfigParser::GetInstance().GetSignatureLoginConfig(cfg)) {
        LOG(4, "Failed in loading the signatureLogin config."); return false;
    }
    strcpy_s(this+0x48, 0x41, cfg.key /*char[65] @+0*/);     // <-- TwoFish key material
    strcpy_s(this+0x30, 0x18, cfg.signature /*char[24] @+0x41*/);  // stored separately (signature login)
    if (strlen(this+0x48) < 0x20) return false;              // key must be ≥32 chars (config: 32-hex KEY)
    if (strlen(this+0x30) < 1 || strlen(this+0x30) > 0x17) return false;
    this->gameDecrypter = new TwoFishDecrypter();             // 0x1150-byte impl
    if (!this->gameDecrypter) return false;
    this->gameDecrypter->Init(this+0x48 /*key*/, 0x200 /*512*/ /*blockSize*/);
    this->+0x8C = …; if (this->+0x8C < 0x3C) return false;
    return true;

int Decrypt(u8* in, u8* out) { return this->gameDecrypter->blockDecrypt(in, out); }
```

`TwoFishDecrypter::Init(key, blockSize)` (rva 0xF8870): `makeKey(impl, DIR_ENCRYPT=0, /*keyLenBits=*/128, key)`;
`cipherInit(impl+0x1124, /*mode=*/1, /*IV=*/global at rva 0x175D10)`; stores `blockSize` at impl+0x114C.
`blockDecrypt(in, out)` (rva 0xF8810): `blockDecrypt(cipherInstance*, in, out, impl+0x114C /*=0x200 → 512 bytes*/)`.
`TwoFishEncrypter` (udts L4639) exists but has no methods in the PDB (unused in this build).

⇒ **The TwoFish key comes from `SIGNATURE_LOGIN.KEY`** (e.g. `0A1B2C3D4E5F6A7B8C9D0E1F3372011F` in the shipped config), truncated to a
128-bit key by `makeKey`; the NP `APPSECRET` is only embedded in the login-token HTTP header. If your notes expected APPSECRET here, that is a
misreading — the disassembly is unambiguous. The module also stores `SIGNATURE_LOGIN.SIGNATURE` in the handler at +0x30 for the separate
signature-login check.

---

## 7. ChatTicket — spam-reporting HTTP client subsystem

This subsystem posts spam/chat-log "tickets" to an external JSON REST service via WinHTTP.
It is driven by `ChattingPacketParserHandler` static fields and a dedicated worker thread.

### 7.1 Config (`USER_SPAM_REPORTING_CONFIG`, udts L13131, 0xD8)

```c
struct USER_SPAM_REPORTING_CONFIG {          // +0   size 0xD8
    bool  isEnable;            // +0x000  XML <USER_SPAM_REPORTING ENABLE="…">
    char  serverAddress[64];   // +0x001  IP="…"
    int   port;                // +0x044  PORT="…"
    char  gameType[64];        // +0x048  GAME_TYPE="…"
    char  location[64];        // +0x088  LOCATION="…"
    int   registrarType;       // +0x0C8  REGISTRAR_TYPE="…"
    int   sendLogCount;        // +0x0CC  SEND_LOG_COUNT="…"
    int   workerThreadCount;   // +0x0D0  WORK_THREAD_COUNT="…"
    bool  isEnableQueueMemoryLog; // +0xD4  QUEUE_LOG_ENABLE="…"
};
```

`GetUserSpamReportingConfig` (rva 0xEFB40, keys recovered from `TiXmlElement::Attribute` calls):
root child element `USER_SPAM_REPORTING`, attributes
`ENABLE`, `IP`, `PORT`, `GAME_TYPE`, `LOCATION`, `REGISTRAR_TYPE`, `SEND_LOG_COUNT`,
`WORK_THREAD_COUNT`, `QUEUE_LOG_ENABLE` (booleans via `CheckBooleanString`).
*(The shipped `ChannelChattingServer.xml` contains no `USER_SPAM_REPORTING` element — the feature is disabled by default.)*

`ChattingPacketParserHandler::GetUserSpamReportingConfig()` (rva 0xDD7E0) copies the struct into handler statics:

| Static field | Source | Notes |
|---|---|---|
| `s_userSpamReportingEnable` | `isEnable` | |
| `s_spamLogSendCount` | `sendLogCount` (+0xCC) | |
| `s_spamRegistrarType` | `registrarType` (+0xC8) | |
| `s_spamReportServerPort` | `port` (+0x44) | |
| `s_spamWorkerThreadCount` | `workerThreadCount` (+0xD0) | clamped: `if (<=0) 2` |
| `s_spamReportServerAddress` | `mbstowcs(serverAddress)` | wide |
| `s_spamReportGameType` | `mbstowcs(gameType)` | wide |
| `s_spamReportLocation` | `mbstowcs(location)` | wide |
| `s_spamQueueMemoryLogEnable` | `isEnableQueueMemoryLog` | if set → `ChatTicketRequestQueue::m_QueueMemoryDebugEnable = 1` |

If enabled: `UserSpamClientInit(workerCount)` → `UserSpamClientStart(serverAddress, port, 3000 /*0xBB8*/, false)`;
logs `"[SPAM] Report Client Start"` / `"[SPAM] Report Client Error : address is null or empty"` and starts/stops the manager.
All config values are printed to the log at level 8 under `"-- Spam Report configurations --"`.

### 7.2 `ChatTicketRequestMsg` (udts L13313, 0x268)

```c
struct ChatTicketRequestMsg {            // size 0x268
    wstring reqUrl;              +0x000;  uint32 reqId;              +0x028;
    wstring game;                +0x030;  wstring location;          +0x058;
    u64     registrarType;       +0x080;  wstring reporterName;      +0x088;
    wstring reporterIp;          +0x0B0;  wstring spammerName;       +0x0D8;
    wstring spammerIp;           +0x100;  wstring reason;            +0x128;
    wstring memo;                +0x150;  u32     reporterServerId;  +0x178;
    wstring reporterAccountId;   +0x180;  u32     spammerServerId;   +0x1A8;
    wstring spammerAccountId;    +0x1B0;  u32     logCount;          +0x1D8;
    u64     ticketId;            +0x1E0;  wstring characterName;     +0x1E8;
    wstring ip;                  +0x210;  wstring chatLog;           +0x238;
    MessageType messageType;     +0x260;  // enum, 4 bytes
};
enum MessageType {                       // enums L878
    SPAM_MESSAGE_TYPE_INVALID         = 0,
    SPAM_MESSAGE_TYPE_TICKET_REQUEST  = 1,
    SPAM_MESSAGE_TYPE_LOG             = 2,
    SPAM_MESSAGE_TYPE_POST            = 3,
    SPAM_MESSAGE_TYPE_PAPERING        = 4,
    SPAM_MESSAGE_TYPE_FRIEND          = 5,
    SPAM_MESSAGE_TYPE_CUSTOM          = 6,
    SPAM_MESSAGE_TYPE_MAX             = 7,
};
```

`SetMsg(name, chat, logCount, msgType)` (rva 0xE7220): assigns `game`(+0x30) = arg1, `location`(+0x58) = arg2,
`logCount`(+0x80 as u64) = arg3, `messageType`(+0x260) = arg4.
`GetNameFromCharName(const wstring&)` (rva 0xE70A0): `if empty return L""; p = s.rfind(L"@"); return s.substr(0, p);`
— strips the `"@<serverId>.<gameId>"` account suffix from a character name.

### 7.3 URL construction (all built as wide strings)

`AddParam(wstring& url, const wchar_t* key, u64 value, bool addAmp)` (rva 0xE7A20):
```c
if (value == 0) return false;                 // numeric overload rejects 0
if (!url.empty() && addAmp) url += L"&";      // separator for non-first params
url += key; url += L"="; url += std::to_wstring(value);
return true;
```
`AddParam(wstring& url, const wchar_t* key, wstring& value, bool addAmp)` (rva 0xE7B30):
```c
if (url.empty()) return false;
if (value.empty()) return false;
if (!url.empty() && addAmp) url += L"&";
url += key; url += L"=";
// percent-encode: WideCharToMultiByte(CP_ACP, value) -> urlencode() -> MultiByteToWideChar
url += utf16(urlencode(ansi(value)));
return true;
```
`urlencode(const string&)` (rva 0xE7760): unreserved set = `[0-9][A-Z][a-z]` plus `-`, `_`, `.`, `~`;
everything else → `'%'` + lowercase hex from table `"0123456789abcdef"` at 0x13D430.

`GetSendLogUrl()` (rva 0xE7D60) — message type `LOG`:
```
/chat/<game>/<location>/tickets/<ticketId>/chat_logs?character_name=<GetNameFromCharName(characterName)>&ip=<ip>&chat_log=<chatLog>
```
(all three values url-encoded; `ticketId` from +0x1E0 via `to_wstring`; `characterName` +0x1E8, `ip` +0x210, `chatLog` +0x238).

`GetTicketRequestUrl()` (rva 0xE83A0) — message type `TICKET_REQUEST`:
```
/chat/<game>/<location>/tickets?request_id=<reqId>&registrar_type=<registrarType>&issuer_character_name=<reporterName>&issuer_ip=<reporterIp>&spammer_character_name=<spammerName>&spammer_ip=<spammerIp>&ticket_description=<reason>&ticket_memo=<memo>
```
`GetPaperingRequestUrl()` (rva 0xE7FF0) — message type `PAPERING`, identical query but path `/chat/<game>/<location>/tickets/mass_accuse?…`.
`GetReqUrl()` (rva 0xE8750) dispatches on `messageType`: 1→GetTicketRequestUrl, 2→GetSendLogUrl, 4→GetPaperingRequestUrl, else nullptr.

### 7.4 `ChatTicketHttpClient` — WinHTTP wrapper

Layout: holds `HINTERNET` session/connect/request handles, host (wstring), port, timeouts, last status code, response buffer.

Constructor (rva 0xE88B0) `ChatTicketHttpClient(host, port, ???, timeout)`; `InitHttpClient` (rva 0xE93E0) → `OpenHttpClient`;
`OpenHttpClient(timeout)` (rva 0xE8B90) calls `InternetOpenW(L"ChannelChattingHttClient",…)`, then three
`InternetSetOptionW` calls for `INTERNET_OPTION_CONNECT_TIMEOUT`, `INTERNET_OPTION_SEND_TIMEOUT`,
`INTERNET_OPTION_RECEIVE_TIMEOUT`, then `InternetConnectW(host, port, …)`. Every failure logs
`"ChatTicketHttpClient::OpenHttpClient" / "%s() fail <op>(error:%ld)"`.
`CloseHttpClient` (rva 0xE8800) closes handles; destructor (rva 0xE8880) calls it.

`SendPostSyncRequest(timeout, wchar_t* url, char* out, u32 outLen)` (rva 0xE8EA0):
```
validate hostname/url (logs "hostname is null"/"invalid hostname length"/"request url is null"/"invalid request url");
if (!InitHttpClient()) log "error http client initialize";
HttpOpenRequestW(..., L"POST", url, ...);              // method "POST" (string at 0x11F3?? region)
HttpAddRequestHeadersW(L"Content-Type: application/x-www-form-urlencoded;charset=UTF-8");
HttpSendRequestW(...);                                 // handles ERROR_IO_PENDING ("asyncmode …")
GetHttpHeaderStatusCode();                             // logs "Http Status Code:%d"
ReadAndCheckResponse();                                // InternetReadFile into buffer
strcpy/strncpy into caller's out buffer; log "fail Http Response Read(error:%ld)"
```
`GetErrorCodeToString(int)` (rva 0xE9420) maps Win32/WinHTTP errors to wide strings:
`"Out of handles"`, `"Timeout"`, `"Internal Error"`, `"Invalid URL"`, `"Invalid Server Name or Address"`,
`"Protocol Not Found"`, `"Invalid Operation"`, `"Operation Canceled"`, `"Not Proxy Request"`, `"No Direct Access"`,
`"Request Pending"`, `"Incorrect Format"`, `"Cannot connect"`, `"Connection Aborted"`, `"Connection Reset"`,
`"HTTP Header Not Found"`, `"Invalid HTTP Server Response"`, `"Invalid HTTP Header"`, `"Invalid Query Request"`,
`"Redirect Failed"`, `"Unknown"`.

`ParseResponse(const char* json)` (rva 0xEA160): `Json::Reader::parse` → `Json::Value`; on failure logs
`"failed Parsing Json(%S)"` and returns null. `GetValue(root, key)` (rva 0xE97C0):
returns `root.isMember(key) ? root.get(key, null) : null`. `GetRequestId` (rva 0xE9AA0) reads `"request_id"` via
`asLargestUInt`; `GetTicketId` (rva 0xE9E00) reads `"ticket_id"` via `asUInt64`.
⇒ JSON response format: `{"request_id": <u64>, "ticket_id": <u64>}` (both optional/null-tolerant).

### 7.5 `ChatTicketClient` / queue / manager

`ChatTicketRequestQueue` (uses `std::deque<ChatTicketRequestMsg*>` with a critical section):
`Push(msg&)` 0xE6EC0 (copies via `new ChatTicketRequestMsg(msg)`), `Front()` 0xE6B00, `Pop()` 0xE6BA0 (frees front),
`Size()` 0xE6A70, `Clear()` 0xE6D40, ctor 0xE6B50, dtor 0xE7050. Static `m_QueueMemoryDebugEnable` (see §7.1).

`ChatTicketClient(id, host, port, timeout)` (rva 0xEA710) owns a `ChatTicketRequestQueue`, stop event, thread handles,
client id. `Start()` 0xEC1D0 spawns `ThreadFunc` (0xEC190) → `ThreadFunction()` (0xEbea0).
`ThreadFunction()` loop:
```
LOG(?, "[%d] SPAM API Information(Host:%s, Port:%d)"); LOG("SPAM Thread Start succeeded");
while (!IsStopEventSignaled(...)) {
    LOG("SPAM Thread working : [0x%08x] queue size : %d, processed : %ld");
    msg = queue.Front(); queue.Pop();
    if (!msg) continue;
    if (msg->messageType >= SPAM_MESSAGE_TYPE_MAX) { LOG("SPAM Invalid message type(type:%d)"); continue; }
    if (SendRequest(msg) != 0) LOG("[%d] SendRequest Fail [reqId:0x%X, type:%d]");
}
LOG("SPAM Thread End");
```
`SendRequest(msg)` (rva 0xEBD90) switches on `messageType`:
1→`SendTicketRequest`, 2→`SendLogRequest`, 3→`SendPostRequest`, 4→`SendPaperingRequest`,
5→`SendFriendSpamRequest`, 6→`SendCustomSpamRequest` (all rva 0xEA840–0xEB6E0).

Each `Send*Request` follows the same pattern (differences in log messages only):
```
url = msg->GetReqUrl();   // wide
ChatTicketHttpClient http(url, ???); http.InitHttpClient();
LOG("[%d] SPAM_MESSAGE_TYPE_XXX[reqId:0x%X]", clientId, msg->reqId);
res = http.SendPostSyncRequest(timeout, url, responseBuf, sizeof(responseBuf));
if (res) LOG("[%d] SPAM XXX REQ SUCCESS");
else     LOG("[%d] SPAM XXX REQ FAIL(reqId:0x%X, result:%d, %s)");
```
`SendTicketRequest` (rva 0xEB6E0) additionally parses the JSON response:
```
if success:
    Json::Value root = http.ParseResponse(responseBuf);
    if (root is null) LOG("[%d] ERROR JSON Parse");
    else {
        u32 reqId  = http.GetRequestId(root, "request_id"); LOG("[%d] SPAM REQUEST_ID:%ld");
        u64 ticket = http.GetTicketId(root, "ticket_id");   LOG("[%d] SPAM TICKET_ID :%ld");
        User* u = UserCache::GetInstance()->FindAndLock(msg->spammerName);
        if (u) { u->ticketId = ticket; /*+???*/ LOG("[%d] SPAM SET TICKET:%ld, SPAM_USER:%s"); UserCache::Unlock(uuid); }
        else   LOG("[%d] fail SPAM SET TICKET:%ld, not found SpamUser:%s");
    }
```
⇒ the external service assigns a `ticket_id` that is stored back on the spammer's cached `User` object.
`SendLogRequest` logs `"SPAM LOG REQ SendUrl(reqid:%ld) : %s"` and on failure
`"Log Request Fail : %s:%d, result[%d] spammer[%s], msg[%s]"`.

`ChatTicketClientManager(clientCount)` (rva 0xFFE80): `Initialize(host, port, timeout, bool)` (rva 0x100170)
creates `clientCount` `ChatTicketClient`s via `new`, stores in `std::deque<char*>` (thread handles), starts each;
`Push(msg&)` (rva 0xFFEE0) round-robins to a client via `Push`; `Stop()` (rva 0x1000B0) signals all clients to stop.

### 7.6 Entry point — `SendUserSpamReport` (rva 0xDB620)

```c
bool ChattingPacketParserHandler::SendUserSpamReport(Session* session, User* user, wchar_t* text) {
    if (!user)    { LOG(9, "user argument is null"); return false; }
    if (!session) { LOG(9, "session argument is null"); return false; }
    if (!text)    { LOG(9, "text argument is null"); return false; }
    if (!this->spamLogCountMap /*+0x18*/) { LOG(9, "spammer request manager is null"); return false; }
    // iterate map<pair<…>,u64> at user->+0x250: purge entries whose key (first/second) is null
    for (auto it = user->map250.begin(); it != user->map250.end(); ) {
        if (!it->first)  { erase(it++); continue; }
        if (!it->second) { erase(it++); continue; }
        ChatTicketRequestMsg msg(s_spamReportGameType, s_spamReportLocation, /*logCount=*/2,
                                 SPAM_MESSAGE_TYPE_LOG, /*reqId=*/it->second);
        msg.game     = session->name /*session+0x10*/; // assigned to +0x30
        // reporter IP: mbstowcs(session handle -> GateSession uuid string) into msg.ip (+0x210)?? -- see note
        msg.chatLog  = text /*+0x238*/;
        // decrement remaining count stored in the map node (it->second), erase if it reaches 0
        it->second -= 1;
        s_spamManager->Push(msg);      // handler+0x18
        LOG(9, "SendSpamChatLog(chatName:%s, chatText:%s, remain count:%d)", ...);
        if (it->second == 0) { LOG(9, "Delete user spam log count(...)"); erase(it); }
        else ++it;
    }
    return true;
}
```
Note: the reporter/spammer name/IP fields are populated from the `User`/`Session` objects
(`Session::GetSession()` → `std::map<wstring,ncUuid>` lookup for the client IP string converted with `mbstowcs`).
Because the exact `User` field offsets are shared with the chat-name handling in part 1, I flag the
`msg.reporterName/(+0x88)` and `msg.ip (+0x210)` assignments as **inferred** from the call sites; the
`ChatTicketRequestMsg` field layout itself and the `mbstowcs` call are verified.

Caveat: ICF folding makes some `std::string`/iterator helper names in this function unreliable; the
control flow, log strings, `ChatTicketRequestMsg` constructor arguments and map decrement are verified from rva 0xDB620.

---

## 8. UIC / TSS SDK integration (`UicClient`, `UicTransaction`, `UicReqRoomCreate`)

This is Tencent's **TSS SDK** ("UIC" = user/room-check interface). It is disabled by default
(`<TENCENT_EXTENTION ENABLE="false"/>` in the shipped XML), so all of this code is dormant unless enabled.

### 8.1 Config: `TENCENT_EXTENTION_CONFIG` (udts L12776, 0x25C)

```c
struct TENCENT_EXTENTION_CONFIG {        // size 0x25C
    bool isEnable;            // +0x000  XML <TENCENT_EXTENTION ENABLE="…">
    char msgPrefixDelimiter;  // +0x001  MESSAGE_PREFIX_DELIMITER
    TLOG_SERVER_CONFIG tLogServer; // +0x004  (size 0x14C, see below)
    bool isCheckRoomCreate;   // +0x150  child <TLOG_ROOM_CREATE_CHECK ENABLE="…">
    int  messageCodePage;     // +0x154  MESSAGE_CODE_PAGE
    char sdkVersion[260];     // +0x158  TENCENT_SDK_VERSION (default "2.0.0.800")
};
struct TLOG_SERVER_CONFIG {              // udts L12768, size 0x14C
    bool isEnable;           // +0x000  <TLOG ENABLE>
    bool isNetworkMode;      // +0x001  TLOG_IS_NETWORK_MODE
    char configFile[260];    // +0x002  TLOG_CONFIG_FILE
    char categoryName[64];   // +0x106  TLOG_CATEGORY_NAME
    int  threadCount;        // +0x148  TLOG_THREAD_COUNT
};
```
`GetTencentExtConfig` (rva 0xEF770) reads those XML attributes; note the XML node is
spelled `TENCENT_EXTENTION` (sic) and contains nested `<TLOG …/>` and `<TLOG_ROOM_CREATE_CHECK …/>` children.
`ChattingPacketParserHandler::GetTencentExtConfig()` (rva 0xD2D50) copies the four handler statics:
`s_tencentExtEnable`, `s_tencentRoomCheck`, `s_tencentMessageCodePage`, `s_tencentSdkVersion`
(accessors at rva 0x7E00 / 0x4E7B0 / 0x4E7C0 / 0x4E7D0; the latter three are trivial getters of those statics).

### 8.2 SDK load / init (`UicClient::Init`, rva 0xC0260)

`UicClient` (singleton `GetInstance` rva 0x28880) fields inferred from rva 0xC0260:
`+0x28` sdk handle A, `+0x30` sdk handle B, `+0x38` UIC bus-interface function table, `+0x40` sdk-version int.

```
version = GetTencentSdkVersion(); codePage = GetTencentMessageCodePage();
if (!version || wcscmp(version, L"2.0.0.800") == 0) {
    this->sdkVersionInt = 2;                       // "bundled"/older SDK
    h = tss_load_sdk("./TencentExt/win64/release");          // +0x28
    if (!h) { LOG(4,"load tencent sdk(v%d) failed!"); return false; }
    LOG(5,"load tencent sdk(v%d) OK!");
    // call h->vtable[0](initStruct, 1, "./TencentExt/tss_sdk_plugin_uic_config.xml", …)
    //   initStruct starts with u32 6; result != 0 → LOG(4,"tencent sdk(v%d) init failed : error(%d)")
} else {
    this->sdkVersionInt = 3;                       // plugin SDK
    h = tss_sdk_load(".\\TencentExt\\tss_sdk_conf.xml", "./TencentExt/win64");  // +0x30
    if (!h) { LOG(4,"load tencent sdk(v%d) failed!"); return false; }
    LOG(5,"load tencent sdk(v%d) OK!");
    this->uicInterf = tss_sdk_get_busi_interf("tss_sdk_get_uic_interf_ext",
                                              &UicClient::on_chat_judge_result); // +0x38
    if (!this->uicInterf) { LOG(4,"get uic interface failed"); return false; }
}
LOG(5,"tencent sdk(v%d) init OK!"); return true;
```
`CreateClient()` (rva 0xC05C0): `new UicClient` → `Init()` → `CreateEvent` → `_beginthreadex(CallProc)`;
failure logs `"Faild to new UicClient()"`, `"Faild to init UicClient()"`, `"…Faiiled to CreateEvent"`,
`"…Faiiled to _beginthreadex for UicClient CallProc Thread."`. `DeleteClient()` rva 0xBDED0,
`Deinit()` rva 0xBDB70, `CallProc` rva 0xBD2E0 (the SDK's pump loop thread).

### 8.3 Transaction bookkeeping (`UicTransaction`, singleton)

`UicTransaction` (GetInstance rva 0x4E8A0) holds `std::map<u32, ChannelChattingArgs*> m_transactions`
and a `u32` id counter. `CreateTransactionId()` (rva 0x4EC30, 0x20 bytes) — a tiny ICF-folded atomic increment,
so the transaction id is a monotonically increasing `u32`.

`ChannelChattingArgs` (udts L24147, 0x20):
```c
struct ChannelChattingArgs {
    int    m_gameId;      // +0x00
    u32    m_channelId;   // +0x04
    ncUuid m_uuid;        // +0x08 (16 bytes)
    wchar_t* m_msgHeader; // +0x18
};
```
`AddTransaction(gameId, channelId, uuid, wchar_t* msgHeader)` (rva 0x100F20):
`new ChannelChattingArgs(...)`, `id = CreateTransactionId()`, `map.insert({id,args})`;
on failure logs `"Faild to new ChannelChattingArgs : channelId(%u),uuid(%s)"` or
`"UicTransaction insert fail :tid(%u),channelId(%u),uuid(%s)"` (uuid via `ncUuid::GetHexString`).
`GetChannelChattingArgs(id)` rva 0x100D70 (returns nullptr if absent, plus a `found` flag via iterator),
`DeleteTransaction(id)` rva 0x100E40 (erases map entry and deletes the `ChannelChattingArgs`).

### 8.4 `UicReqRoomCreate` — room-create request blob (udts L21097, 0xE8)

```c
class UicReqRoomCreate {
    /* vftable @0 */ int  static MAX_CREATE_DATA_LENGTH;
    Session* m_session;        // +0x008
    int      m_type;           // +0x010
    u16      m_clientType;     // +0x014
    u32      m_msgIndex;       // +0x018
    u64      m_gameServerId;   // +0x020
    u64      m_gameUserId;     // +0x028
    wchar_t  m_channelName[65];// +0x030  (0x41 wchar)
    u8       m_isPublic;       // +0x0B2
    u8       m_isVoice;        // +0x0B3
    u8       m_isGuild;        // +0x0B4
    u32      m_race;           // +0x0B8
    wchar_t  m_password[17];   // +0x0BC  (0x11 wchar)
    u16      m_maxMember;      // +0x0DE
    bool     m_isParsed;       // +0x0E0
};
```
`Init()` (rva 0xBD080) zeroes all fields. Constructor `(Session*, type, clientType, msgIndex, gameServerId,
gameUserId, wchar* channelName, isPublic, isVoice, isGuild, race, wchar* password, maxMember)` rva 0xBD180.

**Wire format** — tab-separated, produced by `CopyToBuffer(wchar_t* out, u64 len)` (rva 0xBD710) with
`swprintf_s(L" %d\t" / L" %s\t", …)` per field; logged as `"UicCreateRoomData: data strigify[%s]"`:
```
" %d\t" m_type
" %d\t" m_clientType
" %d\t" m_msgIndex
" %d\t" m_gameServerId
" %d\t" m_gameUserId
" %s\t" m_channelName
" %d\t" m_isPublic
" %d\t" m_isVoice
" %d\t" m_isGuild
" %d\t" m_race
" %s\t" m_password     // substituted with L" " (single space) when empty
" %d\t" m_maxMember
```
`ParseMessage(wchar_t* msg)` (rva 0xBD460) is the inverse: `wcstok(msg, L"\t")` in a loop with an index
switch (jump table at rva 0xBD680, 12 cases) → `_wtoi` for numeric fields, `wcscpy` for `m_channelName` +
`m_password`. Case 10 (password) checks `wcscmp(m_password, L" ")` and clears it if equal (the empty-password
placeholder). If fewer than 12 tokens arrive, `Init()` is called and false is returned; otherwise
`m_isParsed = true`, returns true.

### 8.5 SDK callbacks — `on_chat_judge_result` / `uic_callback_proc` / `Notify*`

`on_chat_judge_result(const TssSdkUicChatJudgeResultInfo*)` (rva 0xBED90, 661 instructions) and
`uic_callback_proc(void*)` (rva 0xBE610, 505 instr) are the two SDK callback variants (v3 and v2 SDKs).
Both implement the same state machine:

```
tid = result->transactionId;
args = UicTransaction::GetInstance()->GetChannelChattingArgs(tid);
if (!args) { LOG(?, "Failed to GetChannelChattingArgs :tid(%u)"); return; }
uuidStr = args->uuid.GetHexString();
if (GetTencentRoomCheck()) {
    // ROOM-CREATE MODE: result encodes uic result, parse the echoed create blob
    req = UicReqRoomCreate(result->text /*wide*/);          // ctor from wchar_t* → ParseMessage
    if (req.m_isParsed) {
        switch (result code / wcscmp(req.password,...)) {
            success → AccountServer::Send_S2C_CREATE_AND_JOIN_CHANNEL_RESULT(uuid, …, result, …)
                    or Send_S2C_CREATE_CHANNEL_RESULT(uuid, …, result, …);
            failure → same two senders with error code;
        }
        // If the channel already exists and the requester is the owner:
        ScopeSession s; SessionMng::FindFromUuid(uuid, s);
        ControlClient::DO_UIC_CREATE_CHANNEL(req);          // → CREATE_CHANNEL / JoinExistChannel
    }
    UicTransaction::DeleteTransaction(tid); return;
}
// NORMAL CHAT MODE:
switch (result code) {
  MSG_EVIL_FLAG (1):
    wcscpy_s(msgBuf, result->text);                         // 32768-wchar buffer
    LOG("Evil Message : gameId(%u),channelId(%u),uuid(%s),text(%s)");
    AccountServer::Send_S2C_CHANNEL_CHATTING_FAILED(uuid, channelId, code, text);
    break;
  network error:
    LOG("Uic Server Network Error : gameId(%u),channelId(%u),uuid(%s),text(%s)");
    AccountServer::Send_S2C_CHANNEL_CHATTING_FAILED(...); break;
  default:
    LOG("uic_callback_proc : gameId(%u),channelId(%u),uuid(%s),text(%s),result(%d)");
    UicClient::ChannelChatting(gameId, channelId, uuid, code, text);  // deliver the approved message
    break;
}
UicTransaction::DeleteTransaction(tid);
```
`TssSdkProcResult` enum (enums L973): `{TSS_SDK_PROC_OK=0, TSS_SDK_PROC_INVALID_ARG=1,
TSS_SDK_PROC_INTERNAL_ERR=2, TSS_SDK_PROC_FAIL=3}`. MSG flags (enums L1077):
`MSG_NORMAL_FLAG=0, MSG_EVIL_FLAG=1, MSG_DIRTY_FLAG=2`; and (enums L1260)
`EMSG_NORMAL_FLAG=0, EMSG_EVIL_FLAG=1, EMSG_NOT_OPERATE_FLAG=3`.

`UicClient::ChannelChatting(gameId, channelId, uuid, code, text)` (rva 0xBDFC0):
```
Channel* c = ChannelMng::GetInstance()->FindAndLock(channelId);
if (!c) { LOG("ChannelChatting fail, Invalid channel :channelId(%u)"); return; }
ChannelMng::IncrementChatting();
c->GetMembers(&vec);
ChatGuard::Add(u32 /*gameId*/);
ChannelMng::Unlock(channelId);
AccountServer::BroadcastChannelChatting(gameId, vec, uuid, code, text);
```

`Notify(gameId, channelId, uuid, wchar* text, wchar* header)` (rva 0xBDBE0),
`NotifyExtName(...)` (rva 0xBF790), `NotifyExtChat(gameId, channelId, uuid, u64, u32,
const wchar* text, const char* ip, wchar*, wchar*)` (rva 0xBE100) are the three outbound SDK entry points:
each calls `UicTransaction::AddTransaction(gameId, channelId, uuid, msgHeader)` to obtain a `tid`, then
converts text to the configured `messageCodePage` (`GetTencentMessageCodePage`), obtains the reporter QQ id
via `QqManager::GetInstance()->GetQqid(uuid)`, and (for `NotifyExtChat`) converts the client IP with
`GetIPToInteger_NetworkOrder(const char*)` (rva 0xBD030, `inet_addr`-like network-order u32). They then
invoke the SDK's UIC interface function (vtable call), deleting the transaction on failure and logging:
```
"tencent sdk notify failed : channelId(%u),uuid(%s),error(%d)"
"tencent sdk notify success : uuid(%s),channelId(%u),text(%s)"
"tencent sdk NotifyExtChat failed : channelId(%u),uuid(%s),error(%d)"
"tencent sdk NotifyExtName failed : channelId(%u),uuid(%s),error(%d)"
```
`NotifyExtChat` also evaluates `MSG_NORMAL_FLAG`/`MSG_EVIL_FLAG`/`MSG_DIRTY_FLAG`, logging
`"%s() : TSS SDK Result(%d) msgFlag(%d) msgLen(%d) msg(%S)"` before dispatching.

### 8.6 Entry from chat packets — `ProcessUICCreateChannel` (rva 0xE4D50)

```c
int ChattingPacketParserHandler::ProcessUICCreateChannel(UicReqRoomCreate* req) {
    if (wcslen(req->m_channelName) == 0)
        return Send_S2C_CREATE_CHANNEL_RESULT(session, /*code=*/…, …);
    // build Array<> of initial members from req->gameServerId/gameUserId (ncUuid)
    Send_S2C_CREATE_AND_JOIN_CHANNEL_RESULT(session, …, req->channelName, …, ncUuid, Array&);
    UicClient* uic = UicClient::GetInstance();
    int n = req->CopyToBuffer(buf, sizeof(buf));     // tab-delimited blob from §8.4
    if (UicClient::GetTssSdkVersion() >= 3)
        uic->NotifyExtName(gameId, channelId, uuid, buf, /*header*/…);
    else
        uic->Notify(gameId, channelId, uuid, buf, /*header*/…);
    // failure path sends S2C_CREATE_CHANNEL_RESULT with error code
}
```
`ControlClient::DO_UIC_CREATE_CHANNEL(UicReqRoomCreate&)` (rva 0x1064D0) is the actual room-creation
bridge (used by the SDK callback above): logs `"DO_UIC_CREATE_CHANNEL : session(%p), uuid(%s)"`,
`ChannelMng::FindAndLock(channelName)`, then either `CREATE_CHANNEL(uuid, name, isPublic, isVoice,
password, maxMember, race, …, clientType)` or `JoinExistChannel(uuid, name, password, …)` if the
channel exists and the requester is its owner, and sends `S2C_CREATE_CHANNEL_RESULT` on failure.

### 8.7 `QqManager` (singleton; already introduced in §4)

`QqManager` (GetInstance rva 0x80A0, ctor 0x8050, dtor 0x4E7E0) maintains `map<ncUuid,u32> m_qqid`.
Methods: `InsertQqid(uuid, qqid)` rva 0x101750, `GetQqid(uuid)` rva 0x101350 (returns 0 if absent),
`GetQqid(uuid, u32* out)` rva 0x101400 (bool), `CheckQqid(uuid, qqid)` rva 0x1014B0,
`DeleteQqid(uuid)` rva 0x101610. This QQ id is what `UicClient::Notify*` passes to the TSS SDK for chat
filtering (per-user identity).

---

## 9. Relay / voice-chat subsystem (`RelayClientAgent`, `RelayClientImpl` / `IRelayClient`)

This module bridges the game's voice-chat rooms to an external **relay server** over a second TCP connection.
It owns two arrays of agents: `s_p2pAgent` (transportType 1 = P2P) and `s_relayAgent` (transportType 2 = relay),
both `std::vector<RelayClientAgent*>` (the ICF-folded symbols in the PDB mislabel these as `WebGateClient*`).

### 9.1 Config (`RelayClientConfig`, udts L16838, 0x4C; `RelayClientAgent::LoadConfig`, rva 0xC2110)

```c
struct RelayClientConfig {              // size 0x4C
    char  rendezvousServerAddr[17]; // +0x00   XML RENDEZVOUS_SVR_ADDR
    int   rendezvousServerPort;     // +0x14   RENDEZVOUS_SVR_PORT
    char  relayServerAddr[17];      // +0x18   XML RELAY_SVR_ADDR
    int   relayServerPort;          // +0x2C   RELAY_SVR_PORT
    char  adminServerAddr[17];      // +0x30   XML ADMIN_SVR_ADDR
    int   adminServerPort;          // +0x44   ADMIN_SVR_PORT
    int   transportType;            // +0x48   TRANSPORT_TYPE ("RELAY" → relay mode, else P2P)
};
```
`LoadConfig(wchar_t* file)` reads a **separate XML file** (passed by the caller) with two root sections:
* `RELAY_SERVER_INFO` (one or more siblings): attributes `TRANSPORT_TYPE`, `RENDEZVOUS_SVR_ADDR`,
  `RENDEZVOUS_SVR_PORT`, `RELAY_SVR_ADDR`, `RELAY_SVR_PORT`, `ADMIN_SVR_ADDR`, `ADMIN_SVR_PORT`
  → one `RelayClientConfig` per element pushed into `m_configs`.
* `RELAY_SERVER`: `CONNECT_TIMEOUT`, `RESPONSE_TIMEOUT`.

It uses `FileUtil::LoadFileToBuffer` + `TiXmlDocument` (the same TinyXML pattern as the main config parser).
`Init()` (rva 0xC4890): `IoThreadPool::CreateTcpClient("0.0.0.0", 0, …, this)` → `TcpNode`,
`PacketPool::Create`, `new JobMng`, `new RoomMng`; failure logs
`"Failed to create tcpClient."`, `"Failed to create packetpool."`, `"Failed to new JobMng()."`, `"Failed to new RoomMng()."`.
`ConnectRelayServer()` (rva 0xC3FB0): `CreateEvent`, `TcpNode::CreateFreeTcpSession(n)`,
`TcpNode::ConnectTcpSession(addr, port, this)` per config; `ConnectTcpSessionHandler` (rva 0xC2740)
logs `"RelayServer[%d] connected."` / `"RelayServer[%d] connect fail."` and on success
`IRelayClient::Release(old); IRelayClient::Alloc(&client, this)` to bind a fresh protocol client.
`StopService` rva 0xC41B0 / `Deinit` rva 0xC31D0 / `DeleteRelayClients` rva 0xC4360 tear down both arrays.

### 9.2 Relay admin (RA) wire protocol — `RelayClientImpl` (`IRelayClient`)

`IRelayClient::Alloc(IRelayClient**, RelayClientListener*)` rva 0x52A60, `Release` rva 0x52B00,
`~IRelayClient` rva 0x52B90. Layout (udts L15832 region): `IRelayClient` = `{ void* vftable @0;
RelayClientListener* m_pListener @+8; char* m_recvBuf @+0x18; int m_bufLen @+0x20; int m_bufCap @+0x24;
HandlerState<RelayClientImpl>* m_handlers @+0x28; … }`.

**Framing** — `RelayClientImpl::OnReceive(const char* data, u32 len)` (rva 0x53900):
```
append data to m_recvBuf (grow in 0x2000 chunks, hard cap 0x40000; over cap →
    OutputDebugStringW(L"Exceed MAX_RECVBUFF_SIZE"), return 0);
while (m_bufLen >= 3) {
    type = u8  m_recvBuf[0];
    size = u16 (m_recvBuf[1] | (m_recvBuf[2] << 8));    // full frame length, incl. 3-byte header
    if (size > m_bufLen) break;                          // wait for more bytes
    if (size > 0x803) return 0;                          // sanity cap (2051 bytes)
    if (!m_handlers->Handle(this, m_recvBuf)) return 0;  // dispatch by u8 type
    m_bufLen -= size; m_recvBuf += size;  // consume frame
}
memmove leftover to front; return len;
```
⇒ **RA frame = `[u8 type][u16 length][payload…]`** (length = whole frame size), with a 0x40000 reassembly
buffer and a 0x803-byte max frame.

**Outbound requests** (all built on the stack, then sent through `m_pListener->vtable[8]`/`[vtable+8]`
= the send callback):

| Function | rva | type byte | body fields |
|---|---|---|---|
| `SendARCreateRoomReq(roomId, ?, maxSpeaker, ?, vector<u32> userIds)` | 0x53570 | `1` | `u16 memberCount` then `u32 userId[]` (loop writes 4 bytes per id) |
| `SendARDestroyRoomReq(roomId, roomId2)` | 0x536E0 | `2` | `u32`, `u32` |
| `SendARRegisterUserReq(roomId, userId, authKey)` | 0x53770 | `3` | `u32`, `u32`, `u32` |
| `SendARKickUserReq(roomId, userId, ?)` | 0x53810 | `4` | `u32`, `u32`, `u32` |

All four write `[u8 type][u16 length]` first (length computed from end-minus-start) then the fields, and
call the listener's send vtable function with `(buffer, length)` — no encryption/transform on this link.

**Inbound responses** — `HandlerState<RelayClientImpl>` dispatches to `_HandleRA…Res(u8* buf, u16 len)`;
each deserializes fixed `u32` fields with `AVSerializationException` on short buffers:

* `_HandleRACreateRoomRes` (rva 0x52CA0): reads four `u32` (roomId, ?, result, ?), then a `u16` element count,
  then `count × SRoomUserInfo` (each 0x14 bytes = `u32 userId; u8 authKey[16]` — two qwords at +4/+0xC),
  then calls `HandleRACreateRoomRes(roomId, arg1, result, arg3, vector<SRoomUserInfo>&)` (rva 0x53A30),
  which converts `SRoomUserInfo` → `SessionUserInfo {u32 userId; u8 authKey[16]}` (udts L15832, 0x14)
  and fires the listener callback → `RelayClientAgent::OnRelayAdmRoomCreateRes` (rva 0xC6F10).
* `_HandleRARegisterUserRes` (rva 0x53000): reads five `u32`, then a 16-byte auth key, then calls
  `m_pListener->vtable[0x20/8]` = `OnRelayAdmRegisterUserRes` (rva 0xC5E30).
* `_HandleRAKickUserRes` (rva 0x533C0): four `u32` → `OnRelayAdmPeerKickRes` (rva 0xC5940, vtable +0x28).
* `_HandleRADestroyRoomRes` (0x52F10), `_HandleRAEnterUserRes` (0x531B0), `_HandleRALeaveUserRes`
  (0x53260), `_HandleRAEnterUserTimeout` (0x53310), `_HandleRARoomIsDestroyed` (0x53500) → the
  corresponding `OnRelayAdm…` callbacks at 0xC6A70 / 0xC1E50(peer enter) / 0xC1E30(peer leave) /
  0xC1E80(peer enter timeout) / 0xC4B00(room destroyed). `OnRelayAdmPing` rva 0xC1E70 (no-op 6-byte fn).

### 9.3 Room/job bookkeeping

```c
struct Job {                 // udts L14986, 0x30
    u32  m_jobId;       +0;  int m_msgIndex;    +4;
    ncUuid m_reqUser;   +8;  u32 m_channelId;   +0x18;
    int  m_reqType;     +0x1C; unsigned long m_reqTime; +0x20;
    int  m_transportType; +0x24; u32 m_maxSpeaker; +0x28; int m_muteType; +0x2C;
};
class JobMng {              // udts L15648, 0x50
    map<u32, Job> m_jobMap; +0; u32 m_jobIdSeq; +0x20; CRITICAL_SECTION +0x28;
    // ctor 0x3A7F0, GetJobId()?, Lock 0x2DC20, Unlock 0x3A860, Remove 0x3A880,
    // Find 0x3A8B0, CheckTimeout 0xC8B90, RemoveAll 0xC8EE0
};
struct MemberInfo {          // udts L15245, 0x20
    ncUuid userId; +0; u8* authKey; +0x10; int mute; +0x18;
};
struct SessionRoomConf {     // udts L15858, 0x30
    u32 usercount; +0; vector<u32> userids; +8; u32 maxUserCount; +0x28;
    unsigned long timeStamp; +0x2C;
};
struct ReqInfo {              // udts L21090, 0x20
    int msgId; +0; ncUuid userId; +8; u32 channelId; +0x18;
};
```
`RelayClientAgent::PushReq(relayId, ReqInfo)` (rva 0xC2550) stores a `std::queue<ReqInfo>*` per relay id
in `map<u64, queue<ReqInfo>*>` (logs `"Failed to new ReqList."` on alloc failure). `SendPacketHandler`
rva 0xC2700 simply releases the `Packet`. `GET_ROOM_INDEX(u32&,u32&,u32&)` rva 0xC1F20 distributes new
room indices across the agent array using `SessionMng::GetSize()`, `GetSessionObjectCount()` and
`RoomMng::GetDeactived()` as load-balancing inputs.

### 9.4 Voice-chat operation flows

All operations follow the same shape: resolve agent via `GetRelayAgent(channelId, int& relayId,
RelayClientAgent*& agent)` (rva 0xC2870 — logs `"Invalid channel :channelId(%u)"`,
`"RelayClientAgent's count is zero."`, `"RelayAgent not found"` / `"P2PRelayAgent not found"`,
`"relayAgent is null :s_agent[%d]"`), then call the agent, which validates channel ownership
(`channel->owner != uuid` → `"Not operator of channel :channelId(%u),userId(%s)"`), allocates a
`Job` via `JobMng::GetJobId(...)`, builds a `SessionRoomConf`, and calls the matching
`RelayClientImpl::CreateSessionRoom/DestroySessionRoom/KickUser/RegisterUserInfoToSessionRoom`
virtual (rvAs 0x53C40 / 0x53C70 / 0x53C90 / 0x53C80 — thin 0x10-byte ICF-folded wrappers that
immediately call the `SendAR*Req` above). On failure the job is removed via `JobMng::Remove` and an
error is logged (`"Request Fail :CreateSessionRoom,relayId(%d)"`, `"Request Fail :KickUser,relayId(%d)"`,
`"Request Fail :RegisterUserInfoToSessionRoom,relayId(%d)"`).

| Operation | Agent method (rva) | Key log / behaviour |
|---|---|---|
| Activate | `ActivateVoicechat` 0xC2AF0, static `ACTIVATE_VOICECHAT` 0xC2FB0 | rejects wrong transport type (`"Invalid transport type(1:p2p 2:relay) %d."`), already-active channel (`"Already activated channel :channelId(%u)"`), then `CreateSessionRoom` |
| Deactivate | `DeactivateVoicechat` 0xC4CE0, static 0xC5120 | `DestroySessionRoom` |
| Start | `StartVoicechat` 0xC37C0, static 0xC3E20 | rejects deactivated channel (`"This is deactivated channel :channelId(%u)"`); `RoomMng::CreateSrcId(uuid)` → `RegisterUserInfoToSessionRoom`, logs `"RegisterUserInfoToSessionRoom :jobid(%u),roomid(%u),srcid(%u)"` |
| Stop | `StopVoicechat` 0xC33D0, static 0xC3D80 | `RoomMng::KickUser`, logs `"KickUser :jobid(%u),roomid(%u),srcid(%u)"`, `"Not member of voicechat :userId(%s)"` |
| Room destroyed (system) | `OnRelayAdmRoomDestroyed` 0xC4B00 | logs `"Room Destroyed :roomId(%u)"`, then **auto-recreates** the room via `CreateSessionRoom` (`"CreateSessionRoom :jobId(%u),channelId(%u) by system"`) |
| Room info / members | `GET_ROOM_INFO` 0xC3BA0, `GET_MEMBERS` 0xC3CA0 | `RoomMng::FindAndLock(roomId)` → out params / `map<u32,MemberInfo>&` |

`Send(char* buf, u32 len)` rva 0xC3EC0: `PacketPool::AllocPacket(len)` → set length → `TcpSession::SendPacket`
→ release; on disconnected session logs `"Failed to SendPacket. RelayServer[%d] Disconnected."`.
`KeepAlive` and `CheckJobTimeout` threads are started in `StartService` and stopped in `StopService`
(logs `"RelayClient CheckJobTimeout stopped."`, `"RelayClient KeepAlive stopped."`).

### 9.5 Game-side voice-chat packets (C2S/S2C)

Header for all of these (per the `ReadPacket_*` UDTs) is `[i32 _length][i32 _type][i32 _seq][u32 msgIndex][u32 channelId]`,
followed by:

| Packet class | rva (Read/Write) | Body fields |
|---|---|---|
| `ReadPacket_C2S_ACTIVATE_VOICECHAT` (0x20) | Read 0x26230 | `u8 transportType` +0x14, `u32 maxSpeaker` +0x18, `u8 muteType` +0x1C |
| `ReadPacket_C2S_START_VOICECHAT` / `STOP_VOICECHAT` / `DEACTIVATE_VOICECHAT` (0x14) | 0x27110 (all three are ICF-folded to one body) | none beyond channelId |
| `ReadPacket_C2S_CHANGE_VOICECHAT_PROPERTY` | Read 0x27750 | (u32 property fields) |
| `WritePacket_S2C_ACTIVATE_VOICECHAT_RESULT` | Write 0x26440 | result code + transport/room info |
| `WritePacket_S2C_START_VOICECHAT_RESULT` | GetLength 0x26A00, Write 0x26BA0 | `ip:port` (two `char*` + two `u16`), `u8* authKey` + `u32`, `u32`, `int` — the relay/rendezvous endpoint + key returned to the client |
| `WritePacket_S2C_{VOICECHAT_ACTIVATED,VOICECHAT_STARTED,VOICECHAT_STOPPED,VOICECHAT_DEACTIVATED,VOICECHAT_PROPERTY_CHANGED}` | 0x26630 / 0x26FD0 / 0x27640 / 0x278E0 / 0x27A60 | broadcast notifications with `(channelId, uuid, …)` |
| `WritePacket_S2C_{ACTIVATE,DEACTIVATE,START,STOP,CHANGE_VOICECHAT_PROPERTY}_RESULT` | 0x26440 / 0x267D0 / 0x26BA0 / 0x267D0 / 0x278E0 | per-request results keyed by `msgIndex` |

The `Recv_C2S_*_VOICECHAT` handlers (rvAs 0xD5A70 activate, 0xD5090 start, 0xD49F0 stop,
0xDA9E0 deactivate, 0xDDBB0 change-property) parse the packet, then call the corresponding
`RelayClientAgent::*_VOICECHAT(uuid, gameId, channelId, …)` static and reply with the S2C result.

`VOICE_CHAT_CONFIG` (udts L12785) is just `{ bool isVoiceChat; }`, read by
`ChannelChattingServerConfigParser::GetVoiceChatConfig` (rva 0xEF6F0) from `<VOICE_CHAT ENABLE="…"/>`
(the shipped XML has `<VOICE_CHAT ENABLE="false"/>`).

---

## 10. Log clients — `LogClient`, `TLogClient`, `AionLogClient`

Three independent logging transports coexist. All are optional and configured from XML.

### 10.1 `LogClient` (legacy NCSOFT log agent/server, rva 0x11362 UDT class at 0x1001C8)

`LogClient` is a self-contained per-module logger that maintains **two** TCP connections: one to a local
**LogAgent** and one to a remote **LogServer**, with an ".unsent" file fallback when neither is available.

```c
enum LOG_CLIENT_STATUS {             // enums L1157
    DEINIT=0, INIT=1, TRY_LOGING=2, AGENT_QUERY_SUCCESS=3,
    AVAILABLE_LOGING=4, UNAVAILABLE_LOGING=5, DOESNT_TRY_LOGING=6,
};
struct LOG_CLIENT_CONFIG {           // udts L45, 0x11C
    int connectionCount;  // +0
    int serviceCode;      // +4
    int serverType;       // +8
    int serverNo;         // +0xC
    char unsentFolder[261]; // +0x10
    long clinetIndex;     // +0x118   (sic "clinet")
};
struct LOG_AGENT_CONFIG {            // udts L4142, 0x24
    char addr[16]; +0; int port; +0x10; int receiveBufferSize; +0x14;
    int sendBufferSize; +0x18; int connectionTimeout; +0x1C; int unsentInterval; +0x20;
};
struct LOG_SERVER_CONFIG {           // udts L4162, 0x14
    int port; +0; int receiveBufferSize; +4; int sendBufferSize; +8;
    int connectionTimeout; +0xC; int minAvailableMemory; +0x10;
};
```
Config is read from a **separate `LogClient.xml`** by `LogClientConfigParser`
(`LogClient::LoadConfig` rva 0xCF680 → `Parse`, `GetLogServerConfig`, `GetLogAgentConfig`,
`GetLogClientModulesConfig`; failure logs `"LogClient %s Parsing fail."`,
`"LogClient GetLogServerConfig fail."`, etc.). XML elements: `LOG_SERVER` with
`PORT`/`RECV_BUFFER_SIZE`/`SEND_BUFFER_SIZE`/`CONNECTION_TIMEOUT`/`MIN_AVAILABLE_MEMORY_SIZE`;
`LOG_AGENT` with `ADDR` (default `"127.0.0.1"`)/`PORT`/`RECV_BUFFER_SIZE`/`SEND_BUFFER_SIZE`/
`CONNECTION_TIMEOUT`/`UNSENET_INTERVAL` (sic); plus `LOG_CLIENT` modules with
`CONNECTION_COUNT`/`SERVICE_CODE`/`SERVER_TYPE`/`SERVER_NO`/`UNSENT_FOLDER`.

`SetConfig(short, LOG_CLIENT_CONFIG)` (rva 0xCF2B0) creates directories `"%s\\%d-%d\\"` and
`"%s\\%d-%d\\%d\\"` (logs `"LogClient CreateDirectory fail. Path:%S, GetLastError:%d"`) and on success logs
`"LogClient[%d] SetConfig success. ServiceCode:%d, ServerType:%d, ServerNo:%d"`.
`Init()` rva 0xCFB30: `PacketPool::Create`, **two** `PacketParser::Create` instances (agent + server),
two `IoThreadPool::CreateTcpClient("0.0.0.0", …)` TcpNodes; `SetLogClientStatus(INIT)`.
`LogClient::GetPacketLength` (rva 0xCE4D0) reads a **`u16` length prefix** (`movzx eax,w [ptr]`) from the
stream, validating against `PacketParser+0x20` — so the log-agent/server framing is
`[u16 length][body]` (same as the A2G frames in part 1).

`SendLog(int serviceCode, int msgIndex/wchar* fmt, …)` (rva 0xCFF10):
```
if (!lookup map<(serviceCode,instanceId)>) LOG("LogClient can't find key info. (ServiceCode)%d,(InstanceId)%d");
format via ConvertStringForLogServer(wide, ansi) + vswprintf_s;
if (len invalid) LOG("LogClient[%d] invalid DataLen:%d ");
if (status == AVAILABLE_LOGING) {                 // GetLogClientStatus (0x313E0)
    p = PacketPool::AllocPacket(); strcpy(p->buf, ansiLog); p->SetPacketLength(len);
    TcpSession::SendPacket(p); Packet::Release(p);
} else { LogClient::WriteUnsentFile(serviceCode, ansiLog, len, …); }
```
`GetMsgIndex()` (rva 0x31430) = `_InterlockedIncrement(&m_msgIndex)`.
`WriteUnsentFile` (rva 0xCE880) writes `"%s%d-%d-%05d-%02d-%04d-%02d-%02d-%02d-%02d-%02d-%03d.unsent"`
(date/time-stamped drop file) and logs failures. `SetLogClientStatus` (rva 0xCF1A0) logs
`"LogClient[%d] SetStatus[%s >> %s]"` with status names.

Connection lifecycle: `LogAgentConnect` rva 0xD0A80 / `LogServerConnect(char* addr,u16 port)` rva 0xD06F0
(both `CreateEvent` → `CreateFreeTcpSession` → `ConnectTcpSession`, with timeout logs
`"Connect to LogAgent timeout. addr:%S, port:%d"`); `ConnectTcpSessionHandler` rva 0xD0EF0 distinguishes
agent vs server by `TcpSession::GetDstPort()` against config ports (logs `"LogAgent connected. %S, %d"`,
`"LogServer connected. %S, %d"`, plus "…but connection timeout already" variants).
`InitServer` rva 0xD0490 sends the initial registration packet (`GetMsgIndex` + `SetPacketLength` + `SendPacket`).
Keep-alive via `SendPacketHandler` rva 0xCF0D0 (`"Ping packet SendPacketHandler called. PingIndex[%ld]"`),
`PingResultPacketHandler` rva 0xD13B0 (`"Ping packet recv. PingIndex[%ld]"`, `_InterlockedIncrement`),
`CheckEqualPingIndex` rva 0xCE7D0 (`"mismatched pingindex. SendPingIndex:%ld, RecvPingIndex:%ld"` →
reconnect). `ControlRequeryPacketHandle` rva 0xD1350 logs
`"Recv ControlRequery packet from LogServer."` then disconnects. `VersionNotifyPacketHandler` rva 0xD1480.
`ReceiveDataHandler` rva 0xD0D50 → `PacketParser::ParseData`; failure → disconnect + status change.
`Deinit` rva 0xCF9D0 destroys TcpNodes/PacketParsers/PacketPool, flushes unsent file.
`ConvertStringForLogServer(wchar_t*, char*)` rva 0xCDEE0 performs wide→narrow escaping (422 instr).

### 10.2 `TLogClient` — Tencent TLOG SDK wrapper (rva 0x20863, 0x60)

```c
class TLogClient {
    IoThreadPool* m_ioThreadPool; +0; std::queue<char*> m_tLogList; +8;
    CRITICAL_SECTION m_tLogLock; +0x38;
    static TLogClient* s_instance;                 // rva 0x176420
    static TLogServerConfig s_config;              // rva 0x175BC0  (from TLOG_SERVER_CONFIG)
    static std::vector<void*> s_tLogThread;        // rva 0x181990
    static void* s_tLogEvent;                      // rva 0x176428
    static tagTLogCtx* s_pstLogCtx;                // rva 0x176430
};
```
`GetInstance` rva 0x201F0. `CreateClient(IoThreadPool*)` rva 0xC15C0:
`GetConfig()` (reads `TENCENT_EXTENTION_CONFIG`, copies `tLogServer.configFile[260]` and
`tLogServer.categoryName[64]` into `s_config`) → `new TLogClient` → `tsocket_init()` →
`tlog_init_from_file(configFile, categoryName, …)` → `CreateEvent` → `_beginthreadex(SendTLog thread)`
(failures log `"TLogClient CreateClient fail."`, `"tsocket_init is error, reslut:%d"`,
`"%s [%d] Faiiled to CreateEvent"`, `"…Faiiled to _beginthreadex for TLOG Thread."`,
success logs `"TLogClient CreateClient."`). `DeleteClient` rva 0xC1400 → `tlog_fini_ctx`.

`SendTLog(wchar_t* fmt, …)` rva 0xC0EE0: `vswprintf_s` into a wide buffer →
`ConvertStringForTLogServer(wide, ansi)` (rva 0xC07D0, 397 instr, escaping/null-normalization) →
`new char[len]` → `PushTLog(buf)` under `m_tLogLock`; invalid length logs `"TLogClient invalid DataLen:%d"`.
The worker `SendTLog(void*)` rva 0xC1080:
```
ctx = tlog_get_category(s_config.categoryName);   // error → "tlog_get_category is error!"
loop:
  msg = PopTLog();
  if (tlog_category_can_write(ctx)) tlog_category_log(ctx, msg, strlen(msg));
  else tlog_category_logv(ctx, msg, …);
  delete[] msg;
```
⇒ TLOG records are plain log strings; the SDK handles the wire protocol (unlike LogClient/AionLogClient).

### 10.3 `AionLogClient` — typed binary logger (rva 0x14940, 0x68)

```c
class AionLogClient : TcpNodeHandler, PacketParserHandler {
    static u32 s_msgIndex;                         // rva 0x175D0C
    static AionLogClientConfig s_config;           // rva 0x1754E0
    static vector<AionLogClient*> s_aionLogClientList; // rva 0x17E700
    static void* s_reconnectThreadHandle;          // rva 0x175D28
    static void* s_keepAliveThreadHandle;          // rva 0x175D20
    static void* s_stopEvent;                      // rva 0x175D30
    IoThreadPool* m_ioThreadPool; +0x10; PacketPool* m_packetPool; +0x18;
    PacketParser* m_packetParser; +0x20; TcpNode* m_tcpNode; +0x28;
    TcpSession* m_tcpSession; +0x30; CRITICAL_SECTION m_logClientLock; +0x38;
    bool m_connected; +0x60; u16 m_instanceId; +0x62;
};
struct AION_LOG_SERVER_CONFIG {        // udts L12789, 0x28
    bool isLogServer; +0; char serverAddress[16]; +1; int port; +0x14;
    int connectSessionCount; +0x18; int rcvBufSize; +0x1C; int sendBufSize; +0x20;
    int groupId; +0x24;
};
```
`GetAionLogServerConfig` (rva 0xEF510) reads XML `<AION_LOG_SERVER ENABLE= IP= PORT= CONNECT_SESSION_COUNT=
RECEIVE_BUFFER_SIZE= SEND_BUFFER_SIZE= GROUP_ID=>`. `AionLogClient::GetConfig` rva 0xF0EE0 copies it into
`s_config` (statics at rva 0x1754E1/0x1754F4/etc.). `ChattingPacketParserHandler::GetAionLogServerConfig`
rva 0xD2C80 caches `s_aionLogEnable` in the handler.

`CreateClient(IoThreadPool*)` rva 0xF1DB0 creates one `AionLogClient` per config entry, `Init()` rva 0xF1220
(`PacketPool::Create` + `PacketParser::Create` + `IoThreadPool::CreateTcpClient("0.0.0.0", …)`),
`StartServiceW(int)` rva 0xF1CB0 spawns `KeepAlive` (rva 0xF1710) and `Reconnect` (rva 0xF1BF0) threads;
`StopService` rva 0xF18E0 / `DeleteClient` rva 0xF1A60 signal `s_stopEvent` and join threads.
`Connect` rva 0xF1B70 → `TcpNode::ConnectTcpSession(serverAddress, port)`.
`SendData(char*, u32)` rva 0xF1360 allocates a packet, copies the buffer, sends via `m_tcpSession`.
`GetPacketLength` rva 0xF0CF0 (like LogClient) reads a `u16` length prefix → frame `[u16 length][body]`.

**Typed wire format** — `AionLogClient::TranslateLog(char* out, int outLen, char* fmt, …)` (rva 0xF06A0,
0x61C bytes) is a printf-like binary serializer. It walks `fmt`, and for each character `ch` uses
`switch (ch - 'c')` over a 17-entry jump table at rva 0xF0C78. Each case consumes one vararg and appends a
fixed-width field:
```
case byte    ('c'+? ): 1 byte  (u8 argument)
case word    ('c'+? ): 2 bytes (u16 / wchar)
case dword   ('c'+? ): 4 bytes (u32 / int / float)
case qword   ('c'+? ): 8 bytes (u64 / i64 / double / pointer)
case string  ('c'+? ): memmove((wcslen(wstr)+1)*2 bytes, wstr)  // wide string incl. NUL
case "no string":     writes a single 0 u16 (2 zero bytes)
```
Each case bounds-checks `written + width <= outLen`, returning `-1` on overflow (`"invalid DataLen"`).
`TranslateLog(char*, int, char*, ...)` rva 0xF0DB0 is the varargs-forwarding overload (builds `va_list`,
calls the `char*` overload). `SendLog(int, char* fmt, …)` rva 0xF1470 formats via `TranslateLog` then
`SendData`. So AionLog records are a **format-string-driven binary blob** (not plain text) framed with
`[u16 length]`.

### 10.4 Config key → struct field summary for these three

| XML element / attribute | Struct + field |
|---|---|
| `<LOG_CLIENT_MODULE CONNECTION_COUNT SERVICE_CODE SERVER_TYPE SERVER_NO UNSENT_FOLDER>` (LogClient.xml) | `LOG_CLIENT_CONFIG.connectionCount/serviceCode/serverType/serverNo/unsentFolder` |
| `<LOG_AGENT ADDR PORT RECV_BUFFER_SIZE SEND_BUFFER_SIZE CONNECTION_TIMEOUT UNSENET_INTERVAL>` | `LOG_AGENT_CONFIG.*` |
| `<LOG_SERVER PORT RECV_BUFFER_SIZE SEND_BUFFER_SIZE CONNECTION_TIMEOUT MIN_AVAILABLE_MEMORY_SIZE>` | `LOG_SERVER_CONFIG.*` |
| `<TENCENT_EXTENTION><TLOG ENABLE TLOG_IS_NETWORK_MODE TLOG_CONFIG_FILE TLOG_CATEGORY_NAME TLOG_THREAD_COUNT>` | `TLOG_SERVER_CONFIG.isEnable/isNetworkMode/configFile/categoryName/threadCount` |
| `<AION_LOG_SERVER ENABLE IP PORT CONNECT_SESSION_COUNT RECEIVE_BUFFER_SIZE SEND_BUFFER_SIZE GROUP_ID>` | `AION_LOG_SERVER_CONFIG.*` |
| `<LOG_SERVER_USE ENABLE>` | `LOG_SERVER_USE_CONFIG.isLogServer` (rva 0xD2CD0 / parser near 0xEF?) |

---

## 11. Complete configuration reference (`ChannelChattingServerConfigParser`)

All getters parse `ChannelChattingServer.xml` with TinyXML (`TiXmlDocument::RootElement()` →
`FirstChildElement(X)` → `Attribute(...)`), except the three `LogClientConfigParser` getters which parse
`LogClient.xml`. `CheckBooleanString(s)` (rva 0xEE9B0) returns true iff `_stricmp(s,"true")==0`
(`"false"` → false). Some string attributes are read twice (once with `Attribute(char const*)`, once with
`Attribute(char const*,int*)`) because the parser tolerates both plain-attribute and number-attribute forms.

### 11.1 Master table — XML element/attribute → struct field

| XML element | Attributes | Struct (UDT line, size) | Fields |
|---|---|---|---|
| `MODULES` (child per module) | `CONNECTION_ID`, `CONNECTION_TYPE`, `IP` (default `0.0.0.0`), `PORT`, `MAX_SESSIONS`, `CONNECT_SESSION_COUNT`, `RECEIVE_BUFFER_SIZE`, `SEND_BUFFER_SIZE` | `SERVER_MODULE_CONFIG` (L15870, 0x2C) | `connectionId`, `connectionType`, `hostAddress`, `port`, `maxSessions`, `connectSessionCount`, `rcvBufSize`, `sendBufSize` |
| `CHANNEL_USER_LIMIT` | `ENABLE`, `CHANNEL_MAX_USER`, `CHANNEL_MAX_SPEAKER_USER`, `OPEN_CHANNEL_MAX_USER` | `CHANNEL_USER_LIMIT_CONFIG` (L12851, 0x10) | `isEnable`, `channelMaxUser`, `channelMaxSpeakerUser`, `openChannelMaxUser` |
| `GAME_SERVER_CONNECTION_RULE` | `ENABLE`, `CONNECTION_OVERWRITE`, `CONNECTION_FORCE_DISCONNECT`, `DETAIL_LOG_ENABLE` | `GAME_SERVER_CONNECTION_RULE_CONFIG` (L4715, 0x4) | `isEnable`, `isConnectionOverwrite`, `isUseForceDisconnect`, `isEnableDetailConnectonLog` |
| `NP_AUTHENTICATION` + child `WEB_GATE` | `APPID`, `APPSECRET`; WEB_GATE: `ENABLE`, `IP`, `PORT`, `CONNECT_SESSION_COUNT`, `RECEIVE_BUFFER_SIZE`, `SEND_BUFFER_SIZE`, `APPINDEX`, `PROGRAMID`, `BUILDID` | `NP_AUTHENTICATION_CONFIG` (L12840, 0x1A4), `NP_GATE_CONFIG` (0x30) | `appId[65]`, `appSecret[257]`, `gameGateClient`, `webGateClient` |
| `CHAT_SERVER_LIST` | `ENABLE`, `WEB_SERVER`, `LIST_FILE` | `CHAT_SERVER_LIST_CONFIG` (L12822, 0xA0A) | `isEnable`, `webServerAddress[1024]`, `listFileName[260]` |
| `CHANNEL_PAPERING_RULE` | `BLOCKING_TIME`, `PAPERING_MAX`, `PAPERING_TERM` | `CHANNEL_PAPERING_RULE_CONFIG` (L12809, 0xC) | `blockingTime`, `papering_max`, `papering_term` |
| `USER_PAPERING_RULE` | `ENABLE`, `BLOCKING_TIME`, `PAPERING_MAX`, `PAPERING_TERM` | `USER_PAPERING_RULE_CONFIG` (L12815, 0x10) | `isEnable`, `blockingTime`, `papering_max`, `papering_term` |
| `LOG` | `LEVEL`, `CONSOLE_LOG`, `FILE_LOG`, `LOG_FILE_DIRECTORY`, `LOG_FILE_PERIOD`, `C2S_PACKET_LOG_ENABLE`, `S2C_PACKET_LOG_ENABLE` | `LOG_CONFIG` (L12799, 0x234) | `level[16]`, `isConsoleLog`, `isFileLog`, `logFileDirectory[260]`, `logFilePeriod`, `isC2SPacketLogEnable`, `isS2CPacketLogEnable` |
| `AION_LOG_SERVER` | `ENABLE`, `IP`, `PORT`, `CONNECT_SESSION_COUNT`, `RECEIVE_BUFFER_SIZE`, `SEND_BUFFER_SIZE`, `GROUP_ID` | `AION_LOG_SERVER_CONFIG` (L12789, 0x28) | `isLogServer`, `serverAddress[16]`, `port`, `connectSessionCount`, `rcvBufSize`, `sendBufSize`, `groupId` |
| `LOG_SERVER_USE` | `ENABLE` | `LOG_SERVER_USE_CONFIG` (L13143, 0x1) | `isLogServer` |
| `VOICE_CHAT` | `ENABLE` | `VOICE_CHAT_CONFIG` (L12785, 0x1) | `isVoiceChat` |
| `TENCENT_EXTENTION` (+ children `TLOG`, `TLOG_ROOM_CREATE_CHECK`) | `ENABLE`, `MESSAGE_PREFIX_DELIMITER`, `MESSAGE_CODE_PAGE`, `TENCENT_SDK_VERSION` (default `"2.0.0.800"`); TLOG: `ENABLE`, `TLOG_IS_NETWORK_MODE`, `TLOG_CONFIG_FILE`, `TLOG_CATEGORY_NAME`, `TLOG_THREAD_COUNT`; ROOM_CHECK: `ENABLE` | `TENCENT_EXTENTION_CONFIG` (L12776, 0x25C), `TLOG_SERVER_CONFIG` (0x14C) | `isEnable`, `msgPrefixDelimiter`, `tLogServer.*`, `isCheckRoomCreate`, `messageCodePage`, `sdkVersion[260]` |
| `USER_SPAM_REPORTING` | `ENABLE`, `IP`, `PORT`, `GAME_TYPE`, `LOCATION`, `REGISTRAR_TYPE`, `SEND_LOG_COUNT`, `WORK_THREAD_COUNT`, `QUEUE_LOG_ENABLE` | `USER_SPAM_REPORTING_CONFIG` (L13131, 0xD8) | see §7.1 |
| `OPEN_CHANNEL_SPAMMER_PROTECT` | `ENABLE` | `OPEN_CHANNEL_SPAMMER_PROTECT_CONFIG` (L12847, 0x1) | `isEnable` |
| `UNIT_TEST` | `ENABLE` | `UNIT_TEST_CONFIG` (L12764, 0x1) | `isUnitTest` |
| `SESSION_MGT` | `CHECK_SEQ` | `SESSION_MGT_CONFIG` (L13189, 0x1) | `isCheckSeq` |
| `SIGNATURE_LOGIN` | `KEY`, `SIGNATURE`, `ALLOWED_DIFFTIME` | `SIGNATURE_LOGIN_CONFIG` (L12964, 0x60) | `key[65]`, `signature[24]`, `allowedDiffTime` |
| `MAIL_REPORT` | `ENABLE`, `MAIL_SERVER_ADDR`, `MAIL_SERVER_PORT`, `MAIL_SENDER`, `MAIL_RECEIVER` | `MAIL_REPORT_CONFIG` (L12756, 0x308) | `isEnable`, `mailServerAddress[256]`, `mailServerPort`, `mailSender[256]`, `mailReceiver[256]` |
| `NETWORK` | `MAX_IOCP_THREADS`, `MAX_THREADS`, `MAX_IOCP_THREADS_EXTERNAL`, `MAX_THREADS_EXTERNAL` | `NETWORK_CONFIG` (L12749, 0x10) | `maxIocpThreads`, `maxThreads`, `maxIocpThreadsExternal`, `maxThreadsExternal` |
| `MINI_DUMP` | `DUMP_LEVEL` (`"LIGHT"`/`"MEDIUM"`/`"HEAVY"` matched case-insensitively via `find_if`) | `MINIDUMP_CONFIG` (L13243, 0x4) | `dumpLevel` (enum `DUMP_LEVEL_LIGHT=0/MEDIUM=1/HEAVY=2`) |
| `PERFORMANCE_MONITOR` | `ENABLE`, `SAMPLING_RATE` (`QueryUnsignedAttribute`), `LOG_FILE_DIRECTORY`, `LOG_FILE_PERIOD` (`QueryUnsignedAttribute`), child elements' text → counter names | `PERFORMANCE_MONITOR_CONFIG` (L13268, 0x238) | `isPerformanceMonitor`, `samplingRate`, `logFileDirectory[260]`, `logFilePeriod`, `vector<wstring> counters` |

Getter RVAs (in order of the table): `GetServerModuleConfigs` 0xEEF10,
`GetChannelUserLimitConfig` 0xEEBD0, `GetGameServerConnectionRuleConfig` 0xEFA50,
`GetNPAuthenticationConfig` 0xEECC0, `GetChatServerListConfig` 0xEF0B0,
`GetPaperingRuleConfig` 0xEF220, `GetLogConfig` 0xEF380, `GetAionLogServerConfig` 0xEF510,
`GetLogServerUseConfig` 0xEF670, `GetVoiceChatConfig` 0xEF6F0, `GetTencentExtConfig` 0xEF770,
`GetUserSpamReportingConfig` 0xEFB40, `GetOpenChannelSpammerProtectConfig` 0xEFDD0,
`GetUnitTestConfig` 0xEFE50, `GetSessionMgtConfig` 0xEFED0, `GetSignatureLoginConfig` 0xEFF50,
`GetMailReportConfig` 0xF0010, `GetNetworkConfig` 0xF0170, `GetMinidumpConfig` 0xF0230,
`GetPerformanceMonitorConfig` 0xF0410. `Parse(wchar_t*)` rva 0xEEA10 uses
`FileUtil::LoadFileToBuffer` + `TiXmlDocument`.

### 11.2 `LogClient.xml` (`LogClientConfigParser`)

| XML element | Attributes | Struct | Fields |
|---|---|---|---|
| `LOG_CLIENT_MODULES` (child per module) | `CONNECTION_COUNT`, `SERVICE_CODE`, `SERVER_TYPE`, `SERVER_NO`, `UNSENT_PATH` | `LOG_CLIENT_CONFIG` (L45, 0x11C) | `connectionCount`, `serviceCode`, `serverType`, `serverNo`, `unsentFolder[261]`, `clinetIndex` |
| `LOG_AGENT` | `ADDR` (default `127.0.0.1`), `PORT`, `RECV_BUFFER_SIZE`, `SEND_BUFFER_SIZE`, `CONNECTION_TIMEOUT`, `UNSENET_INTERVAL` | `LOG_AGENT_CONFIG` (L4142, 0x24) | `addr[16]`, `port`, `receiveBufferSize`, `sendBufferSize`, `connectionTimeout`, `unsentInterval` |
| `LOG_SERVER` | `PORT`, `RECV_BUFFER_SIZE`, `SEND_BUFFER_SIZE`, `CONNECTION_TIMEOUT`, `MIN_AVAILABLE_MEMORY_SIZE` | `LOG_SERVER_CONFIG` (L4162, 0x14) | `port`, `receiveBufferSize`, `sendBufferSize`, `connectionTimeout`, `minAvailableMemory` |

Getter RVAs: `GetLogClientModulesConfig` 0xFF7E0, `GetLogServerConfig` 0xFF930,
`GetLogAgentConfig` 0xFFA80.

### 11.3 Shipped config values (from `D:\service\ChannelChattingServer\ChannelChattingServer.xml`)

```
SIGNATURE_LOGIN: KEY=0A1B2C3D4E5F6A7B8C9D0E1F3372011F, SIGNATURE=BNS-CHATTING-START, ALLOWED_DIFFTIME=3000
NP_AUTHENTICATION: APPID=F1A97986-4CB4-337A-171B-CC9254161687, APPSECRET=JNUktl4PnaYFlZFKIZtXxw==
WEB_GATE: ENABLE=true, IP=127.0.0.1, PORT=6601, CONNECT_SESSION_COUNT=2, RECEIVE_BUFFER_SIZE=4096, …
VOICE_CHAT ENABLE=false            TENCENT_EXTENTION ENABLE=false           LOG_SERVER_USE ENABLE=false
LOG: LEVEL=DEBUG, CONSOLE_LOG=false, FILE_LOG=true, LOG_FILE_DIRECTORY=./log, LOG_FILE_PERIOD=60
MAIL_REPORT: MAIL_RECEIVER=ServicePlatform_LiveMonitoring@ncsoft.com
```
(`USER_SPAM_REPORTING` is absent → disabled; `CHAT_SERVER_LIST` points at `ChatServerList_Server.xml`.)

---

## 12. Auxiliary utilities

### 12.1 `CMailReport` — raw SMTP crash-report e-mailer

`CMailReport` (16 methods, rvAs 0x610C0–0x62B50) is a minimal synchronous SMTP client used by the
exception handler to e-mail crash reports. No SSL, plain sockets:

```
CMailReport::Initialize(serverAddr, port, sender, receiver, ...)    // rva 0x61370
    GetLocalAddress();                       // rva 0x615C0 — gethostname/gethostbyname
    ConnectMailServer();                     // rva 0x61680 — socket/connect to MAIL_SERVER_ADDR:PORT
SendMail(subject, body)                      // rva 0x61830
    PacketHelo();                            // rva 0x61A80 — "HELO <local>\r\n"
    PacketMailFrom();                        // rva 0x61B20 — "MAIL FROM:<sender>\r\n"
    PacketRcptTo();                          // rva 0x61C10 — "RCPT TO:<receiver>\r\n"
    PacketData(subject, body);               // rva 0x61D00 (706 instr) — "DATA\r\n" + headers + body + ".\r\n"
    PacketQuit();                            // rva 0x627C0 — "QUIT\r\n"
SendPacket(cmd, expect, &status)             // rva 0x62880
    SocketSend(...) → SocketRecvLine(...);  // rva 0x62AB0 / 0x62B50
SocketClose()                                // rva 0x617D0
ExceptionReportCallback(const ExceptionInfo*)// rva 0x611E0 — formats the crash info and calls SendMail
```
Configured from `MAIL_REPORT_CONFIG` (§11.1: `MAIL_SERVER_ADDR/PORT`, `MAIL_SENDER`, `MAIL_RECEIVER`);
the receiver in the shipped config is `ServicePlatform_LiveMonitoring@ncsoft.com`.

### 12.2 Crash dumps and stack walking

* `cMiniDump::Install(DumpLevel level, bool, const wchar_t* path, WndProcHook)` rva 0x63170 — installs the
  unhandled-exception filter; `cMiniDump::WriteDump(EXCEPTION_POINTERS*)` rva 0x63240 (625 instr) writes a
  mini-dump and walks the captured stack.
* `cStackWalker` (subclass of `StackWalker`): `OnLoadModule(module, file, base, size, …)` rva 0x62E00 and
  `OnCallstackEntry(CallstackEntryType, CallstackEntry&)` rva 0x62F80 format loaded modules and frames into
  the report; `cStackWalker::~cStackWalker` rva 0x62DF0. `StackWalkerInternal` + 5 more `StackWalker` methods
  are the stock stack-walking library.
* A `std::unordered_map<cMiniDump::DumpLevel, std::string> dump-level → filename` table (rvAs 0x131B0–0x17BD0)
  is keyed by `DUMP_LEVEL_LIGHT=0 / MEDIUM=1 / HEAVY=2`.

### 12.3 `CResourceInformationGetter` — build/resource info helper

`CreateBuffer()` rva 0x45750 (`new[]`), `DestoryBuffer()` rva 0x457B0 (sic, `delete[]`),
`GetFileVersionInfoW()` rva 0x457F0 — reads the executable's VERSIONINFO resources; its call to
`SessionMng::GetSessionObjectCount()` suggests it also embeds live session counts in status reports.

### 12.4 `ChannelChattingServerIpList{Container,Parser,Downloader}` — dynamic server IP list

* `DownloadIpListFile(url, localPath)` rva 0x546A0 — downloads the chat-server list file from the
  `CHAT_SERVER_LIST.WEB_SERVER` URL via WinINet into `LIST_FILE`.
* `ChannelChattingServerIpListParser::Parse(file)` rva 0x55990 and `NextElement(_ParsedData&)` rva 0x55AD0 —
  line-oriented parse of the downloaded list into tuples `(wstring addr, int port1, int port2)` keyed by
  a `union _KEY` (u64 gameId/serverId pair).
* `ChannelChattingServerIpListContainer` (singleton rva 0x18340): `Initialize(file)` rva 0x54880 →
  `LoadToContainer(parser)` rva 0x54A10 (inserts into a `std::map<u64, tuple<wstring,int,int>>`);
  `GetServerAddressAndPort(gameId, gameServerId, wchar_t* out, int, int& outPort, PortType)` rva 0x54930
  resolves the address/port for a game server. `enum PortType { PORT_TYPE_INGAME=0, PORT_TYPE_GATE=1 }`.

### 12.5 `Directory` / `DirEntry` / `Hash<DirEntry,…>`

A generic locked hash container keyed by `ncUuid`: `Directory::GetInstance()` rva 0x7240,
`AddAndLock(uuid, bool*)` rva 0x301A0, `FindAndLock(uuid)` rva 0x30200, `Remove(uuid)` rva 0x30260,
`Unlock(uuid)` rva 0x302A0, `GetLockCount` rva 0x18450, `GetHashLockCount` rva 0x18460.
`DirEntry` (ctor 0x300B0) exposes `GetKey()` rva 0x30120 and `IsSameKey(ncUuid)` rva 0x30170.
Used by the channel/user managers that need lock-while-iterating semantics.

### 12.6 `FileUtil::LoadFileToBuffer(const wchar_t*)` — rva 0x541A0

Opens a wide-path file, seeks to end, allocates a `char[]` of the file size, reads it fully and returns
the buffer (used by both config parsers and the IP-list downloader).

### 12.7 Cross-cutting implementation notes (final)

1. **ICF / identical-code folding** makes many small helper names wrong in the PDB (e.g. `WritePacket_S2C_GM_LOGIN_RESULT::~…`
   appearing where a `ChatTicketRequestMsg::~…` should be, and `WebGateClient*` appearing inside
   `RelayClientAgent`). This report has treated RVAs + call-site context as authoritative; names from the
   symbol table alone are marked *inferred* where they could not be corroborated.
2. **TwoFish key correction** (already flagged in §6.6): the game-packet decrypter is keyed from
   `SIGNATURE_LOGIN.KEY`, **not** the NP `APPSECRET`.
3. **Game-packet framing** throughout the C2S/S2C packet classes declared here is
   `[i32 _length][i32 _type][i32 _seq][body]` (UDTs show `int32` members), whereas the server-to-server
   A2G/Management/Watchdog frames of §§1–5 use `[u16 length][u16 type][…]` — do not conflate the two.
4. **Disabled-by-default subsystems**: `TENCENT_EXTENTION`, `VOICE_CHAT`, `USER_SPAM_REPORTING`,
   `LOG_SERVER_USE` and (in the shipped XML) `AION_LOG_SERVER` are all off, so most code in §§7–10 is dormant
   on a stock deployment.
