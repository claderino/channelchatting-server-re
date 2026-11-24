# IMPL_framework.md — network framework layer reconstruction

Implemented the framework layer of `ChannelChattingServer` per
`analysis/REPORT_framework.md`. All files are under
`ChannelChattingServer/src/framework/`; no files in `src/chat`, `src/servers`,
`src/protocol`, `src/aux`, `src/main`, or `src/util` were modified.

## Files delivered

| File | Purpose |
|---|---|
| `FrameworkCommon.h` | win32/winsock includes in the required order (`WIN32_LEAN_AND_MEAN`, `winsock2.h` before `windows.h`), `CriticalSection`/`ScopeLock`/`ScopeCriticalSection`, `AutoDestroyWrapper<T>`/`AutoReleaseWrapper<T>` (0x10, virtual dtor), `IOCB_OVERLAPPED` (OVERLAPPED + back-pointer at +0x20), engine C structs (`io_thread_pool`, `io_task`, `send_info`), `CreateOverlappedTcpSocket` |
| `ServerFramework.h/.cpp` (extended skeleton) | real IOCP pool (`IoThreadPool`), `IConnection`, `NetworkFramework`, `ServerFramework`; WSAStartup/WSACleanup; completion keys 0/1/2; `_beginthreadex` workers; `PostIoTask`; `CreateTcpServer`/`CreateTcpClient` declarations |
| `Packet.h/.cpp` | refcounted `Packet` (0x28), `Retain`/`Release` → `PacketPool::FreePacket` |
| `PacketPool.h/.cpp` | striped free lists (one CRITICAL_SECTION per slot), `Create(0,1)` unpooled allocation semantics, refcount/destroy sentinel |
| `PacketParser.h/.cpp` | exact TCP framing, partial header/partial packet stashing, sign-extended `int16` total length |
| `TcpSession.h/.cpp` | engine `session` (0x198), `TcpSession` wrapper (0x40), AcceptEx/ConnectEx/bind-before-connect, one outstanding WSARecv, gather WSASend queue, `ProcessNetwork` completion dispatch |
| `TcpNode.h/.cpp` | `EngineNode`, `TcpNodeHandler`, `TcpNode` (0x68) with free/active session pools, `TcpListener` (accept engine for ListenerServer), minimal `TcpClient` |
| `Session.h/.cpp` | `ServerSession` base class (0x2D0, Domain.h field offsets), `Session` alias, `SessionTimeoutHandler`, `ServerNodeHandler` (TcpNodeHandlerServerTemplate equivalent) |
| `TimeoutManager.h/.cpp` | `Timeout` (0x28), `TimeoutManager` FIFO (0x40 prefix), attach/detach/touch/CheckTimeout, optional sweep thread |
| `NpPacketParser.h/.cpp` | webgate NP stream framing (`\r\n\r\n`, `</Reply>`, `</Message>`, `}`), `strtok_s` header parse, `m_prevPacket` stashing |

## What was implemented (mapped to the report)

1. **IoThreadPool** (§4.4, rvas `0x574C0`/`0x59B50`/`0x59AD0`/`0x59CF0`,
   L88593/L91366/L91329/L91485). `CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0,
   concurrency)`; one `_beginthreadex` worker per requested thread; `GetQueuedCompletionStatus`
   loop dispatching key 1 → task handler, key 2 → `ProcessNetwork`, key 0 → thread exit. The
   disassembly at L88593 writes the **second** `Create` argument to `config+0` (IOCP
   concurrency) and the **first** to `config+4` (worker count, used as the loop bound at
   L91400), so this reconstruction spawns `firstArg` workers and uses `secondArg` as the
   IOCP limit — the opposite of what the skeleton's parameter names suggested.
   `Destroy` posts one key-0 completion per worker, joins, closes handles/IOCP (rva `0x57540`).

2. **ListenerServer accept path** — provided as `TcpListener` (Start/Pump/Stop) in
   `TcpNode.cpp`. It creates a TCP-server node (`CreateTcpServer`, rva `0x576B0`), pre-allocates
   `maxSessions` `TcpSession`s via `TcpNode::CreateFreeTcpSession` (rva `0x56AA0`), and calls
   `TopUpPendingAccepts(desired)` — the equivalent of `ServerTemplate::Connect(n)`
   (`pending = available - current`, rva `0xD0C0`). Each accept posts `AcceptEx` on a fresh
   socket with a 128-byte remote-address buffer (rva `0x585E0`); on completion
   `ProcessNetwork` associates the accepted socket with key 2, applies
   `SO_UPDATE_ACCEPT_CONTEXT (0x700B)`, resolves the peer with `getpeername`/`getnameinfo`,
   notifies the handler and posts exactly one `WSARecv` (rva `0x58220`).

3. **Packet framing** (§4.5/§5.1). `PacketParser::Create(2, handler, pool)`;
   `GetPacketLength` is `movsx eax, word ptr [data]` (rva `0x37F90`, L56055-56) — a
   **little-endian signed 16-bit total length** including the 2-byte header. `ParseData`
   (rva `0x56310`, L87254-L87423) accumulates a partial header in `packetHeader_`, a partial
   body in a pooled `Packet`, emits complete packets through `PacketHandler` (one ref), and
   returns 0/-1. Length `< 2`, negative (≥0x8000) or failed `AllocPacket` ⇒ -1 ⇒ the handler
   calls `s->Disconnect()` (rva `0xCB20`). `Packet`/`PacketPool` implement the `Create(0,1)`
   instantiation: `AllocPacket(n)` allocates exactly `n` bytes, `FreePacket` deletes them;
   refcounts and the -1 destruction sentinel are preserved (§7.2/§7.8).

4. **Send path**. `TcpSession::SendPacket` (rva `0x57450`) → `SendDataTo` (rva `0x58BE0`)
   queues a `send_info` carrying the Packet reference; `RequestSend` (rva `0x58030`) builds a
   gather of WSABUFs clamped to `sendBufferSize` and posts `WSASend` on `sendEvent`. The
   completion drains fully-sent entries (`ProcessSendBuffer`, rva `0x58E30`) and releases each
   Packet through `ServerNodeHandler::SendPacketHandler` (rva `0xCBE0`); the disconnect flush
   releases queued packets with `result=0` (rva `0x58930`). Both paths are implemented, so
   neither leak nor double-release occurs.

5. **Client side** — `TcpClient` + `TcpSession::RequestTcpConnect` (rva `0x58380`, L89663):
   `ConnectEx` obtained with `WSAIoctl(SIO_GET_EXTENSION_FUNCTION_POINTER, WSAID_CONNECTEX)`,
   the outgoing socket is **bound to node srcIp:srcPort before ConnectEx**, then the remote
   address is resolved with `getaddrinfo`; one outstanding recv is posted when ConnectEx
   completes. `AcceptEx` is resolved the same way (`WSAID_ACCEPTEX`) so only `ws2_32.lib` is
   needed at link time.

6. **TimeoutManager** (§4.7, rvas `0x565E0`..`0x56870`, L87476-87667). FIFO list with
   `AttachTimeout` (stamp = `GetTickCount()`, append to tail), `DetachTimeout`, `UpdateTimeout`
   (unlink → restamp → append) and `CheckTimeout(period,maxCount)` which walks front→back,
   breaks at the first fresh entry and invokes `TimeoutHandler` **under the lock**.
   `SessionTimeoutHandler` does detach → Retain → `Disconnect()` → Release (rva `0xEEA0`).
   A `StartThread()` sweep loop is provided in addition to the report's MainLoop `KeepAlive`
   sweep. `ServerSession::IsLoggedIn()` reads the Domain.h `logged` field; `Disconnect()`
   delegates to `TcpSession::Disconnect` (rva `0x103F50`/`0x4F870`).

7. **NpPacketParser** (§4.6/§5.2, rvas `0xFF000`/`0xFEAB0`/`0xFE9D0`). Delimiter scan in
   the report's priority order with the documented mark offsets (4/9/11/1), case-insensitive
   `</Reply>`/`</Message>`, zeroing of `\r\n\r\n`, segment dispatch to `ParseHeader` /
   `ParseContents`, trailing bytes stashed in `m_prevPacket`. `ParseHeader` uses `strtok_s`
   and recognises `POST <uri>`, `GET`/`HTTP`/`STS`, `s:`, `t:`, `l:`, `Content-Length:`.
   `ParseContents` only dispatches bodies starting with `{` or `<` to `HandleResponse` /
   `HandleRequest`.

8. **Session base class**. `ServerSession` is 0x2D0 bytes with the framework subobjects at
   the PDB offsets (manager +0x08, stamp +0x10, prev +0x18, next +0x20, refcount +0x30,
   TcpSession* +0x38, PacketParser wrapper +0x40, application fields from +0x50 exactly as
   `src/chat/Domain.h`) plus the virtuals `OnConnect`, `OnDisconnect`, `OnReceive`,
   `ProcessPacket`. `using Session = ServerSession;` provides the application-facing name.

## Key decisions and deviations (with reasons)

* **Class named `ServerSession`, aliased to `Session`.** While implementing, another
  work stream added `class Session` in `src/chat/Domain.h` with out-of-line methods in
  `src/chat/Session.cpp`. Keeping the same concrete class name would produce duplicate
  linker symbols in the final build. The framework type is therefore `ServerSession`
  with a `using Session = ServerSession;` alias in `framework/Session.h`; app code that
  includes only the framework header sees the name `Session`. No `src/chat` file was touched.
* **Pool reuse semantics.** The report states that accepted `TcpSession`s are re-added to
  the node's free list immediately (`result=1`, §7.3). The disassembly of `ConnectSession`
  (rva `0x59760`, L91083) shows the engine installs a new accept socket with
  `lock cmpxchg [session], newSocket` **expecting `INVALID_SOCKET`** (e.g. 0x140059975),
  so a wrapper whose accepted socket is still live cannot immediately be reused for another
  `AcceptEx`. `TcpNode::OnConnectComplete(result=1)` therefore keeps the wrapper checked out
  for the connection's lifetime and `OnDisconnect` resets and returns it to the pool; the
  `available/current` counters still implement the report's
  `pending = available - current` top-up rule.
* **`PostIoTask` simplification.** The original injects work through an `io_task_queue`
  with a handler vtable and a free list (§4.4, rva `0x59A00`); the reconstruction uses a
  small `IoTask { type, param, handler }` posted with key 1 and deleted after dispatch.
  Completion-key behaviour is identical.
* **Send reference-count sentinel.** The original's dR1/dR2/-1 reference chain
  (§4.9/§7.8) is represented by an explicit `m_sendInFlight` flag plus explicit queue
  flush; the counters are still maintained for state reporting. This preserves the
  "release on success, release on disconnect flush, never both" invariant (§7.7).
* **Session vtable order** differs from the original's `+0x08 Disconnect / +0x18
  ProcessPacket` slots: the reconstruction uses the `PacketParserHandler` vtable as the
  primary one and appends the application hooks. Method names and behaviour match.
* **`ListenerServer` is not auto-wired.** `TcpListener` is the complete accept engine, but
  `src/servers/Servers.cpp` (owned by another work stream) still calls plain
  `socket()/bind()/listen()` and does not instantiate it. `ListenerServer::StartService`
  should delegate to `TcpListener::Create(...)->Start()` and its main-loop tick to
  `Pump()`; this is a change outside the files I own.
* **`IoThreadPool::Destroy` waits for node references** (as in rva `0x57540`), so all
  `TcpNode`s must be destroyed before the pool. `TcpListener::Stop()`/`TcpClient::Close()`
  do this for their own nodes.
* **`HeaderInfo::uri` lifetime.** `ParseHeader` stores a pointer into the segment packet's
  buffer (as the original appears to do); `ParseContents` is called before that segment is
  released, so the pointer is valid at dispatch. The `m_headerInfo` copy is overwritten on
  the next header.

## Things that could not be determined from the report/disassembly

* Exact `io_task_queue` handler-vtable signature and queue recycling order (rva `0x59A00`)
  beyond what §4.4 states — replaced with a direct function pointer.
* Whether `SO_UPDATE_CONNECT_CONTEXT` optval length is 0 or `sizeof(int)` on every SDK;
  `setsockopt(..., 0x7010, nullptr, 0)` is used for client connects.
* The original's precise `ParseHeader` token-to-field mapping for the "second family"
  (GET/HTTP/STS) headers; all four prefix forms are parsed into `status`,
  `transactionId` and `contentlength` as described in §4.6.
* Whether `Session::IsLoggedIn()` returns a bool from the `logged` field or performs an
  additional state check (rva `0x28070` is only described as "IsLoggedIn" in the PDB); the
  reconstruction returns `logged != 0`.

## Verification

```
powershell -NoProfile -ExecutionPolicy Bypass -File \
  C:\serverside_re\channelchatting\analysis\compile_check.ps1 \
  <all nine framework .cpp files> /D_CRT_SECURE_NO_WARNINGS
```
Result: all nine files compile clean with MSVC 14.44 (`/std:c++17 /EHsc /W3`), no
warnings, no errors. An isolated link of the nine resulting objects against `ws2_32.lib`
reports only the expected external project dependencies (`ChannelChattingServerConfigParser::
GetModules`, `LogWriteA`, `g_serviceStop`) that are supplied by `src/util` and `src/chat`;
there are no unresolved framework-internal symbols.

Layout assertions enforced at compile time: `Packet` 0x28, `PacketPool` 0x28,
`PacketParser` 0x38, `IOCB_OVERLAPPED` 0x28, `IoSessionState` 0x198, `send_info` 0x28,
`TcpNode` 0x68, `Timeout` 0x28, `ServerSession` 0x2D0, `NpPacketParser` 0x48,
`NpPacketParser::HeaderInfo` 0x20.

Disassembly evidence consulted directly: `IoThreadPool::Create` (L88593),
`CreateIoThreadPool` (L91366), `IoThreadProc` (L91329), `ProcessIoTask` (L91271),
`PacketParserHandlerTemplate::GetPacketLength` (L56035, `movsx eax, word ptr [rax]`),
`ConnectSession` (L91083, `cmpxchg` expecting `INVALID_SOCKET`), plus the rva/line index in
`REPORT_framework.md` Appendix A.
