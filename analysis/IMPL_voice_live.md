# IMPL_voice_live.md — making the reconstructed voice subsystem live

Scope: **only `src/voice/**`** was changed for this pass. No file in `src/aux`,
`src/protocol`, `src/chat`, `src/servers`, `src/main`, `src/util`,
`src/framework` or `src/InteropGlue.cpp` was edited. (The pre-existing
`src/aux/AuxClients.cpp` forwarder is left exactly as shipped — see
"Integrator wiring" below.)

Compile check (clean, `/W3` C++17 MSVC 14.44, no warnings/errors):

```
cd C:\serverside_re\channelchatting\ChannelChattingServer
powershell -NoProfile -ExecutionPolicy Bypass -File ..\analysis\compile_check.ps1 /D_CRT_SECURE_NO_WARNINGS ^
  src\voice\RelayClientConfig.cpp src\voice\RelayClient.cpp src\voice\RoomMng.cpp ^
  src\voice\VoiceSends.cpp src\voice\VoiceBridge.cpp src\voice\VoiceHandlers.cpp ^
  src\protocol\Packets.cpp
```

---

## 1. What changed vs `IMPL_voice.md`

| Area | IMPL_voice.md (previous state) | Now |
|---|---|---|
| Config | XML reader embedded in `RelayClient.cpp`; tried two hard-coded paths | **New `src/voice/RelayClientConfig.h/.cpp`**: `LoadRelayClientConfig(path,…)` + `LoadRelayClientConfigAuto(…)` trying `RelayClient.xml`, `config/RelayClient.xml`, `config\RelayClient.xml`, `./config/RelayClient.xml`. Strips BOM/comments, word-boundary-safe attribute matching, `strtol` ints, case-insensitive `"RELAY" ⇒ transportType 2`. `RelayClient.h` now includes this header; the old structs/declarations were removed from it. |
| Sends | `voicebridge::Send*` / `AccountSend*` / `Broadcast*` in `VoiceBridge.cpp` forwarded to **foreign** `ChattingPacketParserHandler` / `AccountServer` statics (not defined anywhere in the reconstruction) | **New `src/voice/VoiceSends.h/.cpp`**: all 21 send functions build `WritePacket_S2C_*` objects from `src/protocol/Packets.h`, call `GetLength()`+`Write()`, and hand the bytes to one raw extern hook `VoiceTransportSend`. `VoiceBridge.h` now includes `VoiceSends.h`; the forwarders were deleted from `VoiceBridge.cpp`. |
| Handler gate | Handlers parsed and called `RelayClientAgent::*` unconditionally; with no agents this produced a `0x342` error result | Added `voice::IsEnabled()` (atomic). It is false until `CreateRelayAgents` successfully loads a relay config, and is cleared by `StopRelayAgents`. **All seven handlers begin with `if (!IsEnabled()) return 1;`** — no parse, no send, no relay traffic when `VOICE_CHAT ENABLE="false"`. |
| Lifecycle surface | `voice::CreateRelayAgents` / `voice::StopRelayAgents` were implicit file-scope definitions | **New `src/voice/VoiceLifecycle.h`** declares them plus `voice::IsEnabled()` and documents the `RelayClientAgent::CreateRelayClients` wiring. `voice::Handler_*` entry points are now declared in `VoiceBridge.h` for the integrator. |
| Connect / keepalive | Keepalive called `client->Connect()` again on the *same* `RelayClientImpl`, which would overwrite the live `std::thread m_recvThread`; `Connect` had no re-entry guard | Keepalive now does `Release(old) → Alloc(fresh) → Connect()` (matching the original's `ConnectTcpSessionHandler`, REPORT_interserver.md §9.1) and clamps a zero `CONNECT_TIMEOUT` to a 1 s period. `RelayClientImpl::Connect` refuses a second connect while a socket/recv-thread is live. |
| Config diagnostics | silent fallback | Logs `Voice chatting relay config loaded from <path>` on success and the original "no RelayClient.xml – subsystem inert" notice on failure. |

Everything else from `IMPL_voice.md` (Job/Room bookkeeping, §11 quirks, RA
framing, result-code table, deliberate `authKey` ownership fix) is unchanged.

### Preserved §11 quirks (verified again in this pass)

* `flags == 0` (not `voiceState`) in START / DEACTIVATE → `0x33F`
  (`VoiceHandlers.cpp` `StartVoicechat`, `DeactivateVoicechat`).
* Timeout / disconnect do **not** reset `channel->voiceState`: a timed-out
  CREATE leaves it at 1, so a retry ACTIVATE returns `0x33E`
  (`ActivateVoicechat` checks `voiceState != 0`; timeout loop has no reset).
* `maxSpeaker` clamp: `min(channel->maxMember, GetChannelMaxSpeakerLimit())`
  (default 24) in `ClampMaxSpeaker`, used by ACTIVATE and CHANGE_PROPERTY.
* Operator check `channel->opId != reqUser` → `0x2C6` in ACTIVATE,
  DEACTIVATE, MUTE, UNMUTE, CHANGE_PROPERTY.
* CREATE callback ignores `f4` / `users`; roster is copied from the old Room
  on system re-create; `authKey` pointer kept but backed by an owning copy
  (§11.3 fix) and still serialized with `strlen` semantics.
* START/STOP perform no operator or channel-membership check in the C2S path;
  second handler argument ignored; 4 `OnRelayAdmPeer*` callbacks are no-ops.

---

## 2. RelayClient.xml format implemented

`RelayClientConfig.cpp` parses this shape (TinyXML in the original,
REPORT_interserver.md §9.1 / `udts.txt:16838`):

```xml
<?xml version="1.0" encoding="utf-8"?>
<RELAY_CONFIG>
  <!-- one element per relay agent; index becomes RelayClientAgent::m_relayId
       and s_relayServerList[m_relayId] in the START result -->
  <RELAY_SERVER_INFO
      TRANSPORT_TYPE="RELAY"
      RENDEZVOUS_SVR_ADDR="10.0.0.11" RENDEZVOUS_SVR_PORT="7100"
      RELAY_SVR_ADDR="10.0.0.12"       RELAY_SVR_PORT="7101"
      ADMIN_SVR_ADDR="10.0.0.13"       ADMIN_SVR_PORT="7102" />
  <RELAY_SERVER_INFO TRANSPORT_TYPE="P2P"
      RENDEZVOUS_SVR_ADDR="10.0.0.21" RENDEZVOUS_SVR_PORT="7200"
      RELAY_SVR_ADDR="10.0.0.22"       RELAY_SVR_PORT="7201"
      ADMIN_SVR_ADDR="10.0.0.23"       ADMIN_SVR_PORT="7202" />

  <RELAY_SERVER CONNECT_TIMEOUT="5" RESPONSE_TIMEOUT="10" />
</RELAY_CONFIG>
```

* `TRANSPORT_TYPE="RELAY"` ⇒ `transportType = 2` (agent goes into
  `s_relayAgents`); anything else ⇒ `1` (`s_p2pAgents`).
* `ADMIN_SVR_ADDR/PORT` is the TCP endpoint the RA protocol client connects
  to. `RENDEZVOUS_*` / `RELAY_*` are copied into `S2C_START_VOICECHAT_RESULT`
  on a successful REGISTER (REPORT_voice.md §7, `L223254-223258`).
* Addresses are truncated to 16 chars + NUL (`char[17]`); ports to `uint16`.
* `CONNECT_TIMEOUT` / `RESPONSE_TIMEOUT` are **seconds** (original multiplies
  by 1000); omitted ⇒ 0 (BSS default, REPORT_voice.md §5). A zero connect
  timeout is clamped to 1 s in the keepalive thread to avoid a busy spin; a
  zero response timeout disables expiry (as in `IMPL_voice.md` open question 7).
* Search order: `RelayClient.xml`, `config/RelayClient.xml`,
  `config\RelayClient.xml`, `./config/RelayClient.xml`. Missing file / no
  `<RELAY_SERVER_INFO>` ⇒ no agents, `IsEnabled() == false`, subsystem inert.
* The shipped main config has `<VOICE_CHAT ENABLE="false"/>`
  (REPORT_interserver.md §9.5), so `ChatServer::Initialize` must not call
  `CreateRelayClients` in that case.

---

## 3. Exact extern symbols the integrator must provide

### 3.1 Required (link-time)

```cpp
// Declared in src/voice/VoiceSends.h; defined by the integrator.
// session = Session* for synchronous C2S results, or the Session* resolved
//           from a ncUuid (via SessionMng) for async relay callbacks/broadcasts.
// Return 0 = sent, non-zero = failure (4 = no session, 5 = SendPacket fail).
extern int VoiceTransportSend(void* session, const unsigned char* buf, int len);
```

This is the only **new** link dependency. I deliberately did **not** reuse
`ChattingPacketParserHandler::SetSendHook`: that hook is a private global with
no getter, and it cannot route the uuid-addressed callback responses that the
relay thread produces. One explicit hook keeps all voice bytes inside
`src/voice` and works for both the Session* and ncUuid paths.

If a stub is needed for a partial link, a valid no-op is:
`int VoiceTransportSend(void*, const unsigned char*, int) { return 5; }`
— do **not** ship it in production, or no voice result will ever reach a client.

### 3.2 Cross-dependencies resolved by identical local declarations (already implemented elsewhere in the reconstruction)

`VoiceSends.cpp` declares these global classes locally (original mangled names
and signatures) and binds to their existing definitions; no integrator action
needed as long as `src/chat/Registries.cpp` is linked:

```cpp
class SessionMng {
public:
    static SessionMng& GetInstance();
    Session* FindAndLock(const ncUuid& uuid);
    void     Unlock(const ncUuid& uuid);
};
class ChannelMng {
public:
    static ChannelMng& GetInstance();
    Channel* FindAndLock(unsigned int channelId);
    void     Unlock(unsigned int channelId);
};
class Channel { public: void GetMembers(std::vector<ncUuid>* out); };
```

`VoiceBridge.cpp` likewise declares `ChannelMng::GetInstance/FindAndLock/Unlock`
and locally mirrors `Channel` field offsets (`maxMember +0x8C`, `flags +0x90`,
`opId +0xC0`, `voiceState +0x11C`), binding to the `src/chat` implementations.

### 3.3 Wiring the entry points

`src/aux/AuxClients.cpp` (unchanged, owned by another agent) already contains:

```cpp
namespace voice { int CreateRelayAgents(IoThreadPool*, int); int StopRelayAgents(); }
int RelayClientAgent::CreateRelayClients(IoThreadPool* p, int n)
{ return voice::CreateRelayAgents(p, n); }
int RelayClientAgent::StopService() { return voice::StopRelayAgents(); }
```

So: call `RelayClientAgent::CreateRelayClients(pool, count)` **only** when
`<VOICE_CHAT ENABLE="true">`, and `RelayClientAgent::StopService()` on shutdown.
Both voice functions are declared in `src/voice/VoiceLifecycle.h`.

For the seven C2S packets, route the dispatcher to exactly **one** of these
paths (never both — they produce duplicate mangled names if both classes are
compiled):

1. `voice::Handler_{Activate,Deactivate,Start,Stop,Mute,Unmute,ChangeProperty}(Session*, int, char*)`
   — faithful, async, parses the packet, uses JobMng/RoomMng, declared in
   `VoiceBridge.h`. **This is the path this implementation makes live.**
2. `ChattingPacketParserHandler::Recv_C2S_*(Session*, int, char*)` forwarding
   bodies in `VoiceBridge.cpp` (same original signature) if the dispatcher is
   switched wholesale. The dispatcher's current `Recv_C2S_*(Session*, const
   unsigned char*)` / `ChatDomain::Voice_*` implementations in
   `src/protocol/ChattingPacketParserHandler.cpp` are the *other*, synchronous
   path and must be disabled when using (1) or (2).

---

## 4. RA (relay admin) opcode table recovered

Framing (`REPORT_interserver.md` §9.2, `RelayClientImpl::OnReceive` rva `0x53900`,
`HandlerState::Handle` rva `0x53C..`):

```
[u8 type][u16 length][body ...]     little-endian; length = whole frame incl. 3-byte header
reassembly cap 0x40000; single-frame cap 0x803; short bodies throw AVSerializationException
```

| Type | Name | Direction | Body (wire order) | Listener callback |
|---|---|---|---|---|
| `0` | PING / NULL | relay→chat | *(none)* | `OnRelayAdmPing()` (empty stub) |
| `1` | CREATE_ROOM | chat→relay | `u32 jobId, u32 maxUserCount, u32 timeStamp, u32 userCount, u16 ids, u32 ids[]` | — |
| `1` | CREATE_ROOM_RES | relay→chat | `u32 jobId, u32 result, u32 roomId, u32 f4, u16 count, count×{u32 userId, u8 authKey[16]}` | `OnRelayAdmRoomCreateRes(jobId,result,roomId,f4,users)` |
| `2` | DESTROY_ROOM | chat→relay | `u32 jobId, u32 roomId` | — |
| `2` | DESTROY_ROOM_RES | relay→chat | `u32 jobId, u32 roomId, u32 result, u32 unused` | `OnRelayAdmRoomDestroyRes(jobId,result,roomId)` |
| `3` | REGISTER_USER | chat→relay | `u32 jobId, u32 roomId, u32 srcId` | — |
| `3` | REGISTER_USER_RES | relay→chat | `u32 jobId, u32 roomId, u32 result, u32 srcId, u8 authKey[16]` | `OnRelayAdmRegisterUserRes(jobId,result,roomId,srcId,key)` |
| `4` | KICK_USER | chat→relay | `u32 jobId, u32 roomId, u32 srcId` | — |
| `4` | KICK_USER_RES | relay→chat | `u32 jobId, u32 roomId, u32 srcId, u32 result` | `OnRelayAdmPeerKickRes(jobId,result,roomId,srcId)` |
| `5` | ENTER_USER_RES | relay→chat | `u32, u32` | `OnRelayAdmPeerEnterRoom` (empty stub) |
| `6` | LEAVE_USER_RES | relay→chat | `u32, u32` | `OnRelayAdmPeerLeaveRoom` (empty stub) |
| `7` | ENTER_USER_TIMEOUT | relay→chat | `u32, u32` | `OnRelayAdmPeerEnterTimeout` (empty stub) |
| `8` | ROOM_IS_DESTROYED | relay→chat | `u32 roomId` | `OnRelayAdmRoomDestroyed(roomId)` |

`jobId` is the `JobMng` id (`(++m_jobIdSeq)|0x80000000`); it is the first u32 of
every request and the relay echoes it as the first u32 of every admin response,
which is how `OnRelayAdm*` finds the pending Job (REPORT_voice.md §1/§5).

Request encoders: `SendARCreateRoomReq` rva `0x53570`,
`SendARDestroyRoomReq` `0x536E0`, `SendARRegisterUserReq` `0x53770`,
`SendARKickUserReq` `0x53810`. Response decoders: `_HandleRACreateRoomRes`
`0x52CA0`, `_HandleRADestroyRoomRes` `0x52F10`, `_HandleRARegisterUserRes`
`0x53000`, `_HandleRAKickUserRes` `0x533C0`, `_HandleRARoomIsDestroyed`
`0x53500` (REPORT_interserver.md §9.2; disasm L83300–L83946).

---

## 5. Open questions (with citations)

1. **CREATE response field labels.** REPORT_interserver.md §9.2 describes the
   four u32s as "(roomId, ?, result, ?)" while REPORT_voice.md §4.3 says the
   listener receives "the 4 u32s in wire order" with callback signature
   `(jobId, result, roomId, f4)`. The implementation keeps
   `jobId, result, roomId, f4` (first field must be the echoed jobId for
   `JobMng::Find`; third is passed to `RoomMng::AddAndLock`). Verified against
   `OnRelayAdmRoomCreateRes` L224467/224560. Worth a packet capture to confirm
   against a real relay.
2. **DESTROY / KICK response field order** — `jobId, roomId, result, unused`
   and `jobId, roomId, srcId, result` respectively; the callback shuffles
   arguments (disasm L83481–L834F0 / L83825–L838F0). `IMPL_voice.md` §1–2
   records the same conclusion; named fields are not authoritative in the PDB.
3. **REGISTER response u32 count** — four plus the 16-byte key (disasm
   L83550–L83560), not five as stated in REPORT_interserver.md §9.2.
4. **authKey length** — 16 raw bytes but `WritePacket_S2C_START_VOICECHAT_RESULT`
   uses `strlen`, so the first NUL truncates it (REPORT_voice.md §11.3, §7).
   The owning-copy fix in `Room::m_authKeyStore` removes the dangling pointer
   without changing this observable truncation.
5. **Relay config filename / path** — the original receives the file path as
   an argument to `RelayClientAgent::LoadConfig(wchar_t*)` (rva `0xC2110`);
   the shipped XML does not reveal it. `RelayClient.xml` (and the three
   fallbacks above) are conventional; confirm with the deployment's config.
6. **System room re-create locks** — quirk §11.7 (double `RoomMng::Unlock` at
   L224307/L224312) is not reproduced literally; our `RoomMng::Remove` erases
   without relying on lock state. Whether `Hash::Remove` released the first
   lock remains undetermined (REPORT_voice.md §12).
7. **`responseTimeout == 0`** — BSS default is zero (REPORT_voice.md §5); this
   build skips expiry rather than expiring every job instantly
   (`IMPL_voice.md` open question 7). A production relay config should set it.
8. **Which dispatcher path survives integration** — the protocol agent's
   `ChatDomain::Voice_*` handlers (ChattingPacketParserHandler.cpp §8) and this
   subsystem's `voice::Handler_*` are distinct symbol sets. This document
   cannot change either owner's file; the integrator must pick one (§3.3).
9. **Mangled-name risk for local extern classes** — `SessionMng`,
   `ChannelMng`, `Channel::GetMembers` are redeclared locally in
   `VoiceSends.cpp` with identical global names/signatures so MSVC mangles to
   the same symbols as `src/chat/Registries.cpp`. A full link (not part of the
   `/c` compile check) is the definitive verification.
