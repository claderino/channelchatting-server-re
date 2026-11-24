# ChannelChattingServer — reconstructed from `D:\service\ChannelChattingServer\ChannelChattingServer.exe`

A functionally equivalent, human-readable C++ reconstruction of NCSoft Blade & Soul's
channel chat server (x64 MSVC, PDB+map recovered), with a working build and an
end-to-end test suite. Full reverse-engineering write-up: [`../SUMMARY.md`](../SUMMARY.md),
behavioural reports: `../analysis/REPORT_*.md`, disassembly: `../analysis/disasm_readable.txt`.

## Layout

```
ChannelChattingServer/
  build.bat                 # MSVC build -> build\ChannelChattingServer.exe
  config/                   # original ChannelChattingServer.xml (copied to build/ by build)
  src/
    main/main.cpp           # entry point + service/console boot
    util/                   # Config (XML), Log, PacketPrimitives (ncUuid, _P_String, ...)
    framework/              # IOCP thread pools, TcpNode/TcpSession, Packet/PacketPool,
                            # PacketParser (u16-length framing), NpPacketParser, TimeoutManager
    chat/                   # Domain.h (PDB layouts), Hash/SuffixTree, registries
                            # (UserCache, SessionMng, LoginReqSessionMng, Directory, ChannelMng),
                            # channel ops with original result codes, papering, ChatServer boot
    protocol/               # Packets.h/.cpp (218 packet classes, differentially verified),
                            # PacketIds.h, ChattingPacketParserHandler (dispatch, login, kick),
                            # TwoFish (reference cipher + test-side Encrypt)
    servers/                # the 5 listeners: AccountServer(10241), A2GServer(10254),
                            # GateServer(20241), Watchdog(10255), ManagementServer(10261)
    voice/ + aux/           # relay client + voice handlers (inert unless VOICE_CHAT enabled)
    InteropGlue.cpp         # cross-layer bridge the parallel implementation agents left extern
```

## Build & run

```
ChannelChattingServer\build.bat
cd ChannelChattingServer\build
ChannelChattingServer.exe        # console mode; reads ChannelChattingServer.xml from CWD
```

Opens 5 listeners: 10241 (game clients), 10254 (game servers), 20241 (gate),
10255 (watchdog), 10261 (GM/management). Logs to `build/log/ChannelChattingServer.log`.

## Verify end-to-end

```
powershell -NoProfile -ExecutionPolicy Bypass -File ..\analysis\e2e_full.ps1
```

builds server + test client, boots the server, and runs `analysis/e2e_full.exe`:
a fake game server on 10254 + two chat clients on 10241 exercising version
handshake, TwoFish signature login (A2G auth round trip), chat-id lookup,
channel create/join, join broadcast, chat broadcast, and the watchdog stats
reply. Expected: `ALL CHECKS PASSED` (23 checks), also saved to `analysis/e2e_last.txt`.

Wire-protocol equivalence against the original binary was proven separately by
differential testing (`analysis/run_difftest.ps1`, `run_readtest.ps1`):
171k write + 98k read trials + 569k truncation probes, 0 mismatches.

## Config-gated subsystems (all implemented, inert when disabled)

The shipped `ChannelChattingServer.xml` has most extras off; flipping their
`ENABLE` flags now actually turns them on (implemented from the original's
disassembly, see `analysis/IMPL_webgate.md`, `IMPL_voice_live.md`, `IMPL_monitor.md`):

- `WEB_GATE` (**enabled** in the shipped config): NP WebGate client pool to
  `IP:PORT` (127.0.0.1:6601) using the textual NpPacketParser framing;
  `C2S_NP_LOGIN` (0x4006) -> `AUTH_LOGINTOKEN` transaction -> WebGate reply ->
  `S2C_LOGIN_RESULT`. Verified live both against a fake webgate in the e2e and
  against the real `WebGate.exe` (SpawnSrv's farm on this host, port 6601 —
  see `http://localhost:6605/apps-state`), where our client logs
  `NP WebGate(127.0.0.1:6601) is connected.` and completes the STS handshake.
- `VOICE_CHAT`: relay clients from `RelayClient.xml` (RA framing
  `[u8 type][u16 len][body]`), RoomMng/JobMng, the 7 C2S 0x49xx handlers with
  the original quirks, S2C result sends + broadcasts.
- `CHAT_SERVER_LIST`: WinHTTP fetch of `WEB_SERVER` or `LIST_FILE`
  (`ChatServerList_Server.xml`); answers `C2S_GET_CHAT_SERVER_ADDR` (0x402D)
  with real ip/port (0x334 when absent).
- `TENCENT_EXTENTION`, `LOG_SERVER_USE`, `AION_LOG_SERVER`: TLog/UIC/log-server
  clients (src/monitor/LogClients.cpp).
- `MAIL_REPORT`: SMTP crash/startup mailer (src/monitor/MailReport.cpp).
- `PERFORMANCE_MONITOR`: PDH counter sampler -> CSV logs (src/monitor/PerformanceMonitor.cpp).
- `MINI_DUMP`: crash dumps via dbghelp at LIGHT/MEDIUM/HEAVY (src/monitor/MiniDump.cpp).
- `UNIT_TEST`: built-in self-test mode (`UnitTest_Run()`, 11 checks) instead of gtest.
- Windows service mode: `ChannelChattingServer.exe /install` / `/uninstall`, and SCM
  launch via `StartServiceCtrlDispatcher` (service_main/service_handler per the original).
- Spam reporting: `USER_SPAM_REPORTING` (player reports via 0x4034 + per-chat logging)
  shipped to the spam server over TCP; `OPEN_CHANNEL_SPAMMER_PROTECT` gates the
  channel spam flag check. Gate registration (`RegisterSessionInGate` on web/NP logins)
  wired to the GateServer (20241) uuid demux.

## Wire protocol (1 line)

`u16 length (incl. 4-byte header) | u16 type | payload in declaration order`;
`_P_String` = u16 count + UTF-16LE, `_P_Binary`/`_P_StringA` = u16 len + bytes,
`_P_VarArray<T>` = u16 count + elements, `ncUuid` = 2x u64, `_seq` is u16 on the wire.

## Key facts recovered (with disasm citations in the reports)

- Login blob: TwoFish-128-ECB, key = hex `SIGNATURE_LOGIN.KEY`; 64-byte plaintext
  `{u32 gameID, u64 gameServerID, u64 gameUserID, i32 unixtime @+0x14,
  char[24] "BNS-CHATTING-START" @+0x20}`; `ALLOWED_DIFFTIME=3000` is seconds.
- Login is two-phase: `Prerecv_*`/`PreprocessLogin` cache identity + register in
  `LoginReqSessionMng`, then `A2GServer::RequestAuthentication` asks the game
  server (0x4003/0x4004); the result completes with `S2C_LOGIN_RESULT` (0x4002).
- Channel errors 0x2BC..0x2D1, login errors 0x323..0x32F, kick causes 0x2C8/0x391/0xFFF.
- Papering token bucket: `PAPERING_MAX`=4 over `PAPERING_TERM`, block 120s.
