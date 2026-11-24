# IMPL_servers.md — implemented inter-server / auxiliary server modules

Scope: `src/servers/*` only (per task constraint). Implementation follows
`analysis/REPORT_interserver.md` §§1–5; every behavioural claim below cites a
report section / rva. No files outside `src/servers` were modified.

## Compile status

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File C:\serverside_re\channelchatting\analysis\compile_check.ps1 `
  /D_CRT_SECURE_NO_WARNINGS `
  src\servers\Servers.cpp src\servers\AccountServer.cpp src\servers\A2GServer.cpp `
  src\servers\GateServer.cpp src\servers\Watchdog.cpp src\servers\ManagementServer.cpp `
  src\protocol\Packets.cpp
```

Result: **clean** (no errors, no warnings) on all seven translation units.
Compile check is `/c` only, so unresolved cross-agent externs are expected and
documented below.

Files (all new/extended under `src/servers`):

| File | Role |
|---|---|
| `Servers.h` | `ListenerServer` (framing + accept loop), all five module classes, `GameServerSession`, `GateSession`, `ManagementSession`, `WatchdogSession`, AccountServer extern statics, `A2GServer` guild-request API |
| `Servers.cpp` | bind/listen, accept thread, per-connection receive thread, u16 framing, send helpers |
| `AccountServer.h/.cpp` | client listener — hands each frame to the chat packet handler |
| `A2GServer.cpp` | A2G registration, auth, guild, logout/availability, game-server map |
| `GateServer.cpp` | uuid demux, pre/account session lists, register/remove |
| `Watchdog.cpp` | 0x0803 runtime-info response |
| `ManagementServer.cpp` | 0x48xx GM dispatch, gmUid map, commandQueue worker |

## 1. Shared listener (`Servers.h` / `Servers.cpp`)

* `IConnection::StartService()` → `WSAStartup`, `socket`, `SO_REUSEADDR`, bind on
  the configured `srcAddr`/`srcPort`, `listen(SOMAXCONN)`, then one accept thread.
  Mirrors `ServerTemplate::StartServiceW` (rva 0x5ED0; report §1.4 lines 171–182)
  and the previous skeleton. Error codes `0x47/0x4E/0x5D` from the original are
  represented by `LogErrorA` paths.
* Each accepted socket is a `ServerConnection` with an `inbox` stash. The
  receive loop applies the original framing rule: frame length is the first
  `uint16`, **signed** so a value ≥ 0x8000 is rejected, `len >= 4`, and `len`
  includes the 4-byte header (`PacketParser` headerLength = 2, rva 0x6540;
  `GetPacketLength` rva 0x37F90; report §1.4 lines 225–243). Complete frames go
  to `OnFrame()`; partial frames stay stashed; malformed frames disconnect.
* `SendPacket<T>(conn, pkt)` reproduces `SendServerPacket` (rva 0x6990):
  `len = pkt.GetLength()`, allocate, `pkt.Write()`, send all bytes. `sendLock`
  serialises writers per connection.
* Per-module timeout periods (report §1.4 / §2.3 / §4.2 / §5.1 / §3.3):
  A2G 180000 ms, Gate 900000 ms/100, Watchdog 7200000 ms, Management 3600000 ms.
  `OnIdle()` is called ~1/s from the accept loop and drives the guild-request
  timeout sweep.

**Compile shim (open question O1).** The concurrently-rewritten
`src/framework/FrameworkCommon.h:182` passes `INVALID_SOCKET` (a `SOCKET`) to
`InterlockedCompareExchangePointer` without a cast (C2664). `Servers.h` includes
`windows.h` first and locally redirects that macro only around the framework
include, then `#undef`s it. If the framework owner fixes the header, the shim is
a no-op.

## 2. A2GServer (report §2)

**Dispatch table** — `OnFrame` → `int16 type = *(u16*)(buf+2)`,
switch as in `A2GServer::ProcessPacket` rva 0xF85C0 (report §2.3, lines 369–384):

| type | handler | rva (original) |
|---|---|---|
| 0x0001 | `Recv_G2A_GAME_SERVER_ID` | 0xF77B0 |
| 0x0002 | `Recv_G2A_KEEP_ALIVE` | 0xF6130 |
| 0x0005 | `Recv_G2A_LOGOUT_NOTIFY` | 0xF7A10 |
| 0x0006 | `Recv_MSG_G2A_CHATTING_AVAILABLE` | 0xF6A20 |
| 0x4004 | `Recv_G2A_AUTHENTICATE_USER_RESULT` | 0xF82B0 |
| 0x4009 | `Recv_G2A_AUTHENTICATE_GUILD_RESULT` | 0xF7C40 |

Unknown types silently ignored; non-zero handler result logged as
`(GS->CC:%d) ProcessPacket Err(%d)`.

**Registration / session bookkeeping** (report §2.4):
`map<uint64, GameServerSession*> g_gameServer` keyed by `(uint64)ServerId`,
guarded by a `CRITICAL_SECTION` (original statics rva 0x17E6E0/0x17E6B0).
`AddGameServer` dumps the current list, honours `CONNECTION_OVERWRITE` (force
disconnect old socket + remove), retains the session and snapshots
`mUseForceDisconnect` into it; `FindGameServer` retains on return;
`RemoveGameServer` releases + erases. `Recv_G2A_GAME_SERVER_ID` rejects id 0,
sets GameId/ServerId, registers, then sends `A2G_PROTOCOL_VERSION` with
`protocolVersion = 0x00010001` ("pv1.1", report §2.4 lines 389–421). Protocol
violations call `ClientDisconnect` (set ServerId 0 so teardown skips the map).

**Auth flows** (report §2.5): `RequestAuthentication` finds the game server,
strips the `@serverId.gameId` suffix with `wcschr(L'@')`, and sends
`A2G_AUTHENTICATE_USER (0x4003, cause=1)` with `gameServerId = uuid.lo`,
`gameUserId = uuid.hi`. `G2A_AUTHENTICATE_USER_RESULT (0x4004)` completion is
routed to the protocol agent's `ChattingHandler_AuthenticateUserResult`
(§5 below), which performs the `LoginReqSessionMng` lookup/remove/unlock and
`AccountServer::AuthenticateUserResult` sequence of report §2.5 lines 505–518.

**Guild flows** (report §2.6): `RequestGuildAuthentication` sends
`A2G_AUTHENTICATE_GUILD (0x4008, cause=3 CREATE / 4 JOIN)`. Pending requests are
parked in per-uuid lists mirroring `GuildChannelRequestContainer<REQ>` with
`Add`/dedupe + `Take` by channel name; entries carry `Job::m_reqTime`
(`src/chat/Domain.h:218-234`) and expire after 30 s `[inferred — no timeout
value is given in the report]`, delivering result 911 (0x38F) asynchronously.
`G2A_AUTHENTICATE_GUILD_RESULT (0x4009)` takes the pending request; success
calls `ControlClient::CREATE_GUILD_CHANNEL` / the handler's `JoinGuildChannel`;
failure sends the documented `S2C_CREATE_AND_JOIN_CHANNEL_RESULT` (when
`msgType == 0x4032`) or `S2C_CREATE/JOIN_CHANNEL_RESULT` with all fields zero
(report §2.6 lines 563–597).

**Notifications** (report §2.7): canonical key `"<name>@<serverId>.<gameId>"`;
`G2A_LOGOUT_NOTIFY (5)` → `AccountServer::KickUser(key)`;
`G2A_CHATTING_AVAILABLE (6)` → `AccountServer::ChangeChattingAvailable(key,
available)`.

## 3. ManagementServer (report §3)

**Dispatch table** — `ManagementServer::ProcessPacket` rva 0xCCD90, jump table
rva 0xCCFC8 over `type-0x4801` (report §3.4 lines 732–750). Handler return
values are discarded. Results echo `msgIndex` + `gmUid`, `u16 result` last.

| type | Proc_* | documented result / behaviour |
|---|---|---|
| 0x4801 | `Proc_C2S_GM_LOGIN` | unauthenticated; `GetNewGmUid()` (`InterlockedIncrement`, first id 1), `AddSession`, `S2C_GM_LOGIN_RESULT{gmUid,0}` |
| 0x4803 | `Proc_C2S_READY_CHATID` | cached → 0, else 1000 |
| 0x4805 | `Proc_C2S_GET_CHATID` | invalid name → 102; cached → 0; unknown → 1000 |
| 0x4807 | `Proc_C2S_LOGIN_STATES_BY_CHATID` | `{uuid, chatName, user->state}` or `{"",0}`; returns 1 |
| 0x4809 | `Proc_C2S_LOGIN_STATES_BY_CHATNAME` | empty name → `{0,name,0}`; else uuid+state |
| 0x480B | `Proc_C2S_REQUEST_KICK` | not cached → 912 (0x390); else kick 0x391, result 0 |
| 0x480D | `Proc_C2S_DESTROY_CHANNEL` | empty/missing → 700 (0x2BC); else broadcast destroy + log, result 0; returns 1 |
| 0x480F | `Proc_C2S_SEARCH_CHANNEL` | `matchCount=n`, pagination `skipCount/searchCount` per report §3.6 |
| 0x4811 | `Proc_C2S_SEARCH_JOINNED_CHANNEL` | zero uuid / not cached → matchCount 0; else user channels |
| 0x4813 | `Proc_C2S_CHANGE_CHANNEL_OPERATOR` | missing channel → 700; else ChangeChannelOperator rc / 0 |
| 0x4815 | `Proc_C2S_GET_SIGNATURE_KEY_RANGE` | Key/signature/range via extern shim, result 0 |
| 0x4817 | `Proc_C2S_CHANNEL_CHATTING_BY_GM` | empty → FAILED(700); unknown gm/channel/non-member → FAILED(4095); else broadcast as SYSTEM; returns 1 |
| 0x4819 | `Proc_C2S_BLOCK_USER_BY_GM` | missing channel/user/non-member → 4095; else set member block times, result 0 |
| 0x481B | `Proc_C2S_SET_OPEN_CHANNEL_BROADCAST` | echo `ChannelMng::GetChannelBroadcast()`, result 0 |

`commandQueue` is `map<uint16,void*>` with `QueueCommand`/`RemoveCommand` and a
worker thread; matches report §3.3 (rva 0x17E8D8) — in the shipped build nothing
inserts, so the worker only reaps entries whose session has disconnected.
`DisconnectSessionHandler` → `DeleteSession(s)` + `RemoveCommand(s)` (rva 0x37B10).

**Quirk reproduced** (report §3.8): `WritePacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED`
omits `cause` from `GetLength()`, so its `Write()` self-check fails and the
failure notice never reaches the wire. Our `SendResult` returns 5 in that case,
faithfully matching the original.

## 4. GateServer (report §4)

* `GateSession` holds `m_preSessionList` and `multimap<ncUuid,Session*>
  m_accountSessionMap` under two `CRITICAL_SECTION`s, plus an explicit
  `session -> ServerConnection` reverse index (the original reads
  `s->GetSession()->GetAppData()`, which is unavailable while `Session` is opaque
  to this module).
* `OnFrame` reproduces the type gate of rva 0xCDB00 (report §4.3 lines 916–954):
  `type <= 0x4006`: only `0x4006` (NP_LOGIN) opens a new logical account session
  which is parked in `m_preSessionList` and fed to the normal parser;
  `0x0012/0x0018/0x00FF` use `GetNcUuidFromNoTransData` (uuid at +6/+14);
  everything else dropped. For `0x4007..0x4027`: transaction types
  `0x400B,0x400D,0x4010,0x4014,0x4016,0x401B,0x4020,0x4022,0x4024,0x4027`
  use `GetNcUuidFromTransData` (uuid at +10/+18), `0x4007` uses no-trans; others
  dropped. Only uuids registered on this gate connection are served.
* `RegisterSessionInGate` / `RemoveSessionInGate` (rva 0xCD3C0 / 0xCD130,
  report §4.4) move sessions between the pre list and the account map with the
  documented retain/release and `AccountServer::DisconnectSessionHandler`
  effect. Gate teardown releases every logical session on the connection.

## 5. Watchdog (report §5)

Only `0x0803` accepted (`Watchdog::ProcessPacket` rva 0x1042E0). On read failure:
`result=0xFFFF`, `msgIndex=0`, `info.alloc(0)`. Success fills 11 `u32`s in the
exact order of report §5.2 lines 1066–1081: SessionMng size/count, global lock
count, ChannelMng size/created/destroyed/chatting, processed-packet count, and
three relay room indices. `subWCRev = 37` (build revision constant `[inferred]`).

## 6. Extern dependencies assumed (declared, not defined here)

Compile is `/c`, so these are unresolved by design. They must be supplied by the
other agents for a full link:

**Declared on `AccountServer` in `Servers.h`** (original names/signatures from
`src/chat/Domain.h:416-470` and report §2.5/§2.7):
* `bool AuthenticateUserResult(Session*, unsigned, unsigned, unsigned, u64, u64)`
  — currently *not called* by this module; login completion goes through the
  protocol agent's bridge below. Kept declared for ABI compatibility.
* `void KickUser(wchar_t*)` — called from `Recv_G2A_LOGOUT_NOTIFY`.
* `void ChangeChattingAvailable(wchar_t*, int)` — called from
  `Recv_MSG_G2A_CHATTING_AVAILABLE`.

**`A2GInterop` (A2GServer.cpp):**
* `bool ChattingHandler_AuthenticateUserResult(u64,u64,u32 result,u32 race,
  u32 available,u64 dbCharId,u64 extId)` — **this is the function the protocol
  agent actually exports** (`ChattingPacketParserHandler.h:66`,
  `ChattingPacketParserHandler.cpp:725`); it performs the full login completion.
* `void* FindUserSession(u64,u64)` / `void ReleaseUserSession(void*)`,
  `int CreateGuildChannel(u64,u64,const void*)`,
  `int JoinGuildChannel(u64,u64,const void*)`,
  `void SendGuildCreateFail(void*,int,int,int)`,
  `void SendGuildJoinFail(void*,int,int,int)`.

**`GateInterop` (GateServer.cpp):** `AllocAccountSession`,
`FreeAccountSession`, `ParseClientPacket`, `FindUserSessionByUuid`,
`ReleaseUserSession`, `RetainSession`, `AccountDisconnectHandler`.

**`WatchdogInterop` (Watchdog.cpp):** `GetSessionSize`,
`GetSessionObjectCount`, `GetCriticalSectionLockGlobal`, `GetChannelSize`,
`GetChannelCreated`, `GetChannelDestroyed`, `GetChannelChatting`,
`GetProcessedPackets`, `GetRoomIndex`.

**`GMInterop` (ManagementServer.cpp):** locked `UserCache`/`ChannelMng`
lookups, `IsValidChatName`, `SearchChannels`, `GetUserChannels`,
`KickUserByUuid`, `BroadcastDestroyChannel`, `LogDestroyChannel`,
`Set/GetChannelBroadcast`, `GetSignatureKey`, `SendChannelChattingByGM`,
`IsChannelMember`, `BlockChannelMember`, `ChangeChannelOperatorByGM`.

**AccountServer.cpp:** `ChattingPacketParserHandler::GetInstance()` and
`ProcessPacket(Session*, char*, int)` are declared locally rather than by
including `ChattingPacketParserHandler.h`, because that header currently embeds
an incomplete `TwoFishDecrypter` by value (line 161) and does not compile
standalone. See open question O3.

## 7. Open questions / cross-agent issues (with citations)

* **O1 — framework header bug.** `src/framework/FrameworkCommon.h:182` passes a
  `SOCKET` to the pointer-interlocked API (C2664). Locally shimmed in
  `Servers.h`; needs a real fix by the framework owner.
* **O2 — `AccountServer` class redefinition.** `src/chat/Domain.h:416` still
  declares a PDB reference stub `class AccountServer`, which collides with the
  real listener class in `src/servers/Servers.h` when `ChatServer.cpp` includes
  both. The chat agent has already moved the other four server stubs out of
  `Domain.h`; the `AccountServer` stub must be removed too (the remaining
  `Domain.h:416-470` block is comment-only method metadata). At present the
  *whole-project* compile fails only on this and on the concurrent
  `ChatSupport.h` / `CriticalSection` / `AutoDestroyWrapper` redefinitions,
  all owned by the chat agent — **not** on any `src/servers` file.
* **O3 — header fragility.** The protocol agent's
  `ChattingPacketParserHandler.h:161` uses `TwoFishDecrypter` by value while
  it is only forward-declared (line 15). Until fixed, this module declares the
  two used members locally. A full link should replace those local
  declarations with the real header.
* **O4 — build wiring.** `build.bat` lists only `src\servers\Servers.cpp`. The
  five new `.cpp` files must be added to the project build (or `Servers.cpp`
  must `#include` them) by whoever owns the build script; this module is not
  allowed to edit it.
* **O5 — guild timeout value.** 30000 ms is chosen for the `Job` expiry; the
  report mentions the timeout mechanism (`src/chat/Domain.h:218-234`) but not
  its period. Adjust if the original's period is recovered.
* **O6 — shim signature drift.** The `AccountServer::*_RESULT` and manager
  helpers are reconstructed from PDB signatures; if the chat agent's concrete
  definitions use different parameter types (e.g. `Array<ncUuid,...>&` vs
  `const void*`), the local extern declarations in `A2GServer.cpp` /
  `ManagementServer.cpp` need to be reconciled for the link step.
* **O7 — game-server overwrite race.** `AddGameServer` closes the old socket
  and calls `RemoveGameServer` under the same critical section; the old
  `GameServerSession` is released once here and again from its receive-thread
  teardown. Refcount ordering matches the original's retain-on-insert
  (report §2.4 lines 425-451) but should be exercised in an integration test.
