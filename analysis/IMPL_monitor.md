# IMPL_monitor.md — config-gated auxiliary subsystems

Work stream deliverable for `ChannelChattingServer` monitor/util/main reconstruction.
Owned files only: `src/monitor/**`, `src/util/Config.h/.cpp`, `src/main/main.cpp`.
No other source file was edited.

**Verification**

```
powershell -NoProfile -ExecutionPolicy Bypass -File analysis\compile_check.ps1 /D_CRT_SECURE_NO_WARNINGS <all 8 owned .cpp>
```
=> clean (no warnings/errors). `ChannelChattingServer\build.bat` => **BUILD OK** with no
build-script change (the three extra libraries are requested by `#pragma comment(lib, ...)`:
`dbghelp.lib` in `MiniDump.cpp`, `pdh.lib` in `PerformanceMonitor.cpp`, `winhttp.lib` also in
`ChatServerList.cpp`; `ws2_32.lib` was already in build.bat).
`UNIT_TEST ENABLE="true"` smoke run: 11/11 checks PASS, exit 0.

---

## 1. Files added

| File | Purpose |
|---|---|
| `src/monitor/MiniDump.h/.cpp` | `MiniDump` — crash dump filter / writer (`cMiniDump` equivalent) |
| `src/monitor/MailReport.h/.cpp` | `CMailReport` — raw SMTP crash-report mailer |
| `src/monitor/PerformanceMonitor.h/.cpp` | `PerformanceMonitor` — PDH sampler / CSV logger |
| `src/monitor/LogClients.h/.cpp` | `LogClients` — legacy LogClient, AionLogClient, TLogClient, UIC handshake |
| `src/monitor/ChatServerList.h/.cpp` | `ChannelChattingServerIpListContainer` + `ChatServerList_*` façade |
| `src/monitor/UnitTest.h/.cpp` | `UnitTest_Run()` — built-in self test (no gtest) |

Names deliberately avoid collisions with `aux/AuxClients.h` (`UicClient`, `TLogClient`,
`AionLogClient`, `LogClient`, `LoadChatServerList`) because that file is integrator-owned.

---

## 2. Per-feature implementation notes

### 2.1 MiniDump — `MONI-1`

* `MiniDump::Install(DumpLevel level, const wchar_t* path)` calls `SetUnhandledExceptionFilter`
  with a process-wide filter, stores the output directory, and (for MEDIUM/HEAVY) calls
  `WerSetFlags(WER_FAULT_REPORTING_NO_UI)` resolved dynamically from `kernel32.dll`
  (no `werapi.lib` dependency). Idempotent: installing twice replaces the filter.
* `MiniDump::WriteDump(EXCEPTION_POINTERS*)` creates
  `<path>\ChannelChattingServer_<LIGHT|MEDIUM|HEAVY>_<yyyyMMdd_HHmmss>.dmp` and calls
  `MiniDumpWriteDump` with a `MINIDUMP_EXCEPTION_INFORMATION` built from the captured
  pointers. A recursive-dump guard is included.
* `MiniDump::SetCrashCallback()` takes a `void (*)(EXCEPTION_POINTERS*)`; `main.cpp` installs
  `&MonitorReportCrash` from `MailReport.cpp`, reproducing the original crash → mail path
  (`CMailReport::ExceptionReportCallback`, report §12.1, rva 0x611E0).
* Level → `MINIDUMP_TYPE` mapping (see open question Q1):
  * `LIGHT` = `MiniDumpNormal`
  * `MEDIUM` = `WithPrivateReadWriteMemory | WithThreadInfo | WithProcessThreadData`
  * `HEAVY` = `WithFullMemory | WithFullMemoryInfo | WithThreadInfo | WithHandleData |
     WithUnloadedModules | WithTokenInformation`
* Citations: `REPORT_interserver.md` §12.2 (`cMiniDump::Install` rva 0x63170,
  `WriteDump` rva 0x63240, level→filename table rvAs 0x131B0–0x17BD0), §11.1
  (`DUMP_LEVEL_*`), `strings_with_rva.txt` (`DBGHELP.DLL`, `MiniDumpWriteDump`,
  `Error while initializing dbghelp.dll`); boot position in `REPORT_framework.md` §2 step 4 /
  `REPORT_chatlogic.md` §1.1 step 5.

**Config keys**: `<MINI_DUMP DUMP_LEVEL="LIGHT|MEDIUM|HEAVY">` (no path attribute in the
shipped XML — `main.cpp` passes `L"."`; original's `path` argument source is unknown, Q2).

### 2.2 MailReport — `MONI-2`

* `CMailReport::Initialize(cfg)` / `Initialize(addr, port, sender, receiver)` opens a
  blocking winsock TCP connection (5 s SO_SNDTIMEO/SO_RCVTIMEO), resolves the address via
  `inet_addr`/`gethostbyname`, sends `HELO <local hostname>` and expects 250.
* `SendMail(subject, body)` performs the recovered SMTP dialogue
  `MAIL FROM: <sender>` → `RCPT TO: <receiver>` → `DATA` (headers, body, `.\r\n`) → `QUIT`,
  checking the 3-digit reply codes. `SendStartupNotice()` and `ReportCrash(EXCEPTION_POINTERS*)`
  are the two call sites; `MonitorReportCrash()` is the MiniDump callback adapter.
* Everything is inert unless `MAIL_REPORT_CONFIG.enable` is true and `Initialize` succeeds.
* Citations: `REPORT_interserver.md` §12.1 (rvas 0x61370/0x615C0/0x61680/0x61830/0x61A80/
  0x61B20/0x61C10/0x61D00/0x627C0/0x62880/0x611E0); `strings_with_rva.txt` 0x13F038
  `HELO mail.ncsoft.net`, 0x13F050 `MAIL FROM: <%s>`, 0x13F068 `RCPT TO: <%s>`,
  0x13F5F0 `check smtp server reply code : %d - %d`.

**Config keys**: `<MAIL_REPORT ENABLE MAIL_SERVER_ADDR MAIL_SERVER_PORT MAIL_SENDER MAIL_RECEIVER>`.
`Config.h/.cpp` already had `MAIL_REPORT_CONFIG` and `GetMailReportConfig()` — no change needed.

### 2.3 PerformanceMonitor — `MONI-3`

* `PerformanceMonitor::Start(cfg)` opens a PDH query (`PdhOpenQueryW`), adds every
  `<COUNTER>` with `PdhAddCounterW`, falling back to `PdhAddEnglishCounterW` (loaded via
  `GetProcAddress`) for English names on localized Windows.
* Worker thread samples every `SAMPLING_RATE` seconds (`PdhCollectQueryData` +
  `PdhGetFormattedCounterValue(PDH_FMT_DOUBLE)`), and appends a CSV block to
  `LOG_FILE_DIRECTORY\ChannelChattingServer_Perf_<timestamp>.log` every `LOG_FILE_PERIOD`
  minutes (`0` = log only at shutdown semantics — no periodic rollover). `Stop()` closes
  query/events/thread. Inert when `ENABLE=false` or no counters.
* `Config.cpp` was fixed to capture element text so `<COUNTER>\Memory\Pages/sec</COUNTER>`
  actually reaches `PERFORMANCE_MONITOR_CONFIG::counters` (the old parser skipped text nodes).
  Added `logFileDirectory[260]` to match report §11.1 and parse `LOG_FILE_DIRECTORY`.
* Citation: `REPORT_interserver.md` §11.1 (`PERFORMANCE_MONITOR_CONFIG`, getters
  `GetPerformanceMonitorConfig` rva 0xF0410), shipped `ChannelChattingServer.xml` (11 counters).

**Config keys**: `<PERFORMANCE_MONITOR ENABLE SAMPLING_RATE LOG_FILE_DIRECTORY LOG_FILE_PERIOD>`
with `<COUNTER>` children.

### 2.4 LogClients — `MONI-4`

* `LogClients::Initialize()` reads `LOG_SERVER_USE_CONFIG`, all `AION_LOG_SERVER_CONFIG`
  entries and `TENCENT_EXTENTION_CONFIG` from the config parser. Each enabled transport gets a
  background winsock client with a queue:
  * legacy LogClient: reads `LogClient.xml` through the new `LogClientConfigParser`, uses
    `LOG_AGENT ADDR` (default `127.0.0.1`) / `LOG_SERVER PORT`, frames lines as
    `[u16 length][body]` (host order), matching the `u16` length prefix of report §10.1.
  * AionLogClient: one `[u16 len][body]` channel per enabled `<AION_LOG_SERVER>`,
    `WriteAionLog()` enqueues a typed/format-driven blob placeholder (report §10.3).
  * TLogClient: reads the Tencent `TLOG_CONFIG_FILE` for `IP=`/`PORT=`, sends plain newline
    log strings (report §10.2). `WriteTLog(const wchar_t* fmt, ...)` formats UTF-8 records.
  * UIC: when `<TENCENT_EXTENTION ENABLE>` is true, sends a minimal handshake line
    `UIC v<sdkVersion>` on the same endpoint; `sdkVersion` selects v2 (`2.0.0.800`) vs v3
    semantics (report §8.1/§8.2).
* `Shutdown()` stops/join all threads; all entry points are no-ops when disabled. No
  "disabled" log lines are emitted by this module — those belong to `ChatServer::Initialize`
  (see §3).
* Citations: `REPORT_interserver.md` §10.1/§10.2/§10.3/§10.4, §8.1/§8.2, §11.2.

**Config keys**: `<LOG_SERVER_USE ENABLE>`; `LogClient.xml` `<LOG_CLIENT_MODULES ...>
<LOG_AGENT ADDR PORT ...> <LOG_SERVER PORT ...>`; `<AION_LOG_SERVER ENABLE IP PORT
CONNECT_SESSION_COUNT RECEIVE_BUFFER_SIZE SEND_BUFFER_SIZE GROUP_ID>` (repeatable);
`<TENCENT_EXTENTION ENABLE MESSAGE_PREFIX_DELIMITER MESSAGE_CODE_PAGE TENCENT_SDK_VERSION>`
with `<TLOG ENABLE TLOG_IS_NETWORK_MODE TLOG_CONFIG_FILE TLOG_CATEGORY_NAME TLOG_THREAD_COUNT>`
and `<TLOG_ROOM_CREATE_CHECK ENABLE>`.

### 2.5 ChatServerList — `MONI-5`

* `ChatServerList_Initialize(cfg)` (or `ChannelChattingServerIpListContainer::Initialize`)
  optionally downloads `WEB_SERVER` with WinHTTP (`WinHttpOpen/Connect/OpenRequest/SendRequest/
  ReceiveResponse/ReadData`) into `LIST_FILE`, then parses the local file into
  `map<(gameId<<32)|(u32)gameServerId> → {ip, IngamePort, GatePort}`. Both the shipped XML
  (`<GAME Id><CHAT_SERVER Ip IngamePort GatePort><GAME_SERVER Id/>`) and a line-oriented
  `gameId serverId ip port1 port2` fallback format are accepted.
* `ChatServerList_GetServerAddressAndPort(gameId, gameServerId, ip, ipCap, port, connType)`
  returns false (ip cleared, port zeroed) when the pair is absent — the caller of packet
  `0x402D` then answers `result = 0x334` (`REPORT_chatlogic.md` §5.2). Port selection:
  `connType == 0` (`PORT_TYPE_INGAME`) → `IngamePort`, `1` (`PORT_TYPE_GATE`) → `GatePort`;
  400/401/402 (CLIGATE/GAMEGATE/WEBGATE from the task brief) are mapped to gate/ingame/gate
  (see open question Q3). `ChatServerList_InitializeQuiet()` skips the boot status log line,
  used by `main.cpp` to keep the original log order.
* Citations: `REPORT_interserver.md` §12.4 (`DownloadIpListFile` rva 0x546A0,
  `Initialize` rva 0x54880, `GetServerAddressAndPort` rva 0x54930, `LoadToContainer` rva
  0x54A10, `Parse` rva 0x55990, `NextElement` rva 0x55AD0); `REPORT_chatlogic.md` §5.2
  (`Recv_C2S_GET_CHAT_SERVER_ADDR`, `0x334`); `strings_with_rva.txt`
  (`Succeed in ChannelChattingServerIpList DownLoad.`,
  `Faild to ChannelChattingServerIpList DownLoad, I'll use the Local File.`).

**Config keys**: `<CHAT_SERVER_LIST ENABLE WEB_SERVER LIST_FILE>`.

### 2.6 UnitTest — `MONI-6`

`UnitTest_Run()` loads/validates the config (5 modules, NETWORK, MINIDUMP), round-trips
`WritePacket_A2G_PROTOCOL_VERSION` (type 0x0007, length 8) and reads
`ReadPacket_G2A_KEEP_ALIVE`, exercises `Hash<...>` Add/Find/Remove and `SuffixTree::Add/Find`.
Returns 0 on success, 1 on failure; no gtest dependency. Replaces the original
`testing::InitGoogleTest` + `RUN_ALL_TESTS` branch (`REPORT_framework.md` §2 step 2,
`REPORT_chatlogic.md` §1.1 step 4).

**Config keys**: `<UNIT_TEST ENABLE>`.

---

## 3. Boot wiring the integrator must add to `ChatServer::Initialize`

`main.cpp` (owned here) already loads the config and wires all six subsystems behind their
flags before calling `ChatServer::Initialize`, and shuts them down after `Finialize()`. That
keeps the shipped `false` config inert and preserves the console boot path. Once the
integrator moves the calls into `ChatServer::Initialize` (original location,
`REPORT_framework.md` §2 steps 2–7), **remove the corresponding fallback block in `main.cpp`**
(or at least the `CMailReport::SendStartupNotice()` call) to avoid a duplicate start-up mail.

Add to `src/chat/ChatServer.cpp`:

```cpp
#include "../monitor/MiniDump.h"
#include "../monitor/MailReport.h"
#include "../monitor/PerformanceMonitor.h"
#include "../monitor/LogClients.h"
#include "../monitor/ChatServerList.h"
#include "../monitor/UnitTest.h"

// --- replace the current UNIT_TEST stub (step 4) -------------------------------
UNIT_TEST_CONFIG ut{};
cfg.GetUnitTestConfig(ut);
if (ut.enable) return UnitTest_Run();

// --- after <NETWORK> is read, before IOCP pools (steps 3-4) --------------------
MINIDUMP_CONFIG md{};
if (!cfg.GetMinidumpConfig(md))
    LogErrorA("Failed in loading the minidump config.");
else {
    LogNoticeA("DumpLevel\t[%s]",
        md.dumpLevel == DUMP_LEVEL_LIGHT ? "LIGHT" :
        md.dumpLevel == DUMP_LEVEL_MEDIUM ? "MEDIUM" : "HEAVY");
    MiniDump::Install(static_cast<MiniDump::DumpLevel>(md.dumpLevel), L".");
    MiniDump::SetCrashCallback(&MonitorReportCrash);
}

CHAT_SERVER_LIST_CONFIG csl{};
if (!cfg.GetChatServerListConfig(csl))
    LogErrorA("Failed in loading the chatServerList config.");
else {
    LogNoticeA("Chat Server List[%s]", csl.enable ? "ENABLED" : "DISABLED");
    ChatServerList_Initialize(csl);   // or: LoadChatServerList(cfg) in AuxClients.cpp
}

// --- with the optional clients (step 7) ---------------------------------------
MAIL_REPORT_CONFIG mail{};
if (cfg.GetMailReportConfig(mail)) {
    LogNoticeA("Mail Report\t[%s]", mail.enable ? "ENABLED" : "DISABLED");
    if (mail.enable && CMailReport::Initialize(mail)) CMailReport::SendStartupNotice();
}

PERFORMANCE_MONITOR_CONFIG perf{};
if (cfg.GetPerformanceMonitorConfig(perf)) {
    LogNoticeA("PerformanceMonitor\t[%s]", perf.enable ? "ENABLED" : "DISABLED");
    if (perf.enable && !PerformanceMonitor::Start(perf))
        LogErrorA("Failed to attach the performance monitor.");
}

LOG_SERVER_USE_CONFIG lsu{};
std::vector<AION_LOG_SERVER_CONFIG> aion;
TENCENT_EXTENTION_CONFIG te{};
cfg.GetLogServerUseConfig(lsu);
cfg.GetAionLogServerConfigs(aion);
cfg.GetTencentExtConfig(te);
LogNoticeA("LogClient\t[%s]",      lsu.enable ? "ENABLED" : "DISABLED");
LogNoticeA("Aion Log Client [%s]", aion.size() ? "ENABLED" : "DISABLED");
LogNoticeA("Tencent Extention\t[%s]", te.enable ? "ENABLED" : "DISABLED");
LogClients::Initialize();           // internally gated by the same three flags

// --- shutdown (ChatServer::Finialize) -----------------------------------------
LogClients::Shutdown();
PerformanceMonitor::Stop();
CMailReport::Shutdown();
ChatServerList_Shutdown();
```

Original log strings are quoted verbatim from `REPORT_chatlogic.md` §13 (tabs shown as `\t`),
plus the extra strings in `strings_with_rva.txt` (`Failed in loading the minidump config.`,
`Failed in loading the chatServerList config.`, `Failed to attach the performance monitor.`).

### Required interop change (integrator-owned `src/InteropGlue.cpp`)

`ChattingPacketParserHandler::Recv_C2S_GET_CHAT_SERVER_ADDR` currently calls
`ChatDomain::GetServerAddressAndPort(..., /*portType=*/0)`, whose stub always returns false
and therefore always answers `0x334`. Delegate it to the new implementation:

```cpp
#include "monitor/ChatServerList.h"
...
bool GetServerAddressAndPort(uint32_t gameId, uint64_t gameServerId,
                             wchar_t* ip, int ipCap, uint32_t* port, int portType)
{
    return ChatServerList_GetServerAddressAndPort(gameId, gameServerId, ip, ipCap, port, portType);
}
```

Externs assumed by the monitor code (all satisfied by the current tree):
`LogWriteA/LogWriteW/LogInit` (`util/Log.h`), `ChannelChattingServerConfigParser::GetInstance`
(`util/Config.h`), `Packets` classes, `Hash`/`SuffixTree` (`chat/`). No monitor file calls
into `aux/AuxClients.h` or `InteropGlue.cpp`.

---

## 4. Config.h/.cpp additions

* Added `TLOG_SERVER_CONFIG`, expanded `TENCENT_EXTENTION_CONFIG` (delimiter, nested TLOG,
  room-check, code page, SDK version), added `AION_LOG_SERVER_CONFIG` and
  `GetAionLogServerConfig(s)`.
* Added `LOG_CLIENT_CONFIG`, `LOG_AGENT_CONFIG`, `LOG_SERVER_CONFIG` and a
  `LogClientConfigParser` (`Load("LogClient.xml")` + three getters), mirroring report §11.2.
* Added `PERFORMANCE_MONITOR_CONFIG::logFileDirectory`, `<COUNTER>` element-text parsing,
  UTF-8→wide element text helper, and clearing of accumulating vectors at the start of
  `Load()` so the double load from `main.cpp` + `ChatServer::Initialize` is idempotent.
* Existing `MAIL_REPORT_CONFIG` / `GetMailReportConfig()` were already present.

---

## 5. Open questions / fidelity caveats (with citations)

1. **Q1 — Dump flag mapping.** `REPORT_interserver.md` §12.2 identifies
   `cMiniDump::WriteDump` (rva 0x63240, 625 instructions) and a level→filename table but does
   not record the exact `MINIDUMP_TYPE` bitmask per level. LIGHT/MEDIUM/HEAVY flags above
   follow the conventional NCSoft mapping; adjust if disassembly of rva 0x63240 becomes
   available.
2. **Q2 — MiniDump path / WER boolean / WndProcHook.** Original `Install(level, bool, path,
   WndProcHook)` has four parameters (§12.2); only `DUMP_LEVEL` exists in the shipped XML
   (§11.1). We pass `.` as path, dynamically call `WerSetFlags` for non-LIGHT levels, and do
   not install a WndProc hook.
3. **Q3 — `_KEY` layout and 400/401/402 mapping.** Report §12.4 describes a `union _KEY`
   (u64 gameId/serverId pair) without field order; we key on
   `(gameId << 32) | (u32)gameServerId` and try the full u64 and bare serverId as fallbacks.
   The 400 CLIGATE / 401 GAMEGATE / 402 WEBGATE constants come from the task brief, not from
   the reports; mapping 400/402 → GatePort and 401 → IngamePort is an inference.
4. **Q4 — downloaded list grammar.** §12.4 says `NextElement` performs a *line-oriented*
   parse into `(addr, port1, port2)` but the on-disk example `ChatServerList_Server.xml` is
   XML. Both forms are accepted; the exact downloaded text grammar was not recovered.
5. **Q5 — Tencent SDK.** `tss_load_sdk` / `tss_sdk_get_busi_interf_ext` / `tlog_*` functions
   (§8.2, §10.2) are not available in the reconstruction. The TCP handshake and the
   `IP=`/`PORT=` reader for `TLOG_CONFIG_FILE` are functional stand-ins; no TSS judgement
   callback is implemented (the shipped config has `<TENCENT_EXTENTION ENABLE="false">`).
6. **Q6 — SMTP envelope details.** Report §12.1/strings confirm `HELO`, `MAIL FROM: <%s>`,
   `RCPT TO: <%s>` and reply-code checking but not the whole DATA header block; our headers
   are conventional. The original's `HELO mail.ncsoft.net` literal (strings 0x13F038) was
   replaced by `gethostname()` to keep the client portable.
7. **Q7 — Aion binary format.** `TranslateLog`'s 17-case format-driven binary encoding
   (§10.3) is not reproduced byte-for-byte; `WriteAionLog` forwards text records inside the
   correct `[u16 len]` framing. Enable only when a compatible Aion log server is present.
