# ChannelChattingServer — Chat Business Logic Report

Reverse-engineered from `ChannelChattingServer.exe` (NCSoft Blade & Soul "ChannelChattingServer", FileVersion 1.0.0.37, ProductVersion 1.0.315.20161115) using its PDB (`udts.txt`, `functions.txt`), the symbolized disassembly (`disasm_readable.txt`, line numbers cited as `disasm:Lnnnnn`), the runtime config (`D:\service\ChannelChattingServer\ChannelChattingServer.xml`) and sample logs.

Wire format (known): `{uint16 length; uint16 type; uint16 seq}` + payload, little-endian; `_P_String` = `uint16 charCount + UTF-16LE chars` (count excludes NUL).

All rvas are file rvas; image base `0x140000000`. Disassembly line numbers refer to `analysis\disasm_readable.txt`.

---

## 1. Startup sequence & module wiring

### 1.1 Entry path
- The process is a Windows service: `ChatServer::service_main(argc, argv)` (rva `0x000EE3B0`, disasm:L268689) calls `ChatServer::Initialize(argc, argv)` (rva `0x000ED800`, disasm:L267834).
- `ChatServer::Initialize` (disasm:L267834‑268560) does, in order:
  1. `LoadConfiguration()` — parses `ChannelChattingServer.xml`. Fail → `printf` error string at `0x1401332E8` and return ‑1.
  2. `SetLogLibConfig(parser)` — applies `<LOG LEVEL=…>`; log file opened first ("Log started[Dir:./log, Level:DEBUG]" is the first log line).
  3. `CResourceInformationGetter::GetVersionInfo` ×2 — logs `FileVersion:1.0.0.37`, `ProductVersion:1.0.315.20161115` (log strings observed).
  4. `<UNIT_TEST ENABLE>` — if true, runs gtest (`testing::InitGoogleTest` + `RUN_ALL_TESTS`) and exits (disasm:L267976‑267980).
  5. Reads & logs `OPEN_CHANNEL_SPAMMER_PROTECT_CONFIG`, `USER_SPAM_REPORTING_CONFIG` ("OpenChannelSpammerProtect [DISABLED]", "User Spam Report [DISABLED]"), `NETWORK_CONFIG` (fail → return ‑1), `MINIDUMP_CONFIG` ("DumpLevel [LIGHT]"), `LoadChatServerList` ("Chat Server List[DISABLED]").
  6. Creates two IO thread pools: `IoThreadPool::Create(MAX_IOCP_THREADS=2, MAX_THREADS=256)` → global `ioThreadPool` (internal), and `IoThreadPool::Create(MAX_IOCP_THREADS_EXTERNAL=3, MAX_THREADS_EXTERNAL=256)` → `ioThreadPool_Ex` (external) (disasm:L268217‑268262).
  7. Creates external clients on the internal pool: `WebGateClient::CreateClients(ioThreadPool, CONNECT_SESSION_COUNT=2)` (logs "NP WebGate(127.0.0.1:6601) is connected.[ptr]"), `CreateLogClients(ioThreadPool)` ("LogClient [DISABLED]"), `AionLogClient::CreateClient(ioThreadPool)` ("Aion Log Client [DISABLED]"), `RelayClientAgent::CreateRelayClients(ioThreadPool, …)` (voice relay, "Voice chatting [DISABLED]"), `UicClient::CreateClient()`, `TLogClient::CreateClient(ioThreadPool)` (Tencent, "Tencent Extention [DISABLED]").
  8. Constructs the global `ChatServer` object: `ChatServer::ChatServer(ioThreadPool, ioThreadPool_Ex)` (rva `0x000185F0`, disasm:L268617). The `ChatServer` ctor builds its domain registries (`UserCache`, `SessionMng`, `LoginReqSessionMng`, `Directory`, `ChannelMng` — see layout §2.1).
  9. `ServerFramework::Init(configParser)` (rva `0x000103280`) then `ServerFramework::StartServer()` (rva `0x000102FA0`, disasm:L268643‑268648).

### 1.2 Connection objects (the five listening modules)
`ServerFramework::StartServer` iterates the `<MODULES>` entries and calls the virtual `ChatServer::MakeConnectionObject(int connectionId)` (rva `0x000ED440`, disasm:L267401‑267560), which is a jump-table switch on `connectionId`:

| id | object created | ctor pool | config block | port | CONNECTION_TYPE | MAX_SESSIONS |
|----|----------------|-----------|--------------|------|-----------------|---------------|
| 1 | `AccountServer` (0xA8 bytes) | internal `ioThreadPool` | `<ACCOUNT_SERVER>` | **10241** | 6 | 200000 |
| 2 | `A2GServer` (0xB0) | external `ioThreadPool_Ex` | `<A2G_SERVER>` | **10254** | 24 | 50 |
| 3 | `GateServer` (0xA0) | external pool | `<GATE_SERVER>` | **20241** | 25 | 100 |
| 4 | `Watchdog` (0xA0) | internal pool | `<WATCHDOG>` | **10255** | 255 | 5 |
| 5 | `ManagementServer` (0xA0) | external pool | `<MANAGEMENT_SERVER>` | **10261** | 23 | 20 |

Each `MakeConnectionObject` call logs `ChatServer::MakeConnectionObject connection Type = N.` (seen in logs as Types 6, 24, 25, 255, 23 — the CONNECTION_TYPE values, not the ids). After all five, the log prints:

```
AccountServer::StartService succeeded
A2GServer::StartService succeeded
GateServer::StartService succeeded
Watchdog::StartService succeeded
ManagementServer::StartService succeeded
ChannelChattingServer Initialize Finished
ServerFramework::MainLoop() MainLoop Start
```

`AccountServer::StartServiceW` (rva `0x000F22C0`, disasm:L273411‑273537) additionally: `srand(time(NULL))`; reads `<SESSION_MGT CHECK_SEQ>` into `AccountServer::checkSeq` (+0x8C); reads `CHANNEL_USER_LIMIT_CONFIG` into `m_channelLimitMaxUser` (+0x98, only accepted when `> 2`), `m_channelLimitMaxSpeaker` (+0x9C), `m_openChannelLimitMaxUser` (+0xA0); then calls `ServerTemplate<AccountServer,Session>::StartServiceW()` which creates the TCP listener on port 10241. Defaults logged when the config block is absent (log line): `ChannelUserLimitConfig: ChannelMax(256), OpenChannelMax(10000), ChannelSpeakerMax(24)` (preceded by `Warning: CHANNEL_USER_LIMIT_CONFIG: GetChannelUserLimitConfig fail`).

### 1.3 Global singletons (all `GetInstance()`-style)
- `ChattingPacketParserHandler::GetInstance()` — rva `0x00003210`; created by `CreateInstance()` (rva `0x00003270`) which also runs `InitTwoFish()` (rva `0x000D3550` — creates `TwoFishDecrypter` with the 16‑byte `KEY` from `<SIGNATURE_LOGIN KEY="0A1B2C3D4E5F6A7B8C9D0E1F3372011F">`), `GetPaperingRule()`, `GetTencentExtConfig()`, `GetLogServerConfig()`, `GetAionLogServerConfig()`, `GetOpenChannelSpammerProtectConfig()`, `GetUserSpamReportingConfig()`; copies `SIGNATURE="BNS-CHATTING-START"` into `m_signature` (+0x30), the hex key into `m_key` (+0x48), `ALLOWED_DIFFTIME=3000` into `m_allowedDiffTime` (+0x8C).
- `AccountServer::GetInstance()` — rva `0x000287D0`; static `AccountServer::instance` at rva `0x00175D18`.
- `SessionMng::GetInstance()` — `instance` rva `0x00175BB8`.
- `LoginReqSessionMng::GetInstance()` — `instance` rva `0x00175BB0`.
- `Directory::GetInstance()` — `instance` rva `0x00175828`.
- `ChannelMng::GetInstance()` — `instance` rva `0x00175508`.
- `UserCache::GetInstance()` — `instance` rva `0x00176460`.
- `GateServer::GetInstance()`, `A2GServer::GetInstance()`, `ManagementServer::GetInstance()` (static `instance` rva `0x0014xxxx`, `m_sessionMap` of gm sessions + `commandQueue`).
- `ChannelChattingServerIpListContainer::GetInstance()` — chat‑server address list (`ChatServerList_Server.xml` or `<CHAT_SERVER_LIST>`).
- Log/aux clients: `TLogClient`, `AionLogClient`, `LogClient`, `QqManager`, `UicClient`, `RelayClientAgent`, `WebGateClient`.

---

## 2. Domain class layouts (from `udts.txt`)

### 2.1 Core classes

```cpp
class ChatServer {              // sizeof=984 (0x3D8)
    ServerFramework base;                     // +0x0000 (size 128)
        //  ServerFramework: { +0x08 int32 serviceStop; +0x0C int32 Initialized;
        //                    +0x10 ServerFrameworkConnectionManager Manager;
        //                    +0x78 unique_ptr<ConfigurationManager> m_configurationManager }
    AutoDestroyWrapper<IoThreadPool>& m_ioThreadPool_external; // +0x0080
    AutoDestroyWrapper<IoThreadPool>& m_ioThreadPool_internal; // +0x0088
    UserCache        userCache;               // +0x0090 (size 0x70)
    SessionMng       sessionMng;              // +0x0100 (size 0x70)
    LoginReqSessionMng loginReqsessionMng;    // +0x0170 (size 0x68)
    Directory        directory;               // +0x01D8 (size 0x68)
    ChannelMng       channelMng;              // +0x0240 (size 0x198)
    // methods: ChatServer ctor 0x185F0, dtor 0x186C0, MakeConnectionObject 0xED440,
    //          KeepAlive 0xEC430, Initialize 0xED800, Finialize 0xED0A0,
    //          service_main 0xEE3B0, service_handler 0xEC2A0
    static bool gIsC2SEnablePacketLog;        // rva=0x00175D40  ("Packet Log C2S [DISABLED]")
    static bool gIsS2CEnablePacketLog;        // rva=0x00175D41  ("Packet Log S2C [DISABLED]")
};

class AccountServer {           // sizeof=168 (0xA8)
    ServerTemplate<AccountServer,Session> base; // +0x0000 (size 136)
    int32_t   m_logCount;                     // +0x0088
    static AccountServer* instance;           // rva=0x00175D18
    bool      checkSeq;                       // +0x008C   (from <SESSION_MGT CHECK_SEQ>)
    ChattingPacketParserHandler& m_packetParserHandler; // +0x0090
    uint32_t  m_channelLimitMaxUser;           // +0x0098   (default 256)
    uint32_t  m_channelLimitMaxSpeaker;        // +0x009C   (default 24)
    uint32_t  m_openChannelLimitMaxUser;      // +0x00A0   (default 10000)
};

class ChattingPacketParserHandler {  // sizeof=144 (0x90)
    PacketParserHandlerTemplate<Session> base; // +0x0000 (size 24: PacketParserHandler@0 + AutoDestroyWrapper<PacketPool> m_packetPool@+8)
    // -- static config state --
    static uint32_t s_channelBlockingTime;     // rva=0x0016EDBC   // ms
    static int32_t  s_channelPaperingMax;     // rva=0x0016EDEC
    static uint32_t s_channelPaperingTerm;    // rva=0x0016EDFC   // ms
    static bool     s_userPaperEnable;        // rva=0x00175D42
    static uint32_t s_userBlockingTime;       // rva=0x0016EE2C
    static int32_t  s_userPaperingMax;        // rva=0x0016EE3C
    static uint32_t s_userPaperingTerm;       // rva=0x0016EE5C
    static bool     s_tencentExtEnable;       // rva=0x00175D43
    static wchar_t  s_delimiter;              // rva=0x00175D64
    static bool     s_aionLogServerEnable;    // rva=0x00175D61
    static bool     s_logServerEnable;        // rva=0x00175D62
    static bool     s_CheckRoomCreateEnable;  // rva=0x00175D60
    static int32_t  s_tencentMessageCodePage; // rva=0x0016EE74
    static bool     s_spammerProtectEnable;   // rva=0x00175D63
    static bool     s_userSpamReportingEnable;// rva=0x00175D66
    static wchar_t  s_spamReportServerAddress[260]; // rva=0x00175D70
    static uint32_t s_spamReportServerPort;   // rva=0x00175D68
    static wchar_t  s_spamReportGameType[260];     // rva=0x00175F80
    static wchar_t  s_spamReportLocation[260];      // rva=0x00176190
    static uint32_t s_spamRegistrarType;     // rva=0x00175D6C
    static uint32_t s_spamLogSendCount;      // rva=0x00175F78
    static uint32_t s_spamWorkerThreadCount; // rva=0x00175F7C (default 2)
    static int32_t  s_spamQueueMemoryLogEnable; // rva=0x00176188
    static wchar_t  s_tencentSdkVersion[260];   // rva=0x0016F390
    static long     s_processedPackets;          // rva=0x00175D5C (lock inc'd per packet)
    // -- instance state --
    ChatTicketClientManager* m_userSpamManager; // +0x0018
    TwoFishDecrypter*        m_gameDecrypter;   // +0x0020
    std::unique_ptr<CriticalSection> m_decrypterCS; // +0x0028
    char  m_signature[24];                      // +0x0030  "BNS-CHATTING-START"
    char  m_key[65];                             // +0x0048  "0A1B2C3D4E5F6A7B8C9D0E1F3372011F"
    int32_t m_allowedDiffTime;                  // +0x008C  3000 (ms)
};

class Session {                 // sizeof=720 (0x2D0)
    SessionTemplate<Session> base; // +0x0000 (size 80)
        //  SessionTemplate: Timeout@0 (size 40), ReferenceCount@+0x28 (size 16),
        //                  TcpSession* m_session @+0x38, AutoDestroyWrapper<PacketParser> m_parser @+0x40
    uint64_t  gameServerID;                   // +0x0050
    ncUuid    uuid;                           // +0x0058
    wchar_t   chatName[65];                   // +0x0068
    wchar_t   playncName[65];                 // +0x00EA
    uint32_t  gameID;                         // +0x016C
    wchar_t   gameName[65];                   // +0x0170
    int32_t   loginMsgIndex;                  // +0x01F4   // msgIndex of the in-flight login request
    uint32_t  race;                           // +0x01F8
    uint32_t  chattingAvailable;              // +0x01FC   // 1 = may chat
    uint16_t  clientType;                     // +0x0200   // 0=game client, 2=web/gate client
    unsigned long createdTick;                 // +0x0204
    uint32_t  loginSeq;                       // +0x0208
    bool      logged;                         // +0x020C
    uint16_t  seed;                           // +0x020E   // rand16 anti-replay seed
    long      penaltyCount;                    // +0x0210
    unsigned long countStartTick;             // +0x0214
    long      arrivedPacket;                  // +0x0218
    uint32_t  lastChatTime;                   // +0x021C   // user-papering state
    uint32_t  blockedTime;                    // +0x0220   // user-papering block start
    uint8_t   availableCount;                 // +0x0224   // user-papering token bucket
    unsigned long channelLockIndex;           // +0x0228
    static long channelLockIndexCriteria;     // rva=0x001763F0
    static CriticalSection channelLock[256];   // rva=0x0017E980
    Array<unsigned int,unsigned int,1,0> channel; // +0x0230  // joined channel id list
    GuildChannelRequestContainer<GUILD_CHANNEL_CREATE_REQ> m_guildChannelCreateReq; // +0x0240
    GuildChannelRequestContainer<GUILD_CHANNEL_JOIN_REQ>  m_guildChannelJoinReq;   // +0x0288
    // methods: ~Session 0x103C10, ctor 0x103CA0, Disconnect() 0x103F50, Disconnect(int) 0x103EA0,
    //          IsLoggedIn 0x28070, IsValidTraffic 0x280D0, GetChannelSize 0x28160,
    //          AddChannel 0x281E0, RemoveChannel 0x28260, GetChannels 0x6FA0, ClearChannels 0x7080,
    //          AddGuildChannelCreateReq 0x2E7A0, TakeGuildChannelCreateReq 0x3470,
    //          AddGuildChannelJoinReq 0x27FC0, TakeGuildChannelJoinReq 0x34B0
};

class User {                    // sizeof=632 (0x278)
    ncUuid    uuid;              // +0x0000
    wchar_t   chatName[65];      // +0x0010
    wchar_t   playncName[65];    // +0x0092
    uint32_t  gameID;            // +0x0114
    uint64_t  gameServerID;     // +0x0118
    UserGameInfo gameInfo;       // +0x0120  // {chClass u32@0; chGender u8@4; chLevel u32@8; chGuild u32@C; chIsGMaster u8@10; chGDD char[128]@11} size 0x94
    wchar_t   gameName[65];      // +0x01B4
    uint32_t  flag;              // +0x0238   // bit0|bit1 set at login
    unsigned long requestTime;   // +0x023C
    uint32_t  state;             // +0x0240   // 1 = basic info valid
    uint16_t  clientType;        // +0x0244
    uint64_t  dbCharacterID;     // +0x0248   // the "chatId" handed to clients
    std::map<uint64,uint64>* spamTicketMap; // +0x0250
    Array<ncUuid,ncUuid,1,0> waitState;     // +0x0258
    Array<ncUuid,ncUuid,1,0> listener;      // +0x0268
};

class Channel {                 // sizeof=296 (0x128)
    uint32_t channelId;          // +0x0000
    wchar_t  channelName[65];    // +0x0004
    uint32_t race;              // +0x0088   // 0xFFFF = any race
    uint16_t maxMember;         // +0x008C
    uint32_t flags;              // +0x0090   // bit1(0x2)=password protected, bit2(0x4)=guild,
                                          // bit3(0x8)=closed/no-join, bit4(0x10)=exempt from spammer protect,
                                          // bit0(0x1)=non-public marker (isPublic reported = !(flags&1))
    wchar_t  password[17];      // +0x0094
    uint32_t guildId;           // +0x00B8
    ncUuid   opId;              // +0x00C0   // channel operator (creator / first member after op leaves)
    Array<UserInfo,ncUuid,1,0>       banned;  // +0x00D0
    Array<ChannelMember,ncUuid,0,1> member;  // +0x00E0
    ChatGuard chatGuard;        // +0x00F0   // {uint32 index@0; uint32 chatTimeLog[10]@4} size 0x2C
    uint32_t voiceState;        // +0x011C   // 2 = voice room active (relay)
    bool     broadcast;         // +0x0120   // must be true for normal channel chat
    // methods: ctor 0x2E8C0, SetKey 0x3A540, GetMembers 0x7F00, GetBannedList 0x28520, CanDelete 0x7EC0
};

class ChannelMember {           // sizeof=40 (0x28)
    ncUuid   uuid;              // +0x0000
    uint8_t  paperingCount;     // +0x0010  (unused by final algorithm; superseded by availableCount)
    uint32_t lastChatTime;      // +0x0014
    uint32_t blockedTime;       // +0x0018
    uint32_t blockedTimeByGM;   // +0x001C
    uint32_t blockingTimeByGM;  // +0x0020
    uint8_t  availableCount;    // +0x0024  // token bucket for channel papering
};

class UserInfo {                // sizeof=152 (0x98)
    ncUuid  m_uuid;             // +0x0000
    wchar_t m_chatName[65];     // +0x0010
};

class ncUuid {                  // sizeof=16 (0x10)
    uint64_t m_serverId;       // +0x0000   // gameServerID
    uint64_t m_userId;          // +0x0008   // gameUserID (a.k.a. dbCharacterID/chatId context)
    // ops: IsZero 0x6DC0, operator== 0x2CB0, operator!= 0x6E80, GetHexString(int len, wchar_t* out) 0x2CF0
};

struct MemberInfo {            // sizeof=32 (0x20)  (voice relay room members)
    ncUuid  userId;             // +0x0000
    uint8_t* authKey;           // +0x0010
    int32_t mute;               // +0x0018
};

struct Job {                    // sizeof=48 (0x30)  (async control-server job)
    uint32_t m_jobId;           // +0x0000
    int32_t  m_msgIndex;        // +0x0004
    ncUuid   m_reqUser;         // +0x0008
    uint32_t m_channelId;       // +0x0018
    int32_t  m_reqType;         // +0x001C
    unsigned long m_reqTime;    // +0x0020
    int32_t  m_transportType;   // +0x0024
    uint32_t m_maxSpeaker;      // +0x0028
    int32_t  m_muteType;        // +0x002C
};

class ChannelChattingArgs {     // sizeof=32 (0x20)
    int32_t  m_gameId;          // +0x0000
    uint32_t m_channelId;       // +0x0004
    ncUuid   m_uuid;            // +0x0008
    wchar_t* m_msgHeader;       // +0x0018
};
```

### 2.2 Registry containers

```cpp
class UserCache {               // sizeof=112 (0x70)
    std::map<ncUuid, User*>            userMap;    // +0x0000
    std::map<std::wstring, ncUuid>     userNameMap;// +0x0020   // chatName -> uuid
    CriticalSection cs;                       // +0x0040
    // AddAndLock(uuid, chatName, bool* added) 0x7760, FindAndLock(ncUuid) 0x7A80,
    // FindAndLock(const wchar_t* chatName) 0x7C80, GetUser 0x7490, GetUserId 0x7500,
    // Remove/RemoveUser/RemoveUserId, Unlock(uuid) 0x7C30
};

class SessionMng {              // sizeof=112 (0x70)
    Hash<SessionWrapper,ncUuid,1666727,12000,0,0,wchar_t const*> hash; // +0x0000 (key=uuid)
    long nSessionObject;        // +0x0068
    // FindFromUuid(uuid, ScopeSession&) 0x3670, FindAndLock(uuid) 0x7140, Add 0x103B10, Remove 0x103960
};

class LoginReqSessionMng {      // sizeof=104 (0x68)
    Hash<SessionWrapper,ncUuid,1666727,12000,0,0,wchar_t const*> hash; // +0x0000 (key=uuid)
    // FindAndLock(uuid) 0x3710, AddAndLock(uuid, Session*, bool*) 0x282E0, Remove(uuid,int) 0x3780, Unlock 0x37D0
};

class Directory {               // sizeof=104 (0x68)
    Hash<DirEntry,ncUuid,4369061,12000,0,0,wchar_t const*> hash; // +0x0000
    // DirEntry { ncUuid uuid@0; DirOnline online@10; unsigned long accessTime@14 }
    // SetOnline(uuid, DirOnline) 0x104030, RemoveEntry 0x103F80, AddAndLock 0x301A0
};

class ChannelMng {              // sizeof=408 (0x198)
    static uint32_t seq;                       // rva=0x00175510  (channelId counter)
    SuffixTree suffxTree;                       // +0x0000  (channel-name search tree, all channels)
    CriticalSection csSuffixTree;               // +0x0030
    Hash<Channel,unsigned int,1666727,12000,0,1,wchar_t const*> hash; // +0x0060 (key=channelId, hash2=channelName)
    uint32_t channelCreated;                   // +0x00C8
    uint32_t channelDestroyed;                 // +0x00CC
    uint32_t channelChatting;                  // +0x00D0
    bool     channelBroadcast;                 // +0x00D4
    CriticalSection csBroadcast;               // +0x00D8
    CriticalSection csChannelList;             // +0x0108
    SuffixTree openChannelSuffixTree;           // +0x0138  (open/public channels only)
    CriticalSection csOpenChannelSuffixTree;   // +0x0168
    // FindAndLock(wchar_t* name) 0x28630, FindAndLock(uint channelId) 0x7F90,
    // AddAndLock(name,isPublic,bool*) 0x2EA00 / AddAndLock(id,name,bool*) 0x493E0 / AddAndLock2 0x2EAE0,
    // CreateChannelId() 0x2EBD0 (returns seq++), Remove(channelId) 0x28680, Unlock 0x7FE0,
    // GetOpenChannelList 0x102490, Search(pattern, Array<uint>&) 0x1023F0, SetChannelPublic 0x1029A0
};
// Hash<T,K,H1,BUCKETS,LOCKMODE,USEKEY2,KEY2TYPE>: 12000 buckets, striped locking; SuffixTree:
// {wchar_t* pattern@0; Array<uint> index@8; SuffixTree *l,*r,*next} — incremental name search.
```

`ServerTemplate<AccountServer,Session>` (size 136) provides: listener socket, `MAX_SESSIONS`, `CONNECT_SESSION_COUNT`, packet buffers, `GetPacketParserHandler()`, `GetPacketPool()`, `DisconnectSessionHandler` (rva `0x000F5250`) and the `StartServiceW` virtual.

---

## 3. Packet dispatch pipeline

### 3.1 `ChattingPacketParserHandler::ProcessPacket(Session*, char* buf, int len)` (rva `0x000E6250`, disasm:L259172‑259705)

```
s_processedPackets++                                  (lock inc, disasm:L259190)
ScopeSession scope(session)                           // reference-counted session guard
type = (int16)buf[+2]                                 // packet type
accountServer = AccountServer::GetInstance()

if (session->uuid.IsZero()) {                         // ---- not logged in yet ----
    if (type == 0x4030)  return Prerecv_C2S_VERSION_INFO(session, buf)      // disasm:L259224
    if (type == 0x4006)  return Prerecv_C2S_NP_LOGIN(session, buf)          // disasm:L259240
    if (type == 0x4005)  return Prerecv_C2S_SIGNATURE_LOGIN(session, buf)  // disasm:L259253
    // any other type on an anonymous session:
    //   if (ret != 0) log "..." (0x140129AB0);
    //   if (session->clientType == 2) GateServer::RemoveSessionInGate(session)
    //   else session->vftable->Disconnect()  [slot +8]
    //   return                                                        // session dropped
}

if (type == 0x4006 || type == 0x4005) {               // login retry while logged: drop + log
    ... GateServer::RemoveSessionInGate / Disconnect ... return
}

if (!session->logged (+0x20C)) {                      // uuid set but auth pending
    if (type == 0x00FF) goto valid;                   // 0xFF = keep-alive probe, always allowed
    // otherwise: drop session like above (Disconnect / RemoveSessionInGate) + log 0x140129128
}

valid:
if (AccountServer::GetCheckSeq()) {                   // CHECK_SEQ (config=false)
    if (buf->seq == rand16(session->seed)) { session->seed = buf->seq; goto stage2; }
    // wrong seq: drop session + log 0x140129388; return
} else goto stage2

stage2:
session->IsValidTraffic()                             // penalty accounting (disasm:L259620)
if (type == 0x00FF) { session->IsLoggedIn(); return; } // keep-alive: just touches the session
if (PreprocessMessage(session, buf)) { session->IsLoggedIn(); return; } // rate-limit drop
ret = HandleMessage(session, type, buf)
if (ret == 1) {                                       // unknown packet type
    log (level 8, string 0x140129428); if (clientType==2) RemoveSessionInGate else Disconnect
}
LogState()                                            // periodic state counters
```

Keep-alive: there is **no dedicated C2S_KEEP_ALIVE handler**; clients send type `0x00FF` which the pipeline treats as a session-liveness ping (allowed pre-login and post-login; calls `Session::IsLoggedIn()` which refreshes the timeout). `AccountServer::KeepAlive` (rva `0x000F2260`) is the server-side watchdog ping.

### 3.2 `PreprocessMessage(Session*, buf)` (rva `0x000E45D0`, disasm:L257233‑257342)
Type-keyed pre-checks (return `true` = drop the packet and count it as a penalty):

| type | preprocessor |
|------|--------------|
| 0x400B | `Preprocess_C2S_CREATE_CHANNEL` |
| 0x4032 | `Preprocess_C2S_CREATE_AND_JOIN_CHANNEL` |
| 0x4022 | `Preprocess_C2S_SEARCH_CHANNEL` |
| 0x400D | `Preprocess_C2S_JOIN_CHANNEL` |
| 0x4010 | `Preprocess_C2S_JOIN_OPEN_CHANNEL` |
| 0x4014 | `Preprocess_C2S_GET_CHANNEL_MEMBER` |
| 0x4016 | `Preprocess_C2S_GET_CHANNEL_BANNED_MEMBER` |
| 0x0018 | `Preprocess_C2S_CHANNEL_CHATTING` |
| 0x002F | `Preprocess_C2S_CHANNEL_CHATTING_EX` |
| 0x401B | `Preprocess_C2S_BAN_FROM_CHANNEL` |
| 0x4024 | `Preprocess_C2S_CHANGE_CHANNEL_OPERATOR` |
| 0x4027 | `Preprocess_C2S_CHANGE_CHANNEL_PROPERTY` |

These implement per-session request throttling via `Session::IsValidTraffic` / `penaltyCount` (`Preprocess_C2S_CHANNEL_CHATTING` rva `0x000E33D0`, len 0xF0, checks `Session::channelLockIndex`/`arrivedPacket` window).

### 3.3 `HandleMessage(Session*, type, buf)` (rva `0x000E5C90`, disasm:L258793‑259068)
Full dispatch table (type → handler); returns 1 for unknown:

```
0x0012 → Recv_C2S_LEAVE_CHANNEL          0x0018 → Recv_C2S_CHANNEL_CHATTING
0x002C → Recv_C2S_SET_USER_GAME_INFO     0x002F → Recv_C2S_CHANNEL_CHATTING_EX
0x00FF → (no-op, result 0)               0x4901 → Recv_C2S_ACTIVATE_VOICECHAT
0x4003 → Recv_C2S_GET_CHAT_ID_FROM_GLOBAL
0x4005 → Recv_C2S_SIGNATURE_LOGIN       0x4006 → Recv_C2S_NP_LOGIN
0x4007 → Recv_C2S_WEB_LOGOUT            0x400B → Recv_C2S_CREATE_CHANNEL
0x400D → Recv_C2S_JOIN_CHANNEL           0x4010 → Recv_C2S_JOIN_OPEN_CHANNEL
0x4014 → Recv_C2S_GET_CHANNEL_MEMBER     0x4016 → Recv_C2S_GET_CHANNEL_BANNED_MEMBER
0x401B → Recv_C2S_BAN_FROM_CHANNEL       0x4020 → Recv_C2S_UNBAN_FROM_CHANNEL
0x4022 → Recv_C2S_SEARCH_CHANNEL         0x4024 → Recv_C2S_CHANGE_CHANNEL_OPERATOR
0x4027 → Recv_C2S_CHANGE_CHANNEL_PROPERTY
0x402A → Recv_C2S_GET_USER_GAME_INFO     0x402D → Recv_C2S_GET_CHAT_SERVER_ADDR
0x4032 → Recv_C2S_CREATE_AND_JOIN_CHANNEL
0x4034 → Recv_C2S_SPAMMER_REGIST
0x4904 → Recv_C2S_DEACTIVATE_VOICECHAT   0x4907 → Recv_C2S_START_VOICECHAT
0x4910 → Recv_C2S_STOP_VOICECHAT          0x4913 → Recv_C2S_MUTE_USER
0x4916 → Recv_C2S_UNMUTE_USER             0x4919 → Recv_C2S_CHANGE_VOICECHAT_PROPERTY
0x4901 → Recv_C2S_ACTIVATE_VOICECHAT
default → return 1
```

(The `packet_dispatch_map.txt` entries that demangle to `ScopeSession::ScopeSession` are jump-table stub slots, not handlers.)

---

## 4. LOGIN FLOW

### 4.1 Signature login — client → ChatServer

`Prerecv_C2S_SIGNATURE_LOGIN` (rva `0x000E4A40`, disasm:L257540‑257741):

```
LogC2SRecv(...)                                       // "Recv C2S_SIGNATURE_LOGIN:uuid(s,u),session(p)"
ReadPacket_C2S_SIGNATURE_LOGIN pkt; if (!pkt.Read(buf)) return 1;   // parse fail: no reply
uuid = ncUuid(pkt.gameServerID /*+0x20*/, pkt.gameUserID /*+0x28*/)
Log uuid hex
if (pkt.encryptedDataLen /*+0x50*/ != 0x40 || pkt.encryptedData /*+0x48*/ == NULL) {
    log "..." (0x14012C8D0, level 8)                                  // disasm:L257640
    return Send_S2C_LOGIN_RESULT(session, pkt.msgIndex /*+0x0C*/, 0xFFF)   // 4095 malformed
}
err = IsValidSignature(this, pkt)
if (err == 0)
    return PreprocessLogin<ReadPacket_C2S_SIGNATURE_LOGIN>(session, uuid, uuidHex, pkt)
log "..." (0x14012C958 with err)                                    // disasm:L257713
return Send_S2C_LOGIN_RESULT(session, pkt.msgIndex, err)
```

`IsValidSignature(handler, pkt)` (free function, rva `0x000D3790`, disasm:L238267‑238376) — **the key/signature check**:

```
char dec[0x40]; dec[0]=0; memset(dec+4…)        // 64-byte plaintext buffer
{   ScopeLock lock(handler->GetGameDecrypterCS());
    n = handler->Decrypt(pkt->encryptedData, dec)        // TwoFish decrypt under m_key (hex string parsed to 16 bytes)
}                                                       // disasm:L238303
if (n != 0x200)                       return 0x32D;     // 813 decrypt failed
if (dec+0x00 (u32) != pkt->gameID)          return 0x324;  // 804 gameID mismatch
if (dec+0x04 (u64) != pkt->gameServerID)    return 0x325;  // 805 serverID mismatch
if (dec+0x0C (u64) != pkt->gameUserID)      return 0x323;  // 803 userID mismatch
if (strcmp(handler->m_signature, dec+0x14 /*char[24]: "BNS-CHATTING-START"*/) != 0)
                                         return 0x32E;     // 814 signature mismatch
now = time(NULL)
t = dec+0x20 (int32, client unix time)                       // disasm:L238347
diff = abs(now - t)
if (diff > handler->m_allowedDiffTime /*3000 s*/) return 0x32F; // 815 time skew
return 0                                                    // valid
```

Plaintext layout of the 64-byte TwoFish blob (key `0A1B2C3D4E5F6A7B8C9D0E1F3372011F`):
```
+0x00 u32  gameID        +0x04 u64 gameServerID
+0x0C u64 gameUserID     +0x14 char[24] "BNS-CHATTING-START"
+0x20 i32 unix timestamp (must be within ALLOWED_DIFFTIME=3000 seconds)
```
`Prerecv` failure codes: **0xFFF (4095)** no/short encrypted blob; **0x323 (803)**, **0x324 (804)**, **0x325 (805)** field mismatches; **0x32D (813)** decrypt error; **0x32E (814)** signature; **0x32F (815)** time skew.

`PreprocessLogin<ReadPacket_C2S_SIGNATURE_LOGIN>` (rva `0x0002C3F0`, disasm:L44117‑44311):

```
if (!session->GetHandle()) { log; return 0; }                    // dead TcpSession
err = IsValidChatName(pkt.chatName /*+0x38*/)                     // free fn rva 0x000D29D0:
     //   NULL/empty name           -> 0xFFF (4095)
     //   wcslen(name) > 64         -> 0x6E  (110)
if (err != 0) return Send_S2C_LOGIN_RESULT(session, pkt.msgIndex, err)
if (AccountServer::CheckDoubleLogin(pkt.chatName, uuid, session->clientType /*+0x200*/))
    return Send_S2C_LOGIN_RESULT(session, pkt.msgIndex, 0x6A)     // 106 double login
// -- success path: cache login info on the session (all fields) --
session->uuid        (+0x58)  = uuid
session->gameID      (+0x16C) = pkt.gameID      (+0x18)
session->gameServerID(+0x50)  = pkt.gameServerID (+0x20)
wcscpy_s(session->chatName   (+0x68),  0x41, pkt.chatName    (+0x38))
wcscpy_s(session->playncName (+0xEA), 0x41, pkt.playncName  (+0x40))
wcscpy_s(session->gameName   (+0x170),0x41, pkt.gameName     (+0x10))
session->loginMsgIndex(+0x1F4) = pkt.msgIndex  (+0x0C)
return 0        // NOTE: no S2C yet — wait for the game server to authenticate
```

### 4.2 Signature login — ChatServer → GameServer, and completion

`Recv_C2S_SIGNATURE_LOGIN` (rva `0x000DB060`, disasm:L247030‑247133): after the log line `Recv C2S_SIGNATURE_LOGIN:...` and a successful `ReadPacket_C2S_SIGNATURE_LOGIN::Read`, calls:

```
SendAuthenticationToGameServer(session, pkt.chatName)
```

`SendAuthenticationToGameServer(Session*, wchar_t* chatName)` (rva `0x000DAE90`, disasm:L246875‑246915):
```
if (session == NULL || chatName == NULL) return 0
ok = A2GServer::RequestAuthentication(session->gameServerID /*+0x50*/, session->uuid, chatName)
     // sends WritePacket_A2G_AUTHENTICATE_USER (0x4003) on the A2G link (port 10254)
if (!ok)
    Send_S2C_LOGIN_RESULT(session, session->loginMsgIndex, 0x3E8)   // 1000: no game server connected
return 0
```
The observed log for this path:
```
Recv C2S_SIGNATURE_LOGIN:uuid(7801,281474976710660),session(000000006CAF0C80)
ProcessPacket's loginReqSessionMng added: session(...), clientType(0)
in Recv_C2S_SIGNATURE_LOGIN : session(...), uuid(7801,281474976710660)
Send S2C_LOGIN_RESULT:uuid(7801,281474976710660),session(...),result(1000)     ← A2G down
Disconnect Client:uuid(7801,281474976710660),session(...)
loginReqSessionMng->FindAndLock try (uuid:7801,281474976710660)
loginReqSessionMng->FindAndLock success and remove (uuid:...)
sessionMng->FindAndLock try (uuid:...)
```

**Login completion** arrives on the A2G channel as `ReadPacket_G2A_AUTHENTICATE_USER_RESULT` (handler disasm:L280540‑280637):
```
session = LoginReqSessionMng::FindAndLock(pkt.uuid)     // by uuid
if (!session) { log (0x140138E80); return 0; }          // "…not found" (stale)
LoginReqSessionMng::Remove(uuid, 1); Unlock(uuid)
AccountServer::AuthenticateUserResult(session, pkt.result, pkt.race, pkt.chattingAvailable,
                                      pkt.dbCharacterID, <2nd u64>)
ReferenceCount::Release(session)
```

`AccountServer::AuthenticateUserResult(Session*, uint result, uint race, uint chattingAvailable, uint64 dbCharacterID, uint64 _)` (rva `0x000F55B0`, disasm:L277159‑277458):

```
if (result != 0)                                            // game server rejected
    return Send_S2C_LOGIN_RESULT(session, session->loginMsgIndex, result)      // propagate code
if (AccountServer::CheckDoubleLogin(session->chatName, session->uuid, session->clientType))
    return Send_S2C_LOGIN_RESULT(session, session->loginMsgIndex, 0x6A)       // 106
session->logged            (+0x20C) = true
session->race             (+0x1F8) = race
session->chattingAvailable(+0x1FC) = chattingAvailable
user = UserCache::AddAndLock(session->uuid, session->chatName, &added)
if (!user)
    return Send_S2C_LOGIN_RESULT(session, session->loginMsgIndex, 0x3E8)      // 1000 cache failure (returns false)
user->state      (+0x240) = 1
user->flag       (+0x238) |= 1;  |= 2
user->clientType (+0x244) = session->clientType
user->gameID     (+0x114) = session->gameID
user->gameServerID(+0x118) = session->gameServerID
wcscpy_s(user->playncName (+0x92),  session->playncName)
wcscpy_s(user->gameName   (+0x1B4), session->gameName)
user->dbCharacterID(+0x248) = dbCharacterID
log "..." (0x1401364C8, level 9)
return true
```
The **final** `S2C_LOGIN_RESULT` (type `0x4002`) is emitted by the success path in `Send_S2C_LOGIN_RESULT(Session*, int msgIndex, int result)` (rva `0x000D9890`): `{msgIndex; result(=0); nextSeed}` where `nextSeed = rand16(session->seed)` (an anti-replay seed for the session; `WritePacket_S2C_LOGIN_RESULT` = `{uint32 msgIndex; uint16 result; uint16 nextSeed}`, rva `0x000210A0`).

### 4.3 NP (playNC web) login — client → WebGate

`Prerecv_C2S_NP_LOGIN` (rva `0x000E4810`, disasm:L257384‑257530):
```
LogC2SRecv("Recv C2S_NP_LOGIN…")
pkt = ReadPacket_C2S_NP_LOGIN::Read;  fail → return 1
uuid = ncUuid(pkt.gameServerID, pkt.gameUserID)
session->clientType (+0x200) = pkt.clientType   // NOTE: set before PreprocessLogin
if (session->clientType == 2)
    GateServer::GetInstance()->RegisterSessionInGate(uuid, session)   // web/gate session
PreprocessLogin<ReadPacket_C2S_NP_LOGIN>(session, uuid, uuidHex, pkt)
    // identical checks: GetHandle, IsValidChatName(pkt.chatName@+0x30),
    // CheckDoubleLogin -> 0x6A, then same session-field caching
    //   (chatName@+0x30, playncName@+0x38, gameName@+0x10, gameID@+0x18,
    //    gameServerID@+0x20, msgIndex@+0x0C)
```

`Recv_C2S_NP_LOGIN` (rva `0x000DAF30`, disasm:L246934‑247029):
```
LogC2SRecv(...)
pkt.Read(buf); fail → log + return 1
return SendAuthenticationToWebGate(session, pkt.authnToken /*+0x48*/, pkt.clientIp /*+0x50*/)
```

`SendAuthenticationToWebGate(Session*, char* authnToken, char* clientIp)` (rva `0x000DADF0`, disasm:L246817‑246857):
```
if (session == NULL || authnToken == NULL) return 0
ok = WebGateClient::SendLoginToken(session->uuid, authnToken, clientIp)
     // NP_AUTHENTICATION via WebGate at <WEB_GATE IP:PORT> (127.0.0.1:6601, 2 sessions)
if (!ok)
    Send_S2C_LOGIN_RESULT(session, session->loginMsgIndex, 0x3E8)   // 1000 webgate down
return 0
```
WebGate's answer comes back on the WebGate client connection; on success it follows the same `AuthenticateUserResult` path (2nd call site disasm:L290270 inside the WebGate handler), producing `S2C_LOGIN_RESULT` with `result=0`.

### 4.4 Other login-related packets
- `Recv_C2S_WEB_LOGOUT` (rva `0x000D34A0`, len 0x63, disasm:L238041): reads `{gameServerId, gameUserId}`, tears the session down (used by the web clientType=2 flow).
- `Recv_C2S_VERSION_INFO` → `Prerecv_C2S_VERSION_INFO` (rva `0x000DB210`, len 0x1B4) → `Send_S2C_VERSION_INFO_RESULT` (type `0x4031`, `{uint32 msgIndex; uint16 result}`).
- GM login goes through the **ManagementServer** port (10261), not the AccountServer; `WritePacket_S2C_GM_LOGIN_RESULT` (type `0x4802`) plus GM packets `0x4804..0x481C` (READY_CHATID, GET_CHATID, LOGIN_STATES_BY_CHATID/CHATNAME, REQUEST_KICK, DESTROY_CHANNEL, SEARCH_CHANNEL_BY_GM, SEARCH_JOINNED_CHANNEL, CHANGE_CHANNEL_OPERATOR_BY_GM, GET_SIGNATURE_KEY_RANGE, CHANNEL_CHATTING_BY_GM(_FAILED), BLOCK_USER_BY_GM, SET_OPEN_CHANNEL_BROADCAST) — all handled via `ManagementServer::commandQueue` (static, rva next to `ManagementServer::m_sessionMap`) and `ManagementServer::GetNewGmUid()` (rva `0x00037AE0`). `AccountServer::KickUser(wchar_t* chatName)` (rva `0x000F4690`) and `AccountServer::ChangeChattingAvailable(wchar_t* chatName, int)` (rva `0x000F2550`) are the GM-triggered entry points.

### 4.5 Result code table for login
| code | meaning |
|------|---------|
| 0 | success (S2C_LOGIN_RESULT with nextSeed) |
| 0x6A (106) | double login (same chatName+uuid already online) |
| 0x3E8 (1000) | internal failure: A2G/WebGate/UserCache unavailable |
| 0xFFF (4095) | malformed packet / NULL-empty chatName |
| 0x6E (110) | chatName longer than 64 chars |
| 0x323/0x324/0x325 (803/804/805) | decrypted userID/gameID/serverID mismatch |
| 0x32D (813) | TwoFish decrypt failed (wrong key) |
| 0x32E (814) | SIGNATURE mismatch ("BNS-CHATTING-START") |
| 0x32F (815) | client timestamp outside ALLOWED_DIFFTIME (3000 s) |
| other | propagated game-server auth rejection code |

---

## 5. ChatId issuance & chat-server address

### 5.1 `Recv_C2S_GET_CHAT_ID_FROM_GLOBAL` (type 0x4003, rva `0x000D6120`, disasm:L241316‑241423)
```
LogC2SRecv(...)
ReadPacket_C2S_GET_CHAT_ID_FROM_GLOBAL pkt  // {msgIndex, gameServerID, gameUserID, chatName}
if (!pkt.Read(buf)) { log; return 1; }
WritePacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT out;   // {uint32 msgIndex; uint16 result; uint64 gameUserId}
out.msgIndex = pkt.msgIndex
user = UserCache::FindAndLock(pkt.chatName)      // by chatName
if (user) {
    out.result    = 0
    out.gameUserId = user->dbCharacterID (+0x248)   // "chatId" == DB character id
    UserCache::Unlock(user->uuid)
} else {
    out.result = 0x66                              // 102: user not online/unknown
}
Send_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT(session, out)     // S2C type 0x4004
```

### 5.2 `Recv_C2S_GET_CHAT_SERVER_ADDR` (type 0x402D, rva `0x000DAC00`, disasm:L246671‑246795)
```
ReadPacket_C2S_GET_CHAT_SERVER_ADDR pkt   // {msgIndex, gameID, gameServerID}
if (!pkt.Read(buf)) { log; return 1; }
int port = 0
ok = ChannelChattingServerIpListContainer::GetInstance()
        .GetServerAddressAndPort(pkt.gameID, pkt.gameServerID, ipBuf[0x40], 0x3F, &port, PortType)
WritePacket_S2C_GET_CHAT_SERVER_ADDR_RESULT out    // {msgIndex; _P_String ip; uint32 port; uint16 result}
out.msgIndex = pkt.msgIndex
out.result = ok ? 0 : 0x334        // 820: no server address for (gameID, gameServerID)
if (ok) { out.ip = ipBuf; out.port = port } else { out.ip=""; out.port=0 }
Send_S2C_GET_CHAT_SERVER_ADDR_RESULT(session, out)  // S2C type 0x402E
```
The list source is `ChatServerList_Server.xml` / `<CHAT_SERVER_LIST LIST_FILE>` (or the WEB_SERVER URL when enabled).

---

## 6. CHANNEL CREATE / JOIN / LEAVE

### 6.1 `Recv_C2S_JOIN_CHANNEL` (type 0x400D, rva `0x000DD5C0`, disasm:L249599‑249685)
```
LogC2SRecv(...)
ReadPacket_C2S_JOIN_CHANNEL pkt   // {msgIndex, gameServerId, gameUserId, channelName, password}
if (!pkt.Read(buf)) { log; return 1; }
ScopeSession scope(session)
return ProcessJoin(session, pkt.channelName, pkt.password, pkt.msgIndex, 0x400D /*msgType*/, true)
```

### 6.2 `Recv_C2S_JOIN_OPEN_CHANNEL` (type 0x4010, rva `0x000E2800`, len 0x620, disasm:L255144)
Same skeleton with `ReadPacket_C2S_JOIN_OPEN_CHANNEL` `{msgIndex, gameServerId, gameUserId, channelName, race}`; validates the open-channel (public) path: finds/creates via `ChannelMng::AddAndLock2/AddAndLock(name,isPublic=1)`, enforces `AccountServer::GetOpenChannelMaxUserLimit()` (default 10000), then follows ProcessJoin's success logic and answers with `Send_S2C_JOIN_OPEN_CHANNEL_RESULT` (type 0x4011: `{uint32 msgIndex; uint16 result; uint32 channelId}`).

### 6.3 `ProcessJoin(Session*, const wchar_t* channelName, const wchar_t* password, int msgIndex, int msgType, bool fromUser)` (rva `0x000DC3A0`, disasm:L248391‑249370)

```
ScopeSession scope(session)
Array<ncUuid> emptyMembers
channel = ChannelMng::FindAndLock(channelName)          // by NAME
if (!channel) {
    log (0x14012AC90, code 0x2BC)
    if (msgType == 0x4032)
        Send_S2C_CREATE_AND_JOIN_CHANNEL_RESULT(session, msgIndex, 0x2BC /*700*/, 0,0,NULL,0, zero, empty)
    else
        Send_S2C_JOIN_CHANNEL_RESULT(session, msgIndex, 0x2BC, 0,0,NULL,0, zero, empty)
    return
}
channelId = channel->channelId

// --- guild channels ---
if (session->clientType == 0 && (channel->flags & 0x4) && fromUser) {      // disasm:L248561-248587
    ChannelMng::Unlock(channelId)
    Session::AddGuildChannelJoinReq(channelName, password, msgIndex, msgType)
    ok = A2GServer::RequestGuildAuthentication(session->gameServerID, session->uuid, channelName, /*type*/ 4)
    if (ok) return 0                       // async; G2A_AUTHENTICATE_GUILD_RESULT will call
                                            // ChattingPacketParserHandler::JoinGuildChannel (rva 0x000DD2D0)
                                            //  -> JoinExistChannel(uuid, req.channelName, req.password,
                                            //     req.msgId, req.msgType, /*fromUser=*/false)
    Session::TakeGuildChannelJoinReq(channelName, &req)                   // disasm:L248635
    Send_..._RESULT(session, msgIndex, 0x38F /*911: guild auth unavailable*/, …)
    return
}

// --- closed channel ---
if (channel->flags & 0x8) {                                                // disasm:L248730
    ChannelMng::Unlock(channelId); log (level 4, 0x140129578)
    Send_S2C_JOIN_CHANNEL_RESULT(session, msgIndex, 0x2CD /*717*/, …); return
}

// --- normal join ---
rc = JoinChannel(channel, session->uuid, session->race /*+0x1F8*/, password)   // free fn, see below
if (rc != 0 && rc != 0x2C2) {                       // 0x2C2 "already member" treated as OK
    ChannelMng::Unlock(channelId)
    log (0x14012AD00, rc, channelName)
    if (msgType == 0x4032) Send_S2C_CREATE_AND_JOIN_CHANNEL_RESULT(session, msgIndex, rc, …)
    else                   Send_S2C_JOIN_CHANNEL_RESULT(session, msgIndex, rc, …)
    return
}

// --- success path (0xDCC5E) ---
sess2 = SessionMng::FindAndLock(session->uuid)
if (sess2) { Session::AddChannel(channelId); SessionMng::Unlock(uuid) }
else {   // session died between checks
    b1=b2=false
    LeaveChannel(channel, session->uuid, &b1, &b2)      // free fn
    if (b2) ChannelMng::Remove(channelId)               // channel became empty
    ChannelMng::Unlock(channelId)
    return 4
}
voiceState = channel->voiceState; flags = channel->flags; maxMember = channel->maxMember
password2  = channel->password; opId = channel->opId
members    = all channel->member uuids
ChannelMng::Unlock(channelId)
isPublic = (flags & 1) ? 0 : 1
if (msgType == 0x4032)
    Send_S2C_CREATE_AND_JOIN_CHANNEL_RESULT(session, msgIndex, rc, channelId, isPublic,
                                             password2, maxMember, opId, members)
else
    Send_S2C_JOIN_CHANNEL_RESULT(session, msgIndex, rc, channelId, isPublic,
                                  password2, maxMember, opId, members)
if (rc == 0)
    BroadcastUserJoinedChannel(channelId, flags, members, session->uuid, false)   // S2C 0x000F per member
if (channel->voiceState == 2) {                    // voice room active: re-sync relay state
    RelayClientAgent::GET_ROOM_INFO(channelId, &a,&b,&c)
    if (ok) Send_S2C_VOICECHAT_ACTIVATED(session, channelId, c, channelId…, b, a)
    RelayClientAgent::GET_MEMBERS(channelId, map<uid,MemberInfo>)
    for each member: Send_S2C_VOICECHAT_STARTED(session, channelId, memberUuid, uid, mute)
}
return 0
```

`Send_S2C_JOIN_CHANNEL_RESULT` / `Send_S2C_CREATE_AND_JOIN_CHANNEL_RESULT` payload (S2C `0x400E` / `0x4033`):
```
{uint32 msgIndex; uint16 result; uint32 channelId; uint8 isPublic;
 _P_String password; uint16 maxMember; uint64 opGameUserId;
 uint16 memberCount; per-member {uint64 gameUserId; _P_String chatName}}
```

### 6.4 `JoinChannel(Channel*, ncUuid uuid, uint race, const wchar_t* password)` (free fn, rva `0x00102830`, disasm:L292401‑292491)

```
if (channel->member.Find(uuid))            return 0x2C2;   // 706 already a member
if (channel->banned.Find(uuid))            return 0x2C3;   // 707 banned from channel
if (channel->member.GetSize() >= channel->maxMember)  return 0x2C7;  // 711 channel full
if ((channel->flags & 0x2) && password != NULL
     && wcscmp(channel->password, password) != 0)       return 0x2BF;  // 703 wrong password
if (race != 0xFFFF && channel->race != race)            return 0x2BD;  // 701 race mismatch
channel->member.Add(uuid, NULL)
return 0
```

### 6.5 `Recv_C2S_CREATE_CHANNEL` (type 0x400B, rva `0x000E57D0`, disasm:L258465‑258764)

```
LogC2SRecv(...)
ReadPacket_C2S_CREATE_CHANNEL pkt    // {msgIndex, gameServerId, gameUserId, channelName,
                                      //  isPublic, isVoice, isGuild, race, password, maxMember}
if (!pkt.Read(buf)) { log; return 1; }
// race gate:
if (pkt.race == 0x63)                                   // 99 reserved -> reject
    → Send_S2C_CREATE_CHANNEL_RESULT(session, pkt.msgIndex, 0x2BD /*701*/, 0)
if (session->race != 0xFFFF && pkt.race != session->race)
    → Send_S2C_CREATE_CHANNEL_RESULT(session, pkt.msgIndex, 0x2BD, 0)
// Tencent room-create spam gate:
if (s_tencentExtEnable && s_CheckRoomCreateEnable) {
    UicReqRoomCreate req(session, 0x400B, session->clientType, pkt.msgIndex, pkt.gameServerId,
                         pkt.gameUserId, pkt.channelName, pkt.isPublic, pkt.isVoice, pkt.isGuild,
                         pkt.race, pkt.password, pkt.maxMember)
    return ProcessUICCreateChannel(&req)     // rva 0x000E4D50, disasm:L257762:
        //  validates via UicClient::Notify / NotifyExtName (TSS SDK), on failure or
        //  name empty -> Send_..._RESULT(..., 0x2BD, ...);  on success falls through
}
// name availability:
channel = ChannelMng::FindAndLock(pkt.channelName)
if (channel) {   // name taken
    ChannelMng::Unlock(channel->channelId); log (0x14012A830)
    return Send_S2C_CREATE_CHANNEL_RESULT(session, pkt.msgIndex, 0x2C1 /*705 name exists*/, 0)
}
// available: delegate to the control (management) plane:
return ControlClient::CREATE_CHANNEL(session->uuid, pkt.channelName, pkt.isPublic, pkt.isVoice,
                                     pkt.password, pkt.msgIndex, pkt.gameServerId, pkt.gameUserId,
                                     pkt.race, session->clientType)
```
`S2C_CREATE_CHANNEL_RESULT` (type 0x400C) = `{uint32 msgIndex; uint16 result; uint32 channelId}`. The actual `ChannelMng::AddAndLock` + `CreateChannelId()` (monotonic `seq++`, rva `0x0002EBD0`) happens in the control-plane worker (the `Job` struct above; result returns asynchronously to the requester via `AccountServer::Send_S2C_CREATE_CHANNEL_RESULT(ncUuid, result, channelId)` rva `0x000F4130`, which resolves the session by uuid and sends `0x400C`).

`Recv_C2S_CREATE_AND_JOIN_CHANNEL` (type 0x4032, rva `0x000E51D0`, disasm:L258061) mirrors the create checks above and then performs the join inline (success path uses `Send_S2C_CREATE_AND_JOIN_CHANNEL_RESULT` type `0x4033`), i.e. create+join is one synchronous operation in the non-Tencent path.

### 6.6 `Recv_C2S_LEAVE_CHANNEL` (type 0x0012, rva `0x000DD480`, disasm:L249497‑249577)

```
LogC2SRecv(...)
ReadPacket_C2S_LEAVE_CHANNEL pkt    // {_length,_type,_seq, gameServerId, gameUserId, channelId}
if (!pkt.Read(buf)) { log; return 1; }
Session::RemoveChannel(pkt.channelId)          // session-side list
return LeaveChannel(pkt.channelId, session->uuid)   // member method, rva 0x000DBAF0
```

`ChattingPacketParserHandler::LeaveChannel(uint channelId, ncUuid uuid)` (rva `0x000DBAF0`, len 0x3E8, disasm:L247795):
```
channel = ChannelMng::FindAndLock(channelId)
if (!channel) return 0            // nothing to do
channelEmpty=false; opChanged=false
LeaveChannel(channel, uuid, &channelEmpty, &opChanged)        // free fn below
if (opChanged && channelEmpty) …   // operator hand-off handled inside free fn
Send_S2C_LEFT_CHANNEL(session, uuid, channelId, newOpUuid, bannedList)   // S2C 0x0013 to leaver
BroadcastUserLeftChannel(channelId, flags, members, bannedList, uuid, newOpUuid, …)  // S2C 0x0013 to rest
if (channelEmpty) ChannelMng::Remove(channelId); ChannelMng::IncrementChannelDestroyed()
ChannelMng::Unlock(channelId)
```

`LeaveChannel(Channel*, ncUuid, bool* outEmpty, bool* outOpChanged)` (free fn rva `0x00102670`, disasm:L292266‑292380):
```
removed = channel->member.Remove(uuid)
*outEmpty      = (channel->member.GetSize() == 0)
*outOpChanged  = false
if (!removed) return 0x2C4;                        // 708 not a member
if (removed && !(*outEmpty) && channel->opId == uuid) {
    channel->opId = channel->member[0].uuid        // first remaining member becomes operator
    *outOpChanged = true
}
return 0
```

### 6.7 Channel error-code table (join/create/leave/ban/property)
| code | meaning |
|------|---------|
| 0 | success |
| 0x2BC (700) | channel not found (join by name) |
| 0x2BD (701) | race mismatch (also used by create/UIC failure) |
| 0x2BF (703) | wrong password |
| 0x2C0 (704) | password too long (>16 chars, ChangeChannelProperty) |
| 0x2C1 (705) | channel name already exists |
| 0x2C2 (706) | already a member (treated as OK for result echo) |
| 0x2C3 (707) | banned from channel |
| 0x2C4 (708) | not a member (leave/ban) |
| 0x2C6 (710) | not channel operator |
| 0x2C7 (711) | channel full (member count ≥ maxMember) |
| 0x2CD (717) | channel closed (flags bit 0x8) |
| 0x2BE (702) | maxMember out of range (<2 or > ChannelMax limit, ChangeChannelProperty) |
| 0x38F (911) | guild authentication request failed |

---

## 7. CHAT FLOW — `Recv_C2S_CHANNEL_CHATTING` (type 0x0018)

rva `0x000E1280` (len 0x1570), disasm:L253745‑255143. `Recv_C2S_CHANNEL_CHATTING_EX` (type 0x002F, rva `0x000DFD90`) is the same pipeline with the extended payload `{gameServerId, gameUserId, channelId, messageType, actorZoneId, actorZoneUid, actorLocationXYZ(_P_String), text(_P_String)}`.

```
ScopeSession scope(session)
ReadPacket_C2S_CHANNEL_CHATTING pkt   // {_length,_type,_seq, gameServerId, gameUserId,
                                       //  channelId(+0x20), messageType(+0x24), text(+0x28)}
if (!pkt.Read(buf)) { log; return 1; }
TRACE log "…channelId, messageType, text…" (level 10, 0x14012B360)

// 1) chat permission
if (!s_spammerProtectEnable && session->chattingAvailable (+0x1F8) != 1) {
    Send_S2C_CHANNEL_CHATTING_FAILED(session, pkt.channelId, 0x2CE /*718 muted by GM*/, pkt.text)
    return 0
}

// 2) resolve the user (for the enriched broadcast + spam report)
user = UserCache::FindAndLock(session->uuid)
if (!user) { KickSession(session, 0xFFF); return 0 }         // unknown user -> kick 4095
cache: gameName   = user->gameName   (+0x1B4)
       chatName   = user->chatName   (+0x10)
       dbCharId   = user->dbCharacterID (+0x248)
       gameServerID = user->gameServerID (+0x118)
       playncName = user->playncName (+0x92)
       gameID     = user->gameID     (+0x114)
if (session->uuid != user-uuid…) log anomaly (0x14012B420, level 6)
UserCache::Unlock(session->uuid)

// 3) resolve the channel
channel = ChannelMng::FindAndLock(pkt.channelId)
if (!channel) { KickSession(session, 0xFFF); return 0 }
if (!channel->broadcast /*+0x120*/) {
    ChannelMng::Unlock(channelId)
    Send_S2C_CHANNEL_CHATTING_FAILED(session, channelId, 0x2D1 /*721 channel not chat-enabled*/, text)
    return 0
}
if (s_spammerProtectEnable) {
    if ((channel->flags & 0x10) == 0 && session->chattingAvailable != 1) {
        ChannelMng::Unlock(channelId)
        Send_S2C_CHANNEL_CHATTING_FAILED(session, channelId, 0x2CE, text); return 0
    }        // channels with flag bit 0x10 are exempt from the GM-mute gate
}
channelName = channel->channelName; channelId = channel->channelId

// 4) membership
member = channel->member.Find(session->uuid)
if (!member) { ChannelMng::Unlock(channelId); KickSession(session, 0xFFF); return 0 }

// 5) rate limiting (only for messageType == 0 normal chat)
if (pkt.messageType == 0) {
    now = GetTickCount()
    bool bNewBlock = false
    if (CheckChannelPapering(member, session, now, &bNewBlock)) {   // per-channel bucket
        ChannelMng::Unlock(channelId)
        if (bNewBlock) KickSession(session, 0x2C8)                  // 712: papered -> KICK
        else Send_S2C_CHANNEL_CHATTING_FAILED(session, channelId, 0x2C8, text)
        return 0
    }
    if (s_userPaperEnable && CheckUserPapering(session, now, &bNewBlock)) { // global per-user bucket
        ChannelMng::Unlock(channelId)
        if (bNewBlock) KickSession(session, 0x2C8)
        else Send_S2C_CHANNEL_CHATTING_FAILED(session, channelId, 0x2C8, text)
        return 0
    }
    // GM-mute window on this (channel,user):
    if (now - member->blockedTimeByGM < member->blockingTimeByGM) {
        ChannelMng::Unlock(channelId)
        Send_S2C_CHANNEL_CHATTING_FAILED(session, channelId, 0x2CF /*719 GM-muted*/, text)
        return 0
    }
    if (channel->chatGuard.IsChatBusy(now)) {          // channel-wide burst guard (10-tick ring)
        ChannelMng::Unlock(channelId)
        Send_S2C_CHANNEL_CHATTING_FAILED(session, channelId, 0x2C9 /*713 channel busy*/, text)
        return 0
    }
}
ChannelMng::Unlock(channelId)                          // checks done; re-fetch later

// 6) Tencent ext logging (s_tencentExtEnable): builds a locale timestamp header,
//    splits text on s_delimiter, resolves QQ id via QqManager::GetQqid(uuid,&qqid),
//    TLogClient::SendTLog(...) — chat surveillance pipeline. No-ops when disabled.
// 7) Aion/log-server forwarding (s_aionLogServerEnable -> AionLogClient::SendLog,
//    s_logServerEnable -> LogClient::SendLog(3, gameID, header, …)) — no-ops when disabled.

// 8) counters + broadcast
ChannelMng::IncrementChatting()
channel = ChannelMng::FindAndLock(channelId); if (!channel) return 0
std::vector<ncUuid> members; channel->GetMembers(&members)
ChatGuard::Add(GetTickCount())                          // record this chat in the ring buffer
ChannelMng::Unlock(channelId)
BroadcastChannelChatting(channelId, members, session->uuid,
                         pkt.messageType, pkt.text)     // S2C 0x001A per member:
   // {uint64 recvGameUserId; uint32 channelId; uint64 gameUserId; uint8 userType;
   //  _P_String chatName; _P_String text}

// 9) optional user-spam reporting (Tencent)
if (s_userSpamReportingEnable) {
    user2 = UserCache::FindAndLock(session->uuid)
    if (user2) { SendUserSpamReport(session, user2, pkt.text); UserCache::Unlock(...) }
}
return 0
```

`Send_S2C_CHANNEL_CHATTING_FAILED` (S2C type `0x0019`): `{uint64 gameUserID; uint32 channelId; uint16 cause; _P_String text}`.

Chat failure cause table:
| code | meaning |
|------|---------|
| 0x2C8 (712) | papering (rate limit) — first offense kicks the session (S2C_KICK cause 712), repeats during BLOCKING_TIME also fail |
| 0x2C9 (713) | channel busy (ChatGuard ring says >limit chats in window) |
| 0x2CE (718) | chattingAvailable != 1 (GM-mute of the account) |
| 0x2CF (719) | per-channel GM mute window (blockedTimeByGM/blockingTimeByGM) |
| 0x2D1 (721) | channel->broadcast == false |

### 7.1 The papering rule — exact algorithm

`GetPaperingRule()` (rva `0x000D2E10`, disasm:L237576‑237703) loads `<CHANNEL_PAPERING_RULE>` and `<USER_PAPERING_RULE>` and **multiplies BLOCKING_TIME and PAPERING_TERM by 1000** (seconds → ms; `imul …,3E8h` at disasm:L237611/237616/237621/237626):

```
s_channelBlockingTime = BLOCKING_TIME * 1000       // 120   -> 120000 ms
s_channelPaperingMax  = PAPERING_MAX                // 4
s_channelPaperingTerm = PAPERING_TERM * 1000        // 4     -> 4000 ms
s_userPaperEnable    = USER_PAPERING_RULE ENABLE    // false
s_userBlockingTime   = 120 * 1000                   // 120000 ms
s_userPaperingMax    = 4
s_userPaperingTerm   = 12 * 1000                    // 12000 ms
```
Log proof: `Channel Papering Rule:BlockTime(120000 ms), Max(4), Term(4000 ms)` / `User Papering Rule:Enable(DISABLED), BlockTime(120000 ms), Max(4), Term(12000 ms)`.

`CheckChannelPapering(ChannelMember* m, Session* s, uint32 now /*GetTickCount*/, bool& outNewBlock)` (rva `0x000D2850`, disasm:L237092‑237195):

```
outNewBlock = false
// A) already blocked? (channel-level)
if (m->blockedTime != 0 && (now - m->blockedTime) < s_channelBlockingTime)
    return true                                  // drop silently while blocked
// B) already blocked? (user-level, if enabled)
if (s_userPaperEnable && s->blockedTime != 0 && (now - s->blockedTime) < s_userBlockingTime)
    return true
// C) token bucket update
elapsed = now - m->lastChatTime
m->lastChatTime = now
perUnit = s_channelPaperingTerm / s_channelPaperingMax          // 4000/4 = 1000 ms per token
if (perUnit > elapsed) {
    m->availableCount--                                        // faster than 1 msg/token-interval
} else if (s_channelPaperingTerm <= elapsed) {
    m->availableCount = (uint8)s_channelPaperingMax             // long idle -> full bucket
} else {
    for (i = 1; i < s_channelPaperingMax; i++) {
        if (perUnit * i > elapsed) break
        if (m->availableCount >= s_channelPaperingMax) break
        m->availableCount++                                    // refill up to elapsed intervals
    }
}
// D) exhausted?
if (m->availableCount == 0) {
    outNewBlock = true
    m->blockedTime = now                                       // starts the 120s block
    return true                                                // first blocked message -> caller KICKs 0x2C8
}
return false
```

`CheckUserPapering(Session* s, uint32 now, bool& outNewBlock)` (rva `0x000D2AB0`, disasm:L237287‑237402) — identical algorithm over the session-global fields `s->lastChatTime(+0x21C)`, `s->blockedTime(+0x220)`, `s->availableCount(+0x224)` with the USER_* constants, plus a TRACE log (level 10, format at `0x14012AF90`) printing `s_userPaperingTerm, s_userPaperingMax, perUnit, elapsed, availableCount`.

Net effect with defaults: a member may send 4 messages per 4-second window per channel; sending the 5th (bucket empty) triggers `S2C_KICK(0x2C8)` **and a 120-second channel block** for that (channel, user); during the block every chat in that channel fails silently (drop) — note the first offense kicks the whole session, subsequent attempts get no reply until 120 s elapse.

`CheckSpecialChar(const wchar_t* s)` (rva `0x000D27A0`, disasm:L237035‑237085): returns true if any character is one of `! @ # $ % ^ & ( )` (0x21,0x40,0x23,0x24,0x25,0x5E,0x26,0x28,0x29). Empty string → false. Used by the channel create/property preprocessors to reject special chars in names/passwords.

`ChatGuard` (rva ctor `0x0002E880`): ring of 10 `uint32` tick stamps, `Add(now)` at disasm:L255032, `IsChatBusy(now)` (rva `0x00028460`) returns true when the channel as a whole is chatting faster than the guard window — a whole-channel flood damper producing cause 0x2C9.

---

## 8. VOICE CHAT (types 0x4901..0x4919, S2C 0x0903..0x0921)

Voice rooms are delegated to the `RelayClientAgent` (relay clients created at startup only when `<VOICE_CHAT ENABLE="true">`; all sample configs have it disabled and log "Voice chatting [DISABLED]").

- `Recv_C2S_ACTIVATE_VOICECHAT` (0x4901, rva `0x000D5A70`, disasm:L240804+):
  packet `{msgIndex, channelId, transportType, maxSpeaker, muteType}`.
  Flow: `ChannelMng::FindAndLock(channelId)` → limit = `channel->maxMember`; **clamp** `maxSpeaker`: if `maxSpeaker > channel->maxMember` → `maxSpeaker = maxMember`; then if `maxSpeaker > AccountServer::GetChannelMaxSpeakerLimit()` (default 24) → `maxSpeaker = 24` (disasm:L240925‑240976); store limit; then relay-side room creation (`RelayClientAgent`, transport = pkt.transportType), answer `Send_S2C_ACTIVATE_VOICECHAT_RESULT` (0x4902: `{msgIndex; result; channelId; transportType; maxSpeaker; muteType…}`), and `AccountServer::BroadcastVoicechatActivated(channelId, uuid, result, transportType, maxSpeaker, muteType)` (rva `0x000F32A0`) → per-member `S2C_VOICECHAT_ACTIVATED` (0x0903). The async `Job` for the relay carries `m_transportType`/`m_maxSpeaker`/`m_muteType` (struct Job above). On success `channel->voiceState` becomes 2 (checked in ProcessJoin).
- `Recv_C2S_DEACTIVATE_VOICECHAT` (0x4904, rva `0x000DA9E0`): `{msgIndex, channelId}` → relay room destroy, `Send_S2C_DEACTIVATE_VOICECHAT_RESULT` (0x4905) + `BroadcastVoicechatDeactivated` → `S2C_VOICECHAT_DEACTIVATED` (0x0906); resets `channel->voiceState`.
- `Recv_C2S_START_VOICECHAT` (0x4907, rva `0x000D5090`): `{msgIndex, channelId}` — starts speaking session; result `Send_S2C_START_VOICECHAT_RESULT` (0x4908, includes the relay-assigned `char* ip`, `ushort port`, auth key blob, etc. — signature `(ncUuid, result, channelId, transportType, char* ip, ushort ipLen, char* key, ushort keyLen, uchar* blob, uint, uint, int)`, rva `0x000D4E10`) + `BroadcastVoicechatStarted` → `S2C_VOICECHAT_STARTED` (0x0909) `{channelId; speakerUuid; userId; mute}` to all members.
- `Recv_C2S_STOP_VOICECHAT` (0x4910, rva `0x000D49F0`): `{msgIndex, channelId}` → `Send_S2C_STOP_VOICECHAT_RESULT` (0x4911) + `S2C_VOICECHAT_STOPPED` (0x0912).
- `Recv_C2S_MUTE_USER` (0x4913, rva `0x000DE290`, disasm:L250534+): packet `{msgIndex, channelId, gameUserId}`; builds target uuid `(session->gameServerID, pkt.gameUserId)`; resolves channel + operator; relay-side mute (`MemberInfo.mute`); `Send_S2C_MUTE_USER_RESULT` (0x4914: `{msgIndex; result; channelId; mutedUuid; muteType}`) and `AccountServer::BroadcastUserMuted(channelId, muterUuid, mutedUuid)` (rva `0x000F2A80`) → `S2C_USER_MUTED` (0x0915) `{channelId; mutedGameUserId}`.
- `Recv_C2S_UNMUTE_USER` (0x4916, rva `0x000DDFD0`): mirror image; `Send_S2C_UNMUTE_USER_RESULT` (0x4917) + `S2C_USER_UNMUTED` (0x0918).
- `Recv_C2S_CHANGE_VOICECHAT_PROPERTY` (0x4919, rva `0x000DDBB0`): `{msgIndex, channelId, maxSpeaker, muteType, propertyFlag}` — clamps `maxSpeaker` as in ACTIVATE, updates relay room properties; `Send_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT` (0x4920) + `BroadcastVoicechatPropertyChanged` → `S2C_VOICECHAT_PROPERTY_CHANGED` (0x0921) `{channelId; property(=maxSpeaker); muteType; flag}`.

All voice results are delivered **only to the requesting session** (`Send_S2C_*_RESULT`) and the notifications to every member via the `AccountServer::Broadcast*` static helpers (rvas `0x000F2E90` … `0x000F2660`), each resolving member sessions via `SessionMng`.

---

## 9. GM / MANAGEMENT operations (port 10261, `ManagementServer`)

GM packets live in the `0x4800` range (see §4.4 list) and are fed through `ManagementServer::commandQueue` by worker threads; the GM session map is `ManagementServer::m_sessionMap` keyed by a per-connection id from `ManagementServer::GetNewGmUid()` (rva `0x00037AE0`). The GM-side verbs implemented by AccountServer/ChattingPacketParserHandler include:

- `S2C_GM_LOGIN_RESULT` (0x4802) — GM tool login on the management port.
- `Recv_C2S_LOGIN_STATES_BY_CHATID` / `..._BY_CHATNAME` (0x4806/0x480A) — lookup online state via `UserCache::GetUserId(chatName)` / `UserCache::GetUser(uuid)`.
- `Recv_C2S_REQUEST_KICK` (0x480C result) → `AccountServer::KickUser(wchar_t* chatName)` (rva `0x000F4690`, disasm:L276085): resolves session by chatName and `KickSession(session, cause)`.
- `Recv_C2S_MUTE_USER` (GM variant / `BLOCK_USER_BY_GM` 0x481A) → `AccountServer::ChangeChattingAvailable(wchar_t* chatName, int)` (rva `0x000F2550`, disasm:L273612): flips `session->chattingAvailable` (per-account mute, cause 0x2CE in chat) and the per-channel GM fields `ChannelMember::blockedTimeByGM/blockingTimeByGM` (cause 0x2CF).
- `Recv_C2S_SEARCH_CHANNEL_BY_GM` (0x4810 result) — `ChannelMng::Search` over the SuffixTree.
- `Recv_C2S_DESTROY_CHANNEL` (0x480E) — `ChannelMng::Remove` + `BroadcastDestroyChannel` (S2C 0x0029 property / `WritePacket_S2C_DESTROY_CHANNEL`), `ChannelMng::IncrementChannelDestroyed`.
- `Recv_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM` (0x4814), `Recv_C2S_CHANNEL_CHATTING_BY_GM` (+ `0x4818` failure), `Recv_C2S_SET_OPEN_CHANNEL_BROADCAST` (0x481C) → `ChannelMng::SetChannelBroadcast` (rva `0x00037880`).
- `Recv_C2S_GET_SIGNATURE_KEY_RANGE` (0x4816 result) — GM can enumerate the valid key/signature range for clients (packets `ReadPacket_C2S_GET_SIGNATURE_KEY_RANGE {msgIndex, gmUid}`).

These GM handlers run in the ManagementServer's own packet pipeline (separate from `ChattingPacketParserHandler::ProcessPacket`), and dispatch their effects through the `Job`/`commandQueue` mechanism so they execute on the chat threads with proper locking.

---

## 10. Spam reporting (Tencent) — `Recv_C2S_SPAMMER_REGIST` + UserSpamClient

- Config: `<USER_SPAM_REPORTING…>` (absent in sample config → log warning "Failed in loading user spam reporting config." and `User Spam Report [DISABLED]`), plus `<TENCENT_EXTENTION ENABLE/SdkVersion/…>`.
- `ChattingPacketParserHandler::GetUserSpamReportingConfig()` (rva `0x000DD7E0`, disasm:L249762‑249860) fills `s_userSpamReportingEnable`, `s_spamLogSendCount`, `s_spamReportServerPort`, `s_spamRegistrarType`, `s_spamWorkerThreadCount` (default **2** if ≤0), and mbstowcs's the server address / game type / location into `s_spamReportServerAddress[260]`, `s_spamReportGameType[260]`, `s_spamReportLocation[260]`.
- `UserSpamClientInit(uint threadCount)` (rva `0x000D2A30`, disasm:L237247) lazily `new ChatTicketClientManager(threadCount)` (0x60 bytes, deque of `ChatTicketClient*`, request-id counter, `Push(ChatTicketRequestMsg&)` onto `ChatTicketRequestQueue` — queue `Size`/`Front` at disasm:L259707+); `UserSpamClientStart(...)` rva `0x000283B0`; `UserSpamClientStop()` rva `0x000DD710` (logs start/stop at level 7, `0x140128F58`/`0x140128F90`).
- `Recv_C2S_SPAMMER_REGIST` (type 0x4034, rva `0x000D9C50`, len 0xD84, disasm:L245609):
  packet `{msgIndex, gameServerId, gameUserId, spammerChatName(_P_String), reason(_P_String), message(_P_String)}` — a player-reported spam complaint. It resolves the reporter session/user, queues a `ChatTicketRequestMsg` through `m_userSpamManager` (ChatTicketClientManager) to the spam report server, and answers `Send_S2C_SPAMMER_REGIST_RESULT` (S2C 0x4035) `{uint32 msgIndex; uint16 result}`. (The result/log branch also reuses the `WritePacket_S2C_VERSION_INFO_RESULT` serializer at rva `0x000278E0` — same 16-byte layout.)
- `SendUserSpamReport(Session*, User*, wchar_t* text)` (rva `0x000DB620`) — invoked from the tail of `Recv_C2S_CHANNEL_CHATTING` (disasm:L255090) when `s_userSpamReportingEnable`: pushes every chat message as a ticket (`user->spamTicketMap`, `s_spamLogSendCount`, `s_spamRegistrarType`, `s_spamReportGameType`, `s_spamReportLocation`).

---

## 11. KICK semantics

`KickSession(Session*, int cause)` (free function, rva `0x000F4500`, disasm:L275965‑276068):

```
if (cause == 0x2C8 || cause == 0x391 || cause == 0xFFF) LogState()   // papering / block / fatal: snapshot state
log uuidHex + (cause==1 ? special-format 0x1401366D8 : format 0x140137290 incl. clientType)
ChattingPacketParserHandler::Send_S2C_KICK(session, cause)    // S2C 0x??  "WritePacket_S2C_KICK"
                                                              // {uint64 recvGameUserId; uint16 cause}
if (session->clientType == 2) GateServer::RemoveSessionInGate(session)
else                          Session::Disconnect(cause)
```

`ChattingPacketParserHandler::Send_S2C_KICK` (rva `0x000D9480`) and `AccountServer::Send_S2C_KICK` (rva `0x000F3F60`) both serialize `WritePacket_S2C_KICK {uint64 recvGameUserId; uint16 cause}` (rva `0x000211F0`, serializer `SendPacket<WritePacket_S2C_KICK>` disasm:L43449). Causes observed in the chat path: **0x2C8 (712)** papering, **0xFFF (4095)** consistency errors (user/channel/member missing), **0x391 (913)** (GM block), plus GM-requested kicks carry the GM tool's cause.

Callers of KickSession in the chat/join flows: user not in UserCache (0xFFF), channel missing (0xFFF), not a member (0xFFF), papering first-offense (0x2C8), and GM kick (0x391 etc.).

---

## 12. Channel data-structure summary

- Channels live in `ChannelMng::hash` — `Hash<Channel, unsigned int /*channelId*/, H1=1666727, BUCKETS=12000, lockMode=0, USEKEY2=1, key2=const wchar_t*>`; the striped-hash locks are counted in the `LogState()` line as `ChannelMng(n,k1:…,k2:…)`. `FindAndLock` by id (rva `0x0007F90`) or by name (rva `0x00028630`); every access is bracketed FindAndLock/Unlock.
- Channel ids are a plain incrementing counter (`ChannelMng::seq`, `CreateChannelId()` rva `0x0002EBD0`).
- Name search uses two `SuffixTree`s: `suffxTree` (all channels) and `openChannelSuffixTree` (public/open channels), maintained under `csSuffixTree` / `csOpenChannelSuffixTree` and updated by `ChannelMng::SetChannelPublic(channelId, name, isPublic)` (rva `0x001029A0`, disasm:L292508: `SuffixTree::Add/Remove(name, channelId)` under `ScopeLock`).
- Members: `Array<ChannelMember,ncUuid,0,1>` (lockMode 0 = external lock, keyed by uuid) — per-member papering state (§7.1), GM-mute windows (`blockedTimeByGM/blockingTimeByGM`).
- Ban list: `Array<UserInfo,ncUuid,1,0>` (self-locking) with `{uuid, chatName[65]}`; `BanFromChannel(Channel*, op, banned)` (rva `0x00102B70`, disasm:L292640+): op must equal `channel->opId` else 0x2C6; target must be a member else 0x2C4; then member.Remove + banned.Add; `UnbanFromChannel` mirrors it.
- Operator: single `channel->opId`; on leave/ban the first remaining member inherits it (§6.6). `ChangeChannelProperty(Channel*, op, isPublic, password, maxMember, propertyFlag)` (rva `0x00102A20`, disasm:L292546‑292627): op check (0x2C6); password change requires `wcslen ≤ 16` (0x2C0); maxMember change requires `2 ≤ maxMember ≤ AccountServer::GetChannelMaxUserLimit()` (0x2BE); setting flag 0x2 + copying password, or clearing flag 0x2 + emptying password; broadcasts `S2C_CHANGE_CHANNEL_PROPERTY_RESULT` (0x4028) + `S2C_CHANNEL_PROPERTY_CHANGED` (0x0029).
- Session-side join list: `Session::channel` (`Array<uint,uint,1,0>` + 256-way `channelLock[]` striped by `channelLockIndex`).
- Directory (`Hash<DirEntry,ncUuid,4369061,12000,…>`) tracks online presence (uuid → DirOnline + accessTime) for cross-server "is online" queries.
- Every 10 s `LogState()` prints:
  `nGlobalLock(0),User(0),LoginReq(0,k1:0),SessionMng(0,k1:0),DirEntry(0,k1:0),ChannelMng(0,k1:0,k2:0),Size(c:0, s:0, u:0)` — sizes of UserCache, LoginReq, SessionMng, Directory, ChannelMng, and counters channelCreated/session/user.

---

## 13. Log message formats observed

Log format: `[<Level padded to 9>]  YYYY/MM/DD HH:MM:SS (tid) : <message>`, levels seen: Startup, Notice, Info, Debug, Warning (order NONE<EMERGENCY<ALERT<CRITICAL<ERROR<STARTUP<WARNING<NOTICE<INFO<DEBUG<TRACE; numeric levels used in code: 4=CRITICAL-ish for send failures, 6=STARTUP/Warning context, 7=NOTICE, 8=INFO, 9=DEBUG, 10=TRACE).

Startup block (all from `ChatServer::Initialize`/`StartServiceW`):
```
Log started[Dir:./log, Level:DEBUG].
Packet Log C2S	[DISABLED]            Packet Log S2C	[DISABLED]
FileVersion:1.0.0.37                  ProductVersion:1.0.315.20161115
OpenChannelSpammerProtect	[DISABLED]
Failed in loading user spam reporting config.     (Warning)
User Spam Report	[DISABLED]
DumpLevel	[LIGHT]
Chat Server List[DISABLED]           Mail Report	[DISABLED]
PerformanceMonitor	[DISABLED]        WebGate	[ENABLED]
LogClient	[DISABLED]                Aion Log Client [DISABLED]
Voice chatting	[DISABLED]            Tencent Extention	[DISABLED]
NP WebGate(127.0.0.1:6601) is connected.[0x00000000017C7920]     (×2 threads)
ChatServer::MakeConnectionObject connection Type = 6 / 24 / 25 / 255 / 23.
-- PaperingRule configurations --
Channel Papering Rule:BlockTime(120000 ms), Max(4), Term(4000 ms)
User    Papering Rule:Enable(DISABLED), BlockTime(120000 ms), Max(4), Term(12000 ms)
ConnectionRule	[ENABLED]             GameServer Connection Overwrite[DISABLED]
GameServer Connection ForceDisconnect[ENABLE]
GameServer Connection DetailLog[ENABLE]
CHANNEL_USER_LIMIT_CONFIG: GetChannelUserLimitConfig fail   (Warning)
ChannelUserLimitConfig: ChannelMax(256), OpenChannelMax(10000), ChannelSpeakerMax(24)
AccountServer::StartService succeeded (…A2G/Gate/Watchdog/ManagementServer…)
ChannelChattingServer Initialize Finished
ServerFramework::MainLoop() MainLoop Start
```

Runtime (from the 2020/05/14 19:01 log with a live client):
```
Connect Client:session(000000006CAF0C80),ip(42.81.205.130),port(33397)
Recv C2S_SIGNATURE_LOGIN:uuid(7801,281474976710660),session(000000006CAF0C80)
ProcessPacket's loginReqSessionMng added: session(000000006CAF0C80), clientType(0)
in Recv_C2S_SIGNATURE_LOGIN : session(000000006CAF0C80), uuid(7801,281474976710660)
Send S2C_LOGIN_RESULT:uuid(7801,281474976710660),session(000000006CAF0C80),result(1000)
Disconnect Client:uuid(7801,281474976710660),session(000000006CAF0C80)
loginReqSessionMng->FindAndLock try (uuid:7801,281474976710660)
loginReqSessionMng->FindAndLock success and remove (uuid:7801,281474976710660)
sessionMng->FindAndLock try (uuid:7801,281474976710660)
nGlobalLock(0),User(0),LoginReq(0,k1:0),SessionMng(0,k1:0),DirEntry(0,k1:0),ChannelMng(0,k1:0,k2:0),Size(c:0, s:0, u:0)
```
(uuid prints as `(serverId,userId)` via `ncUuid::GetHexString`-style formatting; "result(1000)" here is the `SendAuthenticationToGameServer` failure — no game server was attached to the A2G port.)

---

## 14. Reconstruction checklist / key facts for a faithful C++ port

1. Five listeners: 10241 (clients), 10254 (game servers), 20241 (gate/web), 10255 (watchdog), 10261 (GM/management); two IOCP pools (2×256 internal, 3×256 external); WebGate client pool of 2 to 127.0.0.1:6601.
2. Login is always **two-phase**: (a) Prerecv + PreprocessLogin caches identity on the Session and registers it in LoginReqSessionMng; (b) an out-of-band authenticator (A2G game server for `0x4005`, WebGate for `0x4006`) must answer before `S2C_LOGIN_RESULT` is sent. `Session::loginMsgIndex` is the correlation id echoed in the result.
3. TwoFish key = 16 bytes parsed from hex string `0A1B2C3D4E5F6A7B8C9D0E1F3372011F`; signature = ASCII `"BNS-CHATTING-START"` inside the decrypted 64-byte blob; plaintext `{gameID u32, gameServerID u64, gameUserID u64, signature char[24] @0x14, unixtime i32 @0x20}`; ALLOWED_DIFFTIME = 3000 (seconds, compared against `time()`).
4. Papering: token bucket of `PAPERING_MAX` tokens refilled at `PAPERING_TERM/PAPERING_MAX` per tick, per (channel, member) and — if `USER_PAPERING_RULE ENABLE` — per session; bucket exhaustion blocks for `BLOCKING_TIME` (all ×1000 to ms; GetTickCount clock) and **kicks with S2C_KICK cause 712 on the first offense**.
5. Channel membership caps: `maxMember` per channel with global clamp `AccountServer::m_channelLimitMaxUser` (256) enforced on property change and create; open channels capped by `m_openChannelLimitMaxUser` (10000); voice speaker cap `m_channelLimitMaxSpeaker` (24).
6. `channel->broadcast` must be true for chat (set via open-channel/management `SetChannelBroadcast`); channels with `flags & 0x10` bypass the account-level GM mute.
7. All "consistency" failures inside the chat path (no user / no channel / not a member) result in `KickSession(session, 0xFFF)` — i.e. the server treats a desynchronized client as hostile.
8. Channel creation (0x400B) is **asynchronous** via `ControlClient::CREATE_CHANNEL` (control-plane job) and only succeeds when the name is free (result 705 otherwise); CREATE_AND_JOIN (0x4032) additionally performs the join inline and reports `0x4033` with the full member list.
9. `chatId` == `User::dbCharacterID`, issued by the game server in `G2A_AUTHENTICATE_USER_RESULT` and returned to clients via `S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT` (0x4004) or the GM `0x4806` path; `0x66` (102) when the chatName is not online.
10. Keep-alive is packet type `0x00FF`, accepted at any login state, and merely refreshes the session timeout (`Session::IsLoggedIn()`); there is no payload or reply.
