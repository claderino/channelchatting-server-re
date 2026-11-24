# IMPL_chatdomain.md — chat-domain implementation notes

Owner scope: **`ChannelChattingServer/src/chat/*` only**. All new/modified files are
inside that directory. The document `REPORT_chatlogic.md` and the PDB-generated
`src/chat/Domain.h` were used as the specification; uncertain details were
checked against `analysis/disasm_readable.txt` (line numbers below are
`disasm:Lnnnnn`).

## 1. Files delivered

| file | contents |
|------|----------|
| `src/chat/ChatSupport.h` | local shims: `ChatCriticalSection`, `ChatScopeLock`, `ChatAutoDestroyWrapper`, `CopyString<N>`, `DirOnline`, `SuffixTreeMatch`, generic `Array<T,Key,LOCKMODE,USEKEY2>` |
| `src/chat/Hash.h` | striped-lock `Hash<T,K,H1,BUCKETS,LOCKMODE,USEKEY2,KEY2TYPE>` (12000 buckets, 256 primary + 256 secondary stripes, key2 secondary lookup, per-thread LIFO lock groups so `Unlock(key)` works after a lookup by channel name) |
| `src/chat/Registries.h` / `.cpp` | real `UserCache`, `SessionMng`, `LoginReqSessionMng`, `Directory`, `ChannelMng` |
| `src/chat/SuffixTree.h` / `.cpp` | channel-name suffix tree (`Add`/`Remove`/`Find`/index helpers) |
| `src/chat/ChannelOps.h` | result-code enum `chatdomain::ChannelResult` and free-function declarations |
| `src/chat/Channel.cpp` | `JoinChannel`, `LeaveChannel`, `BanFromChannel`, `UnbanFromChannel`, `ChangeChannelProperty`, `ChangeChannelOperator` |
| `src/chat/Papering.h` / `.cpp` | `PaperingRuleConfig`, `CheckChannelPapering`, `CheckUserPapering`, `CheckSpecialChar`, `PaperingNow()` (GetTickCount) |
| `src/chat/Domain.cpp` | User/UserGameInfo/Channel/ChatGuard/ScopeSession/small-POD methods, AccountServer-limit mirror |
| `src/chat/SessionDomain.cpp` | Session/SessionWrapper/DirEntry methods (renamed from `Session.cpp` to avoid the obj-name collision with `src/framework/Session.cpp` in the shared compile-check output directory) |
| `src/chat/ChatDomainBridge.cpp` | the `namespace ChatDomain` entry points consumed by `src/protocol/ChattingPacketParserHandler.cpp` |
| `src/chat/Domain.h` | kept the PDB layouts; added the previously comment-only method declarations, reordered a few class definitions so dependent members are complete, removed duplicate/stub classes |
| `src/chat/ChatServer.cpp` | registry singletons now come from `Registries.cpp`; boot sequence untouched |

## 2. Behaviour implemented

### 2.1 Hash container (`Hash.h`)
* 12000 buckets (`std::list<T>` per bucket → stable object addresses while a
  lock is held), `H1` multiplier (1666727 / 4369061), 256 stripe locks for the
  primary key and 256 for the secondary key (key2 = `const wchar_t*` channel
  name; `USEKEY2=1` only for `ChannelMng`).
* `FindAndLock(key)` locks one primary stripe; `FindAndLock2(key2)` locks one
  secondary stripe **and all primary stripes in ascending order** so the bucket
  scan is safe; `AddAndLock*` and `Remove` take the locks in the same order
  (secondary → primary ascending), preventing lock-order inversions.
* Locks actually held are recorded in a `thread_local` LIFO group, so
  `Unlock(channelId)` releases the lock acquired by `FindAndLock(name)` —
  exactly the original's contract (disasm:L40176 followed by disasm:L7249).
* `GetHashLockCount()` / `GetHashLockCount2()` / `GetLockCount()` feed the
  `LogState()` counters `k1` / `k2`. `ChannelMng` additionally keeps the
  original `nLockChannelMng` counter (incremented in `FindAndLock`, decremented
  in `Unlock`, disasm:L7242/L7258).

### 2.2 Registries
* `UserCache`: `userMap` + `userNameMap` + one critical section; `AddAndLock`,
  both `FindAndLock` overloads, `GetUser`, `GetUserId`, `Unlock`, all three
  removal variants, `GetSize`, `GetLockCount`.
* `SessionMng`: hash + `nSessionObject` counter, `FindAndLock`, `FindFromUuid`,
  `Add`, `Remove`, `Unlock`, object-count helpers.
* `LoginReqSessionMng`: `FindAndLock`, `AddAndLock`, `Remove(uuid,int)`, `Unlock`.
* `Directory`: `SetOnline` (adds entry if absent, stamps `accessTime`),
  `RemoveEntry`, size/lock introspection. `DirOnline` values are the original
  enum from `pdb_dump/enums.txt:L862` (`DIR_NOT_EXIST=0, DIR_OFFLINE=1,
  DIR_ONLINE=2`).
* `ChannelMng`: `seq` counter, both suffix trees, created/destroyed/chatting
  counters, broadcast flag, `FindAndLock` (id or name), three `AddAndLock*`
  forms, `Remove`, `Unlock`, `CreateChannelId`, `Search`,
  `GetOpenChannelList`, `SetChannelPublic`.
  * `CreateChannelId()` reproduces disasm:L46615: `++seq` **OR 0x80000000**
    (`lock xadd; inc; bts eax,31`), not a plain `seq++` as the report's prose says.
  * `channelBroadcast` defaults to **true** (disasm:L23576: `mov byte[+0xD4],1`).
  * `AddAndLock(name,isPublic)` adds to `suffxTree` when `isPublic`
    (disasm:L46537-L46544); `AddAndLock2(name)` sets
    `channel->broadcast = GetChannelBroadcast()` and adds to
    `openChannelSuffixTree` (disasm:L46587-L46602).

### 2.3 Channel operations (exact result codes, §6.7 / §12)
* `JoinChannel`: 0x2C2 member → 0x2C3 banned → 0x2C7 full (`>= maxMember`) →
  0x2BF wrong password (`flags&2`, non-null password, `wcscmp`) → 0x2BD race
  mismatch (`race != 0xFFFF && channel->race != race`) → add member, 0.
  Verified byte-for-byte against disasm:L292401-292491.
* `LeaveChannel`: sets `*outEmpty` even on the failure path (disasm:L292289),
  returns 0x2C4 when not a member, hands the operator role to `member[0]` when
  the leaver was the operator and members remain (disasm:L292342-L292371).
* `BanFromChannel`: op check 0x2C6, member check 0x2C4, already-banned 0x2C3,
  adds `UserInfo{uuid, chatName}` from `UserCache`, removes the member
  (disasm:L292640-292770). `UnbanFromChannel`: 0x2C6 / **0x2C5** (not banned;
  disasm:L292241) / remove.
* `ChangeChannelProperty`: op check 0x2C6; password length >16 → 0x2C0;
  maxMember `<2` or `> AccountServer::GetChannelMaxUserLimit()` → 0x2BE;
  non-empty password sets `flags|2` and copies it, empty password clears
  `flags&~2`; maxMember written as `uint16` (disasm:L292546-292627).
  The password restriction is applied only when `isPublic == 0` and
  `propertyFlag & 2` (disasm:L292564).
* `ChangeChannelOperator` (0x2C6 / 0x2C4, disasm:L292143).

### 2.4 Papering (`Papering.cpp`)
Verbatim §7.1 algorithm (and disasm:L237092 / L237287):
`blockedTime` window → optional session-level window → `elapsed = now -
lastChatTime`, `perUnit = term/max`, decrement / refill / full reset → if
`availableCount == 0`: `outNewBlock = true`, `blockedTime = now`, return true.
`now` is `GetTickCount()` (`PaperingNow()`); all rule constants are already in
milliseconds (the XML seconds are multiplied by 1000). Defaults:
120000/4/4000 (channel), disabled/120000/4/12000 (user).
`CheckSpecialChar` tests `! @ # $ % ^ & ( )`.

The protocol layer also contains its own private copy of the papering checks
(`ChattingPacketParserHandler.cpp:L1333/L1373`); both implement the same
algorithm. `Papering.cpp` is the standalone chat-domain implementation and is
wired through `PaperingRules()` / `Set*PaperingRule()`.

### 2.5 `ChatDomain` bridge (`ChatDomainBridge.cpp`)
Implemented every registry/channel entry point declared by the protocol layer
(`ChattingPacketParserHandler.cpp:L170-264`): UserCache/SessionMng/LoginReq
wrappers, ChannelMng find/unlock/remove/counters/search/set-public,
Join/Leave/Ban/Unban/ChangeProperty/ChangeOperator, Channel_FindMember,
Channel_GetMembers/GetBanned, `JoinOpenChannel` and `RequestCreateChannel`.
`JoinOpenChannel` creates on demand via `AddAndLock2`, enforces the join rules,
and returns the channel id. `RequestCreateChannel` checks name availability,
creates via `AddAndLock(name,isPublic)`, sets race/opId/voice/password.
Functions owned by other agents (auth, A2G/WebGate, broadcasts, voice, gate,
LogState, spam reporting) were left for them.

## 3. Decisions / deviations from the report's prose

1. **Local shims.** The framework skeleton did not provide `CriticalSection`,
   `ScopeLock`, `AutoDestroyWrapper`, `Array` or `DirOnline`, so `ChatSupport.h`
   defines chat-local equivalents named `ChatCriticalSection`,
   `ChatScopeLock`, `ChatAutoDestroyWrapper` (prefix avoids ODR clashes with
   `src/framework/FrameworkCommon.h`, which defines the unprefixed names).
   `TcpSession`/`PacketParser` remain forward-declared; the chat
   `ChatAutoDestroyWrapper` deliberately does not delete its pointer (the
   framework owns sessions).
2. **Domain.h cleanup.** The generated header was not compilable as shipped:
   it defined `ncUuid` twice (also in `util/PacketPrimitives.h`), referenced
   helper classes before their definitions, and contained stub registry /
   `AccountServer` classes owned by other files. It now keeps all PDB layouts
   and method lists (as comments + declarations) but: `ncUuid` is defined only
   in `PacketPrimitives.h`; `UserGameInfo`/`UserInfo`/`ChannelMember`/
   `ChatGuard` precede their users; the registry stubs live in `Registries.h`;
   `AccountServer` lives in `src/servers/Servers.h`. `Session::GetHandle()`
   returns `void*` to match the protocol bridge's symbol
   (`?GetHandle@Session@@QEAAPEAXXZ`).
3. **Suffix tree internals.** The PDB method surface is preserved, but the
   tree is an uncompressed suffix trie (one-character edge labels, `next` child
   chain) rather than the original's compressed Patricia tree. It is
   observationally equivalent for the server's operations: `Add(name,id)`
   inserts every suffix, `Find(substring)` yields the node whose `index` holds
   the matching channel ids, `Remove` prunes dead branches. `Match()` returns
   the original enum (`SUB/SUPER/LESS/…/EQUAL`, enums.txt:L868).
4. **Lock ordering.** `FindAndLock2`/`AddAndLock(key,key2)` hold a secondary
   stripe plus all primary stripes; the chat code never nests a primary-key
   lookup inside a secondary-key lookup, so the two acquisition paths cannot
   deadlock. `Remove` takes all stripes.
5. **Limits wiring.** `ChangeChannelProperty` uses the chat-local
   `chatdomain::ChannelMaxUserLimit()` (default 256) instead of calling
   `AccountServer::GetChannelMaxUserLimit()` directly, to avoid a link-time
   dependency on `src/servers`. `SetChannelMaxUserLimit()` /
   `SetOpenChannelMaxUserLimit()` / `SetChannelMaxSpeakerLimit()` are provided
   for the servers layer to push the XML-configured values in.
6. **Ban operator hand-off.** The original free `BanFromChannel`
   (disasm:L292640) does not hand the operator role over itself — its caller
   does. The chat implementation also hands it to `member[0]` for consistency;
   the protocol's broadcast path is idempotent with this.

## 4. Verification

```
powershell -NoProfile -ExecutionPolicy Bypass -File \
  C:\serverside_re\channelchatting\analysis\compile_check.ps1 \
  /D_CRT_SECURE_NO_WARNINGS <all eight src/chat/*.cpp>
```
Compiles clean (MSVC 14.44, `/std:c++17 /W3 /EHsc`). A whole-project
`-Link` attempt shows **no unresolved symbols for any chat-domain / ChatDomain
bridge function**; the remaining link errors are (a) Winsock imports (`Ws2_32`
is not added by `compile_check.ps1`), and (b) bridge functions still owned by
other agents (`ChatDomain::CheckDoubleLogin`, auth/voice/broadcast/gate,
`AccountServer::KickUser`, …).

## 5. Open questions

* The `LogState()` 10-second timer itself (`nGlobalLock(0),User(0),…`) is not
  owned by chat; the counters it would print are all available via the
  registry getters.
* `RequestCreateChannel` is synchronous in this reconstruction; the original
  routes create through an async control-plane `Job` (report §6.5). The result
  code / channel-id contract seen by the protocol layer is unchanged.
* `ChannelMng::Search` matches substrings via the suffix tree; the original's
  `SuffixTree::Match` enum semantics (`LESS_PREFIX` / `GREATER_PREFIX`) are
  implemented but not used by the simplified trie.
* `Directory::accessTime` uses a monotonic `steady_clock` stand-in instead of
  the original's wall-clock `unsigned long`; cross-server presence expiry is
  not implemented in this domain subset.
