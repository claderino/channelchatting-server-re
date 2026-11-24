# NP WebGate client implementation notes

Scope of this work: **`src/aux/AuxClients.h` and `src/aux/AuxClients.cpp` only** (plus this
document).  No other source file was changed.  The shipped `<WEB_GATE ENABLE="true"
IP="127.0.0.1" PORT="6601" CONNECT_SESSION_COUNT="2" .../>` configuration is now honoured.

Compile check (clean, 3 translation units including the two other includers of the header):

```
powershell -NoProfile -ExecutionPolicy Bypass -File analysis\compile_check.ps1 \
  /D_CRT_SECURE_NO_WARNINGS src\aux\AuxClients.cpp src\voice\VoiceHandlers.cpp src\chat\ChatServer.cpp
```

(A whole-tree compile additionally reports pre-existing failures in unrelated modules —
`monitor/MiniDump.cpp`, `monitor/PerformanceMonitor.cpp`, `mail/MailReport.cpp` winsock.h vs
winsock2.h include order — none of which involve `src/aux`.)

---

## 1. What was implemented

`WebGateClient` is now a real `NpClientTemplate<WebGateClient>`-style outbound client:

* **Multiple-inheritance handler object** — derives from `TcpNodeHandler` (offset 0, the
  `handler` passed to `TcpClient::Create`) and `NpPacketParserHandler` (offset 8, the handler
  passed to `NpPacketParser::Create`).  This matches the original pointers `this` and `this+8`
  used in `NpClientTemplate::Initialize` (rva 0x52600, disasm L82891/L82894).
* **Config** — `GetConfig()` reads `ChannelChattingServerConfigParser::GetInstance()
  .GetNpAuthenticationConfig()` (the reconstruction's `WEB_GATE_CONFIG` / `NP_AUTHENTICATION_CONFIG`
  in `src/util/Config.h`), fills the static NP config (original statics `0x183C40..0x183C68`,
  `s_appId 0x183D70`, `s_appSecret 0x183C70`), and gates everything on `enable` (rva 0x100370).
* **`CreateClients(pool, count)`** (rva 0x1008F0, disasm L290130) creates `count` independent
  clients, each with one `TcpClient` node (`CreateTcpClient("0.0.0.0", 0, rcv, snd, handler)`),
  one `NpPacketParser`, one `PacketPool::Create(0,1)`, and a worker thread.  The thread reconnects
  while disconnected, sends STS ping periodically, and sweeps expired transactions.
* **Connect/disconnect logs** (the exact strings recovered from `.rdata`):
  * `NP WebGate(%s:%d) is connected.[%p]` (orig. wide string `0x11E390`:
    `NP WebGate(%S:%d) is connected.[0x%p]`) — emitted at INFO on a successful connect
    (`ConnectTcpSessionHandler`, rva 0x1007B0, disasm L290037), right after the original's
    `Send_STS_CONNECT`.  A failed connect logs at DEBUG (`0x11E3E0`).
  * `NP WebGate(%s:%d) is disconnected.[%p]` (orig. `0x11E450`) on close, after
    `m_parser->Reset()` and clearing `m_tcpSession`/`m_connected` (rva 0x100490).
  * `NpClientTemplate` format uses `%S` (narrow string in wide printf) and `0x%p`; the
    reconstruction logs via `LogWriteA` with the equivalent `%s`/`%p`.
* **Send path** — `SendData()` copies the textual frame into a `Packet` from the pool,
  sets its length, takes `m_sessionLock`, and calls `TcpSession::SendPacket()` — byte-for-byte
  the algorithm at rva 0x51610 (disasm L81830–81892).  `SendPacketHandler` releases the
  completed packet (`TcpSession::ProcessSendBuffer` hands the transmitted `Packet` back to
  `TcpNode::OnSend` → `SendPacketHandler`).
* **STS handshake frames** — `Send_STS_CONNECT` (rva 0x51720, strings `0x11E850`/`0x11E928`) and
  `Send_STS_PING` (rva 0x52880, string `0x11E958`) are rebuilt as in §2 below.  `Connect()`
  mirrors rva 0x52350 (disasm L82670): check `m_connected`, ensure a free TcpSession
  (`TcpClient::Create` pre-creates one), then `ConnectTcpSession(ip, port)`.
* **`SendLoginToken`** (rva 0x100590) builds the AUTH_LOGINTOKEN body and full frame,
  inserts a transaction keyed by a monotonically increasing sequence, logs, and sends.
* **`HandleResponse`** (rva 0x100B00) correlates the reply by transaction id, checks the
  `/Auth/LoginToken` URI, reads `<Error code="..."/>` on non-200 status, and calls
  `Recv_AUTH_LOGINTOKEN(seq, result, uuid)`.
* **`Recv_AUTH_LOGINTOKEN`** (rva 0x100940) completes the NP login through the exact same
  extern bridge the A2G path uses (see §4).  Transaction timeouts complete with result `0x6D`
  (109), as in `WebGateClient::RequestTimeoutHandler` (rva 0x100CA0, disasm L290410/L290453).
* `RelayClientAgent`, `UicClient`, `TLogClient`, `AionLogClient`, `LogClient`, and
  `LoadChatServerList` stubs are byte-for-byte unchanged in behaviour and still compile.

---

## 2. NP wire format recovered (with disasm citations)

The NP link is **textual, HTTP-like, CRLF-delimited**; `NpPacketParser` in
`src/framework/NpPacketParser.cpp` already implements the framing (REPORT_framework.md §4.6):
`\r\n\r\n` ends a header, `</Reply>` / `</Message>` / `}` end a body, and bodies beginning
with `<` or `{` are dispatched to `HandleResponse` / `HandleRequest`.

### 2.1 AUTH_LOGINTOKEN request (rva 0x100590, disasm L289890–290030)

Body — format string at RVA `0x11E220`, split by the strings dump at L2239–2244:

```
<Request>\r\n
<AuthnToken>%s</AuthnToken>\r\n
<AppId>%s</AppId>\r\n
<Persistent>0</Persistent>\r\n
</Request>\r\n
```

`sprintf_s` at L289929: first `%s` comes from register `r9` = the **2nd parameter**
(original `rdx`), the second `%s` from `GetNpAppId()` (L289920/289921).  `bodyLen` is the
return value of that `sprintf_s` (L289930).

Full frame — format at `0x11E310` (`POST /Auth/LoginToken STS/1.0` + embedded CRLF and
specifiers; strings dump L2246/L2247), `sprintf_s` at L289996:

```
POST /Auth/LoginToken STS/1.0\r\n
f:<clientIp>:80;appid=<APPID>;appsecret=<APPSECRET>\r\n
s:<transactionId>\r\n
l:<bodyLen>\r\n
\r\n
<body>
```

Vararg mapping from L289970–289996 (fully recovered):

| vararg slot | source | meaning |
|---|---|---|
| `r9` | 3rd parameter (`r8` on entry) | clientIp in `f:%s` |
| `[rsp+0x20]` | immediate `0x50` (L289987) | **literal port 80**, not config |
| `[rsp+0x28]` | `GetNpAppId()` (L289973) | `appid=` |
| `[rsp+0x30]` | `GetNpAppSecret()` (L289970/289983) | `appsecret=` |
| `[rsp+0x38]` | `[rsp+2100h]` = seq from `InsertTransaction` (L289950/289980) | `s:` |
| `[rsp+0x40]` | `bodyLen` (L289977) | `l:` |
| `[rsp+0x48]` | body buffer `[rsp+0xF0]` | XML body |

Sequence: build body → `InsertTransaction(uuid, seq, "/Auth/LoginToken")` (URI string at
`0x11E288`, L289942) → build frame → `LOG_A(9, "SendLoginToken :uuid(%s),s:(%d),clientIp(%s)")`
(string `0x11E360`, L289993/L290012) → `SendData(frame, len)` (L290021).  If disabled or
transaction insertion fails, returns false (caller then sends `S2C_LOGIN_RESULT(1000)`).

### 2.2 STS Connect / Ping (rva 0x51720 / 0x52880)

```
POST /Sts/Connect STS/1.0\r\nl:<bodyLen>\r\n\r\n
<Connect>\r\n<ConnType>%d</ConnType>\r\n<Process>%d</Process>\r\n
<ProductType>%d</ProductType>\r\n<AppIndex>%d</AppIndex>\r\n
<Address>%s</Address>\r\n<Program>%d</Program>\r\n<Build>%d</Build>\r\n
<Epoch>%d</Epoch>\r\n</Connect>\r\n
```

The ints come from `s_config.appIndex/programId/buildId`, `GetCurrentProcessId()`, `GetTickCount()`
and `gethostaddr()` (disasm L81907–81939).  The reconstruction uses the configured IP for
`<Address>` instead of `gethostaddr()` (no local `gethostaddr` wrapper exists in the tree).
Ping: `POST /Sts/Ping STS/1.0\r\nl:0\r\n\r\n` (string `0x11E958`).

### 2.3 Header parsing and reply correlation

`NpPacketParser::ParseHeader` (rva 0xFEAB0, disasm L288013–288268) tokenises with `strtok_s`:

* Request (`POST`): URI token → parser+0x18 (`HeaderInfo+8`); `s:`/`t:` → parser+0x24
  (`HeaderInfo.transactionId`, L288074/L288096); `l:` → parser+0x28 (L288118); state = 1.
* Response (`HTTP`/`STS`/`GET`): first numeric token → parser+0x20 (`HeaderInfo.status`,
  L288163); `Content-Length:`/`l:` → +0x28 (L288191/L288213); `s:`/`t:` → +0x24
  (L288235/L288257); state = 2.  `ParseContents` (rva 0xFE9D0) dispatches
  `HandleResponse(status=+0x20, transactionId=+0x24, body, len)`.

`HandleResponse` (rva 0x100B00, disasm L290294–290399): `RemoveTransaction(seq, uuid, uri)`
(L290322) → `_stricmp(uri, "/Auth/LoginToken")` (string `0x11E438`, L290327/290330) →
if `status != 0xC8` (200), `TiXmlDocument::Parse` (vtable call L290352),
`FirstChildElement("Error")` (string `0x11E4A4`, L290359), `Attribute("code", &result)`
(string `0x11E4AC`, L290371) → `Recv_AUTH_LOGINTOKEN(seq, result, uuid)` (L290390).

Timeout: `RequestTimeoutHandler` (rva 0x100CA0, disasm L290410–290467) removes the same
transaction and completes with `result = 0x6D` (L290453).

---

## 3. Extern symbols assumed (exact signatures)

Declared **locally in `src/aux/AuxClients.cpp` only** (no cross-module file edited):

```cpp
extern bool ChattingHandler_AuthenticateUserResult(uint64_t gameServerID, uint64_t gameUserID,
                                                   uint32_t result, uint32_t race,
                                                   uint32_t chattingAvailable,
                                                   uint64_t dbCharacterID, uint64_t externalAccountId);
```

* Defined in `src/protocol/ChattingPacketParserHandler.cpp:743` and declared in
  `src/protocol/ChattingPacketParserHandler.h:66`.
* This is the same bridge `A2GServer.cpp:37/346` uses; it performs
  `LoginReqSessionMng::FindAndLock/Remove/Unlock` and
  `AccountServer::AuthenticateUserResult`, ultimately emitting `S2C_LOGIN_RESULT` (0x4002).

Values passed from `Recv_AUTH_LOGINTOKEN` (disasm L290261–290270):

```cpp
ChattingHandler_AuthenticateUserResult(uuid.GetServerId(), uuid.GetUserId(),
                                       (uint32_t)result,   // status/error code
                                       0xFFFFu,            // race
                                       1u,                 // chattingAvailable
                                       0ull, 0ull);        // dbCharacterId, externalAccountId
```

No other externs were introduced.  Framework/config/log symbols are used through their
existing headers only.

---

## 4. Open questions and discrepancies (with disasm citations)

1. **Task text parameter order vs binary.** The task statement names the signature
   `(ncUuid uuid, const char* clientIp, const char* authnToken)`, and REPORT_interserver.md §6.3
   line 1192 repeats `SendLoginToken(ncUuid, clientIp, authnToken)`.  The disassembly shows the
   opposite ABI order: the 2nd parameter (`rdx`) is the `<AuthnToken>` value (sprintf vararg `r9`
   at L289922; format `<AuthnToken>%s` at `0x11E22B`), and the 3rd parameter (`r8`) is the IP in
   `f:%s` (L289989).  REPORT_chatlogic.md §4.3 line 574 and the reconstruction's caller
   `ChattingPacketParserHandler.cpp:793`
   (`ChatDomain::SendLoginToken(session->uuid, pkt.authnToken, pkt.clientIp)`) agree with the
   binary.  **Decision:** kept the binary's order; parameter names in the header document it.
   The C++ ABI is identical either way (`(ncUuid, const char*, const char*)`), so this only
   matters for whoever wires the bridge.

2. **Bridge is still inert.** `src/InteropGlue.cpp:52` currently defines
   `ChatDomain::SendLoginToken` as `return false;`.  Until that file is updated by its owner to
   call `WebGateClient::SendLoginToken(...)` with the order above, no AUTH_LOGINTOKEN frame is
   emitted and the caller answers `0x3E8`.  This is outside `src/aux` and was deliberately not
   touched.

3. **REPORT_interserver.md §6.5 inline comment looks mislabeled.** It writes
   `AuthenticateUserResult(s, /*unused*/0, /*available*/0xFFFF, result, 0, 0)`, but the call at
   L290261–290270 passes `(session, edx=result, r8d=0xFFFF, r9d=1, 0, 0)`.  Given the reconstructed
   signature (result, race, chattingAvailable, dbChar, ext — `ChattingPacketParserHandler.h:66`),
   we pass race=0xFFFF, chattingAvailable=1.  The report's comment appears to have swapped the
   labels; the disasm was followed.

4. **Local `NpPacketParser::ParseHeader` writes `s:` into `status`.** In the reconstruction
   (`src/framework/NpPacketParser.cpp:186`) `s:` sets `m_headerInfo.status`, whereas the binary
   writes parser+0x24 = `HeaderInfo.transactionId` (L288073/288074/288235).  That file is outside
   our scope.  Workaround: `HandleResponse` accepts either `(status, seq)` or `(seq, 0)`
   arrangements by probing `s_transactions`, and always falls back to parsing
   `<Error code="..."/>` from the body when status != 200.  A successful reply therefore still
   yields result 0; an error reply still yields the XML code.

5. **Transaction scope.** The original keeps `m_transactionMap` per client instance (+0x58) with
   a static `s_seqNo` (0x1822A0); a reply arriving on the *other* WebGate session would not match.
   This reconstruction uses one static `std::map<uint32_t, PendingTransaction>` keyed by seq, so
   either of the two sessions can complete any pending login.  Behaviour is strictly more robust;
   it is an intentional deviation.

6. **Timeout period.** The original `TimeoutManager::CheckTimeout` period for transactions is not
   recoverable from the cited sections (the attach happens in `InsertTransaction`, rva 0x512F0;
   the timeout result 0x6D is visible at L290453).  We sweep at 30 s in the client thread.  Ping
   cadence likewise uses 30 s (original ping thread rva 0x52490, interval not pinned down).

7. **Port 80 in `f:` is literal** (`0x50` immediate at L289987), not `WEB_GATE PORT`.  Kept literal.

8. **`SendLoginToken` fails fast if no live session** (`!c->m_connected`), whereas the original
   inserts the transaction first and lets `SendData` fail (rva 0x51610 checks `m_tcpSession != 0`
   at L81836).  Fail-fast makes `SendAuthenticationToWebGate` immediately emit
   `S2C_LOGIN_RESULT(1000)` instead of leaving a transaction to time out; easy to revert if byte
   fidelity is preferred.

9. **`CreateClients` return value.** The reconstruction returns `1` if at least one client
   started (the old stub always returned 1); the original returns the `bool` from
   `NpClientTemplate::CreateClients` (rva 0x51140).  `ChatServer.cpp:122` ignores the result.
