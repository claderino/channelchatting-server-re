# IMPL_handler.md — client-facing packet handler reconstruction

Files produced (all under `ChannelChattingServer/src/protocol/`):

| file | contents |
|------|----------|
| `ChattingPacketParserHandler.h` | extended stub: dispatch/login/kick/chat API, `ChatResult` code table, `ChattingHandler_AuthenticateUserResult` free entry point |
| `ChattingPacketParserHandler.cpp` | full pipeline, dispatch table, login flow, channel ops, chat + papering, GM-adjacent queries, voice handlers, `KickSession` |
| `TwoFish.h` / `TwoFish.cpp` | self-contained Twofish ECB (128/192/256-bit key), `makeKey` / `cipherInit` / `blockDecrypt` / `Decrypt` (returns BITS), `HexToKey` |

No files outside `src/protocol/` were modified. `Packets.h/.cpp` and `PacketIds.h` were consumed as-is.

## Compile / correctness verification

```
powershell -NoProfile -ExecutionPolicy Bypass -File \
  C:\serverside_re\channelchatting\analysis\compile_check.ps1 \
  /D_CRT_SECURE_NO_WARNINGS \
  ...\src\protocol\ChattingPacketParserHandler.cpp \
  ...\src\protocol\TwoFish.cpp \
  ...\src\protocol\Packets.cpp
```

Result: **clean** (`cl /c /std:c++17 /W3`, no errors, no warnings from these files). `Packets.cpp` was included as required.

(A wider whole-project compile currently fails inside `src/chat` — `ChatSupport.h`
vs `FrameworkCommon.h` redefinitions of `CriticalSection` / `ScopeLock` /
`AutoDestroyWrapper`, and `Domain.h` vs `Servers.h` redefinition of
`AccountServer`. Those files belong to the domain/framework agents and were
not touched here.)

Twofish was verified against the LibTomCrypt Twofish-128 known-answer vector
(key `9F589F5C…C35A`, CT `019F9809…FBC3` → PT `D491DB16…5419`) with a temporary
linked test harness in `analysis/obj/tf_test.cpp`; output was
`DECRYPT OK` and `Decrypt(64 bytes) == 0x200`, matching the 0x200 check in
`IsValidSignature` (report §4.1, disasm:L238267‑238376).

## What is implemented

### §3 dispatch pipeline
- `ProcessPacket(Session*, char*, int)`: `InterlockedIncrement(s_processedPackets)`,
  read `type = u16 @ buf+2`, pre-login gate (only `0x4030` / `0x4006` / `0x4005`
  forwarded to `Prerecv_*`; everything else drops via Gate/Disconnect), duplicate
  login drop, `!logged` gate (only `0x00FF` passes), CHECK_SEQ branch,
  `IsValidTraffic()`, keep-alive early exit, `PreprocessMessage`, `HandleMessage`,
  unknown-type drop, `LogState()`.
- `PreprocessMessage`: type-keyed throttling for the 12 types listed in report
  §3.2, returning `true` = drop/penalty.
- `HandleMessage`: the complete dispatch table (report §3.3) including all
  `0x4901..0x4919` voice types; unknown returns `1`.

### §4 login
- `Prerecv_C2S_SIGNATURE_LOGIN`: parse, `0x40`-byte blob check → `0xFFF`,
  `IsValidSignature` → `PreprocessLogin`, error → `S2C_LOGIN_RESULT` with code.
- `IsValidSignature`: Twofish decrypt under the 16-byte hex-parsed key; checks
  `0x200` bits, gameID @+0x00, gameServerID @+0x04, gameUserID @+0x0C, ASCII
  signature @+0x14 (`"BNS-CHATTING-START"`), `i32` unix time @+0x20 within
  `ALLOWED_DIFFTIME` seconds of `time(NULL)`.
- `Prerecv_C2S_NP_LOGIN`: sets `clientType` before `PreprocessLogin`, registers
  gate session for `clientType == 2`.
- `Prerecv_C2S_VERSION_INFO`: `S2C_VERSION_INFO_RESULT` (0x4031).
- `PreprocessLogin<PKT>` template: `GetHandle`, `IsValidChatName` (empty → 0xFFF,
  >64 → 0x6E), double-login → 0x6A, then caches uuid / gameID / gameServerID /
  chatName / playncName / gameName / loginMsgIndex on the session and registers
  it with `LoginReqSessionMng`.
- `Recv_C2S_SIGNATURE_LOGIN` / `Recv_C2S_NP_LOGIN`: `RequestAuthentication`
  (A2G) / `SendLoginToken` (WebGate); failure → `0x3E8`.
- `ChattingHandler_AuthenticateUserResult` and the static
  `AuthenticateUserResult`: G2A/WebGate completion — resolve+remove login
  session, propagate rejection code, double-login check, populate `User` fields
  (`state=1`, `flag|=1|2`, `dbCharacterID`, names, clientType), send final
  `S2C_LOGIN_RESULT` with `nextSeed`.
- `Send_S2C_LOGIN_RESULT` uses `{msgIndex, result, nextSeed}` and advances
  `session->seed` (report §4.2, `WritePacket_S2C_LOGIN_RESULT` rva 0x210A0).

### §5 chatId / address
- `Recv_C2S_GET_CHAT_ID_FROM_GLOBAL` → `UserCache::FindAndLock(chatName)` →
  `dbCharacterID` or `0x66`.
- `Recv_C2S_GET_CHAT_SERVER_ADDR` → ip/port bridge or `0x334`.

### §6 channels
- Join (`0x400D`), open-channel join (`0x4010`), create (`0x400B`), create+join
  (`0x4032`), leave (`0x0012`), member/banned-member queries (`0x4014/0x4016`),
  ban/unban (`0x401B/0x4020`), search (`0x4022`), operator change (`0x4024`),
  property change (`0x4027`).
- `ProcessJoin` reproduces the report's ordering: name lookup → `0x2BC`, guild
  channel async path (→ `0x38F` if auth unavailable), closed (`0x8`) → `0x2CD`,
  `JoinChannel` result handling (`0x2C2` treated as OK), session re-fetch,
  full `S2C_JOIN_CHANNEL_RESULT` / `S2C_CREATE_AND_JOIN_CHANNEL_RESULT` payload
  (op id, member list, password, maxMember, isPublic) and join broadcast.
- Create applies the `race == 0x63` / session-race → `0x2BD` gates and name
  availability → `0x2C1`, then delegates asynchronously to the control plane.

### §7 chat + papering
- `Recv_C2S_CHANNEL_CHATTING` / `_EX` share `HandleChat`: mute gate `0x2CE`,
  consistency kicks `0xFFF`, `broadcast == false` → `0x2D1`, spammer-protect
  flag `0x10` exemption, membership check, messageType==0 rate limiting
  (channel/user papering → `0x2C8`, first offense kicks), GM window → `0x2CF`,
  ChatGuard busy → `0x2C9`, counters, member broadcast, optional spam report.
- `CheckChannelPapering` / `CheckUserPapering` implement the exact token-bucket
  algorithm and constants (block/refill/exhaust) from report §7.1
  (disasm:L237092‑237402); config values are seconds in XML and multiplied by
  1000 in `Init()`.

### §8 / §10 / §11
- All seven voice handlers read their packet, call the relay bridge and emit the
  correct S2C result + member broadcast packets.
- `Recv_C2S_SPAMMER_REGIST` queues a ticket and answers `S2C_SPAMMER_REGIST_RESULT`.
- `KickSession`: `LogState()` for causes `0x2C8/0x391/0xFFF`, send
  `WritePacket_S2C_KICK {recvGameUserId, cause}`, then Gate removal or
  `Disconnect(cause)` (report §11, disasm:L275965‑276068).

## Result codes used
Same table as report §4.5 / §6.7 / §7 and `ChatResult` in the header:
login `0/0x6A/0x6E/0xFFF/0x3E8/0x323/0x324/0x325/0x32D/0x32E/0x32F`;
channel `0x2BC/0x2BD/0x2BE/0x2BF/0x2C0/0x2C1/0x2C2/0x2C3/0x2C4/0x2C6/
0x2C7/0x2CD/0x38F`; chat/kick `0x2C8/0x2C9/0x2CE/0x2CF/0x2D1/0x391`;
lookup `0x66`, address `0x334`.

## Domain bridge (extern symbols the other agent must provide)

`ChatDomain::*` in `ChattingPacketParserHandler.cpp` (compile check uses `/c`,
so these are intentionally unresolved). Groups:

- `UserCache_*`: `FindAndLock(ncUuid)`, `FindAndLockName`, `AddAndLock`,
  `Unlock`, `GetUserId`, `GetUser`.
- `SessionMng_*` / `LoginReq_*`: `FindAndLock`, `AddAndLock`, `Remove`, `Unlock`.
- `ChannelMng_*`: `FindAndLock(name|id)`, `Unlock`, `Remove`,
  `IncrementChatting`, `IncrementChannelDestroyed`, `Search`,
  `SetChannelPublic`.
- Channel primitives: `JoinChannel`, `JoinOpenChannel`, `LeaveChannel`,
  `BanFromChannel`, `UnbanFromChannel`, `ChangeChannelProperty`,
  `ChangeChannelOperator`, `Channel_FindMember`, `Channel_GetMembers`,
  `Channel_GetBanned`, `RequestCreateChannel`.
- Auth: `CheckDoubleLogin`, `RequestAuthentication`,
  `RequestGuildAuthentication`, `SendLoginToken`, `GetServerAddressAndPort`.
- Transport/lifecycle: `DisconnectSession`, `RemoveSessionInGate`,
  `RegisterSessionInGate`, `GetCheckSeq`, `LogState`, `SendS2CToUuid`.
- Broadcast/report: `BroadcastChannelChatting`, `BroadcastUserJoined`,
  `BroadcastUserLeft`, `BroadcastChannelPropertyChanged`,
  `BroadcastChannelOperatorChanged`, `SendUserSpamReport`, `QueueSpamReport`,
  plus the seven `BroadcastVoice*` helpers.
- Voice: `Voice_Activate`, `Voice_Deactivate`, `Voice_Start`, `Voice_Stop`,
  `Voice_Mute`, `Voice_Unmute`, `Voice_ChangeProperty`.
- `Session` methods (signatures as in `src/chat/Domain.h`): `GetHandle`,
  `IsLoggedIn`, `IsValidTraffic`, `Disconnect()`, `Disconnect(int)`,
  `AddChannel`, `RemoveChannel`, `AddGuildChannelJoinReq`,
  `TakeGuildChannelJoinReq`; `ChatGuard::IsChatBusy`, `ChatGuard::Add`.

### Send path
The framework is a stub with no `Session::SendPacket`. Exposed
`ChattingPacketParserHandler::SetSendHook(SendHook)`, where
`SendHook = int (*)(Session*, const unsigned char*, int)`. The internal
`SendPkt<PKT>()` calls `GetLength()` then `Write()` then the hook. Default is a
no-op; whoever wires the real IOCP send path should install the hook once at
startup. This is the one intentional deviation from the original's direct
`SendPacket<WritePacket_*>()` path.

## Open questions / approximations (with disasm citations)

1. **`rand16()` seed generator.** Report §3.1 (`CHECK_SEQ` at disasm:L259620‑)
   and §4.2 (`nextSeed = rand16(session->seed)`, `Send_S2C_LOGIN_RESULT` rva
   0x000D9890) name the helper but its body is not in the report. I compare the
   incoming seq directly to `session->seed` and generate `nextSeed` with a
   deterministic LCG. Replace both with the original `rand16` if its disasm is
   recovered.
2. **Preprocessor internals.** Report §3.2 (disasm:L257233‑257342) lists the
   12 type→preprocessor mappings but only says they throttle via
   `IsValidTraffic` / `penaltyCount` (channel-chat preprocessor rva 0x000E33D0,
   len 0xF0, uses `channelLockIndex`/`arrivedPacket`). `PreprocessMessage`
   currently uses a generic 20-requests/second window. Exact thresholds and the
   `channelLockIndex` striped-lock interaction remain to be transcribed.
3. **Guild-channel async continuation.** `JoinGuildChannel` (rva 0x000DD2D0)
   and the `G2A_AUTHENTICATE_GUILD_RESULT` handler are not in this file (they are
   on the A2G pipeline); the bridge `RequestGuildAuthentication` must route the
   result back into `ProcessJoin(..., fromUser=false)`.
4. **UIC / Tencent create gate.** Report §6.5 (rva 0x000E4D50, disasm:L257762)
   describes `ProcessUICCreateChannel`; since `<TENCENT_EXTENTION>` is disabled
   in all sample configs and the config skeleton exposes no enable flag for
   `s_CheckRoomCreateEnable`, the gate is currently a no-op. Same for the
   log/TLog forwarding in step 6-7 of §7.
5. **GM packets (0x48xx)** run on `ManagementServer`'s own pipeline and
   `commandQueue` (report §9), not through `ChattingPacketParserHandler` — not
   implemented here. `KickUser` / `ChangeChattingAvailable` entry points should
   call `KickSession` / flip `chattingAvailable` respectively.
6. **Domain.h ncUuid collision.** `src/chat/Domain.h` both includes
   `PacketPrimitives.h` and redeclares `ncUuid`; it therefore cannot be included
   in a TU that also includes `Packets.h`. I mirrored the needed structs locally
   with byte-exact offsets (static_asserted where possible) instead. If the
   domain agent removes the duplicate declaration, this file can switch to the
   real headers without changing any call sites.
7. **CHECK_SEQ config access** is via the bridge `ChatDomain::GetCheckSeq()`
   rather than `AccountServer::GetCheckSeq()` (rva 0x000287E0), because the
   `AccountServer` skeleton in `src/servers/Servers.h` has no such method.
8. **Spam-report ticket fields** (report §10) are reduced to the three string
   fields present in the packet; the full `ChatTicketRequestMsg` construction
   (rva 0x000DB620) depends on `s_spamLogSendCount`, registrar type, game type,
   location and QQ-id resolution, which the config skeleton does not expose.
