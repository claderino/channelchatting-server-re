# IMPL_voice.md — voice-chat subsystem implementation

Scope: `src/aux/AuxClients.h/.cpp` (extension only), everything under new `src/voice/`.
No file in `src/framework`, `src/servers`, `src/protocol`, `src/chat`, `src/main` or `src/util`
was edited.

## Compile check

```
cd C:\serverside_re\channelchatting\ChannelChattingServer
powershell -NoProfile -ExecutionPolicy Bypass -File ..\analysis\compile_check.ps1 /D_CRT_SECURE_NO_WARNINGS ^
  src\aux\AuxClients.cpp src\voice\RelayClient.cpp src\voice\RoomMng.cpp ^
  src\voice\VoiceBridge.cpp src\voice\VoiceHandlers.cpp src\protocol\Packets.cpp
```

Result: **clean** (`/W3`, C++17, MSVC 14.44), no warnings or errors. With the shipped
`VOICE_CHAT ENABLE="false"` config, `ChatServer::Initialize` never calls
`RelayClientAgent::CreateRelayClients`, so the whole subsystem is inert.

## Files delivered

| File | Contents |
|---|---|
| `src/aux/AuxClients.h/.cpp` | `RelayClientAgent` turned from a stub into the full public surface: seven static entry points, lifecycle (`CreateRelayClients`, `StopService`), five relay callbacks + `OnDisconnected`, opaque `m_impl`, `m_relayId`. |
| `src/voice/RelayClient.h/.cpp` | `IRelayClient`/`RelayClientImpl`, `RelayClientListener`, RA framing, request encoders, bounds-checked response decoders (`AVSerializationException`), raw WinSock TCP client + receive thread, `RelayClientConfig` / `RelayClientGlobalConfig` and a small `RelayClient.xml` reader. |
| `src/voice/RoomMng.h/.cpp` | `Room` (member roster, mute/kick, owning auth-key store), `RoomMng` (dual-key channel/room lookup, `CreateSrcId`), `JobMng` (`GetJobId`, `Find`, `Remove`, `TakeExpired`, `TakeAll`). `Job`/`MemberInfo` are reused from `chat/Domain.h` (identical PDB layouts) instead of being redefined. |
| `src/voice/VoiceBridge.h/.cpp` | Narrow extern bridge to `ChannelMng`, `AccountServer` and `ChattingPacketParserHandler`; forwarding definitions for the seven handlers with the original member signatures. |
| `src/voice/VoiceHandlers.cpp` | The seven C2S handlers, all seven `RelayClientAgent` statics, the four completion callbacks + room-destroyed/disconnect, `JobMng::CheckTimeout` and `KeepAlive` threads, deferred START queue (`PushReq`/`PopReq`/`PopReqAll`), config-driven pool creation. |

## Relay (RA) protocol as implemented

Framing (`REPORT_interserver.md` §9.2; disasm L84175 `OnReceive`, L84456 `HandlerState::Handle`):

```
[u8 type][u16 length][body ...]      little-endian, length = whole frame incl. 3-byte header
```

* Reassembly buffer: grows to `0x40000` bytes, `OutputDebugStringW(L"Exceed MAX_RECVBUFF_SIZE")`
  over the cap; frame sanity cap `0x803`; partial frames retained (L84175–L84295).
* `HandlerState::Handle` strips the 3-byte header and dispatches by `type` to a 9-slot
  table (L83261–L83288): 0 PING/NULL, 1 CREATE, 2 DESTROY, 3 REGISTER, 4 KICK,
  5 enter, 6 leave, 7 enter-timeout, 8 room-destroyed.
* Requests (L83948–L83912), all with `jobId` as the first body u32 (the transaction id
  echoed by the relay, which is how `OnRelayAdm*` finds the `Job`):
  * type 1: `u32 jobId, u32 maxUserCount, u32 timeStamp, u32 userCount, u16 ids, u32 ids[]`
  * type 2: `u32 jobId, u32 roomId`
  * type 3: `u32 jobId, u32 roomId, u32 srcId`
  * type 4: `u32 jobId, u32 roomId, u32 srcId`
* Responses (field order recovered from the argument shuffles in the four `_HandleRA*Res`
  functions; callback argument order is **not** wire order):
  * `RA_CREATE_ROOM_RES` (L83300): `jobId, result, roomId, f4, u16 count, count×{u32 userId, u8 key[16]}`
    → `OnRelayAdmRoomCreateRes(jobId, result, roomId, f4, users)`.
  * `RA_DESTROY_ROOM_RES` (L83481): `jobId, roomId, result, f4`
    → `OnRelayAdmRoomDestroyRes(jobId, result, roomId)`.
  * `RA_REGISTER_USER_RES` (L83550): `jobId, roomId, result, srcId, u8 key[16]`
    → `OnRelayAdmRegisterUserRes(jobId, result, roomId, srcId, key)`.
  * `RA_KICK_USER_RES` (L83825): `jobId, roomId, srcId, result`
    → `OnRelayAdmPeerKickRes(jobId, result, roomId, srcId)`.
  * `RA_ROOM_IS_DESTROYED` (L83948): `u32 roomId`.
* Every fixed-width read goes through `RelayReader::u8/u16/u32/bytes`, which throws
  `AVSerializationException` on a short body, matching the original's
  `_TI2 ?? AVSerializationException` throws (e.g. L832CD–L832F8). `OnReceive` catches it
  and drops the frame, exactly like `HandlerState<>::Handle` returning false.
* Keepalive: a background thread periodically reconnects agents whose TCP client is down
  (the original's `KeepAlive` thread, L221979); job timeout is a 1 s tick calling
  `JobMng::CheckTimeout`-equivalent logic (rva `0xC8B90`, L225958).
* Configuration: `RelayClient.xml` (or `config/RelayClient.xml`) supplies
  `<RELAY_SERVER_INFO>` entries (`ADMIN_SVR_ADDR/PORT` are used for the TCP connect;
  `RENDEZVOUS_*` and `RELAY_*` are returned in the START result) and
  `<RELAY_SERVER CONNECT_TIMEOUT RESPONSE_TIMEOUT>`. Missing file ⇒ no agents created,
  so voice stays inert even if the main XML enables it.

## Behaviour reproduced

* maxSpeaker clamping: `min(channel->maxMember, configCap)` with default cap 24
  (`REPORT_voice.md` §3.1/§3.7, L240878–L240976, L250184–L250261).
* Agent selection: ACTIVATE by packet `transportType` (1⇒P2P pool, 2⇒relay pool,
  else `0x34A`); all other ops by `channel->flags & 0x40` (L219494, L218992).
* Result codes `0x2BC/0x2C6/0x33E/0x33F/0x340/0x341/0x342/0x343/0x344/0x345/0x346/
  0x347/0x348/0x349/0x34A/0x384+n/0xFFFF` exactly as in the §9 table.
* Quirk §11.1: `flags == 0` (not `voiceState`) in START and DEACTIVATE ⇒ `0x33F`.
* Quirk §11.2: timeout/disconnect do not clear `voiceState` (stays 1 ⇒ later ACTIVATE
  returns `0x33E`).
* Quirk §11.4: `f4`/`users` of the CREATE response ignored; the roster is copied from
  the old `Room` on system re-create.
* Quirk §11.5/§11.6: pool selection difference and the `GetRelayAgent` lock leak on the
  empty-vector path are preserved (the unlock is skipped before returning `0x342`).
* Quirk §11.9/§11.10: the second handler argument is ignored; START/STOP do no operator
  or channel-membership check in the C2S handler.
* Quirk §11.11: the four `OnRelayAdmPeer*` callbacks remain no-ops (declared in the
  listener with empty default bodies).
* §11.3 **deliberate fix**: `MemberInfo::authKey` in the original aliases the relay
  callback's 16-byte stack buffer (dangling after return). Here `Room::AddMember` keeps an
  owning copy in `Room::m_authKeyStore` and stores a pointer to it; `WritePacket`'s
  `strlen()` truncation at the first NUL is still observable.

## Extern assumptions (bridge surface)

`VoiceBridge.cpp` declares the foreign classes locally (it does **not** include
`servers/Servers.h` or `protocol/ChattingPacketParserHandler.h`) and therefore binds to the
original MSVC-mangled symbols. Exact signatures relied upon:

* `ChannelMng& ChannelMng::GetInstance()` — note **reference** return, matching
  `chat/Registries.h`; `Channel* ChannelMng::FindAndLock(unsigned int)`;
  `void ChannelMng::Unlock(unsigned int)`. `Channel` offsets checked with
  `static_assert` (`maxMember +0x8C`, `flags +0x90`, `opId +0xC0`, `voiceState +0x11C`).
* `AccountServer::GetChannelMaxSpeakerLimit()`, `GetChannelMaxUserLimit()`.
* `AccountServer::Send_S2C_{ACTIVATE,DEACTIVATE,START,STOP,MUTE,UNMUTE,CHANGE_VOICECHAT_PROPERTY}_RESULT(ncUuid, ...)`
  and `AccountServer::Broadcast{VoicechatActivated,VoicechatDeactivated,VoicechatStarted,
  VoicechatStopped,UserMuted,UserUnmuted,VoicechatPropertyChanged}(...)`, with the
  signatures copied verbatim from `pdb_dump/functions.txt` (see `VoiceBridge.h`).
* `ChattingPacketParserHandler::GetInstance()` and its seven
  `Send_S2C_*_RESULT(Session*, ...)` helpers.

At the time of the compile check these `AccountServer`/`ChattingPacketParserHandler`
voice statics are **not defined anywhere else** in the reconstruction, so a full link
will need them or an adapter. The compile check is `/c` only, as specified.

### Integration note — concurrent dispatcher work

`protocol/ChattingPacketParserHandler.cpp` was extended by another agent while this
subsystem was being built. Its seven `Recv_C2S_*` handlers have signature
`(Session*, const unsigned char*)` (no `int`), call `ChatDomain::Voice_*` and send an **immediate**
S2C result. They are a different symbol set from the faithful handlers here:

* `voice::Handler_{Activate,Deactivate,Start,Stop,Mute,Unmute,ChangeProperty}(Session*, int, char*)`
  in `VoiceHandlers.cpp` — faithful, async, packet-parsing handlers.
* `ChattingPacketParserHandler::Recv_C2S_*(Session*, int, char*)` forwarding bodies in
  `VoiceBridge.cpp` — same original signature as the binary, so they can be declared on
  the real handler class if the dispatcher is switched to the faithful path.

`ChatDomain::Voice_*` (declared in the dispatcher's extern block) is **not** implemented
here: its signatures omit `reqUser`, so it cannot faithfully feed the operator check
(`Channel::opId`, REPORT_voice.md §6). Decide at integration time which path to keep;
do not define both with the same mangled names.

## Open questions / citations

1. **Exact `RA_DESTROY_ROOM_RES` field order** — the third u32 is `result`, the fourth is
   unused by the listener (disasm L83481–L834F0); the report §9.2 calls both "u32s" without
   naming them. Verified against `OnRelayAdmRoomDestroyRes` L223668 (`cmp [rsp+140],0/2`
   for result, `FindAndLock2([rsp+148])` for roomId).
2. **`RA_KICK_USER_RES` field order** — `jobId, roomId, srcId, result`; the callback
   shuffles `r8d` and the stack argument (disasm L83825–L838F0; `OnRelayAdmPeerKickRes`
   L222510 checks result at `[rsp+1F0]` and uses `[rsp+1F8]` for `FindAndLock2`).
3. **Number of u32s in REGISTER response** — read in full (L83550–L83560): four, not
   five as stated in REPORT_interserver.md §9.2; the fifth value is the 16-byte key.
4. **`authKey` length** — 16 raw bytes, but `WritePacket_S2C_START_VOICECHAT_RESULT::Write`
   uses `strlen`, so the first NUL truncates it (REPORT_voice.md §11.3, §7).
5. **`RELAY_SERVER_INFO` transport mapping** — `TRANSPORT_TYPE="RELAY"` ⇒ agent index 2,
   otherwise 1 (REPORT_interserver.md §9.1); original config file path is passed to
   `LoadConfig` by the caller and is not visible in the shipped XML — `RelayClient.xml`
   is the conventional name used here.
6. **System room re-create locks** — quirk §11.7 (double `RoomMng::Unlock` at L224307/
   L224312) is not reproduced literally; our `RoomMng::Remove` erases without relying on
   the lock state. Whether `Hash::Remove` released the first lock remains undetermined
   (REPORT_voice.md §12).
7. **CheckTimeout with `responseTimeout == 0`** — the original's BSS default is zero
   (REPORT_voice.md §5); this implementation skips expiry when the config value is 0
   rather than expiring every job immediately.
