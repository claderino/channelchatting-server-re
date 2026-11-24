# Working on the other `D:\service` modules (no PDB) — notes for agents

Context: `ChannelChattingServer` is done (see `SUMMARY.md`, repo `claderino/channelchatting-server-re`).
The other daemons/gates under `D:\service\<Module>\bin\*.exe` (GameDaemon, LobbyDaemon, CacheGate,
AccountInventoryDaemon, the StServers farm under `D:\StServers\Bin\Run\0001\`, ...) do **not** ship
PDBs. This file records how to approach them.

## 0. Start a fresh session per module

Each module is ~0.5–1.5 MB of disassembly plus reports. One session per module keeps context clean;
resume a stuck agent by `sessionID` + `model: "opencode/hy4-flash-free"` (OpenCode Go 5-hour limit kills
long agents otherwise). Write every artifact to disk under `analysis/` immediately — reports, dumps,
harnesses — so work survives session death.

## 1. Inventory what's actually there

```
Get-ChildItem D:\service\<Module> -Recurse   # look for *.map (linker map = symbol names + rvas!), *.pdb, *.dmp, log\, *.xml
```

- **`.map` is the poor-man's PDB**: every function/variable name with its rva. Parse it into
  `analysis/<module>_symbols.txt` (rva, name) before disassembling — it makes dumpbin output readable
  and gives you the dispatch tables almost for free.
- `log\` directories contain real runtime log lines — quote them in reports (they confirmed
  packet flows and log strings for ChannelChattingServer).
- `*.dmp` files in the module dir = minidump config is live; note DumpLevel.
- The live stack is running on this machine (SpawnSrv farm on `localhost:6605/apps-state`,
  game daemons on 10254 etc.) — your rebuilt module can be pointed at the real peers for testing.

## 2. Symbol + disassembly pipeline (no PDB)

```
dumpbin /disasm /out:disasm_raw.txt <exe>          # raw
dumpbin /symbols /out:... ; undname on names       # or parse the .map
# join symbols onto disasm -> disasm_readable.txt, then analyze with Select-String + line numbers
# strings: dumpbin /rawdata or strings.exe -> strings_with_rva.txt
```

Write `analysis/REPORT_<module>.md` with **rva + disasm-line citations for every claim** — that is what
made the ChannelChattingServer reports trustworthy and let agents implement in parallel without
stepping on each other.

## 3. Wire protocol, if the module has a listener

Recover the framing first (header size/width, endianness, string/array encodings), then:

- **Differential-test it against the live exe**: load the original with `LoadLibraryEx`, call its
  Read/Write by rva (patch `_crtheap`/`_callnewh`/`__imp_HeapAlloc` as in `analysis/run_difftest.ps1` /
  `run_readtest.ps1`) next to your reconstruction on random inputs. ChannelChattingServer: 171k write +
  98k read trials, 0 failures — that proof is why the protocol layer is trustworthy.
- Packet ids come from packet-constructor immediates and dispatch jump tables.
- Generate `Packets.h/.cpp` (Read/Write pairs), keep the original field names/order (PDB did this for
  us; without it, infer from constructor immediates + struct sizes).

## 4. Implementation layout per module (mirror ChannelChattingServer)

```
<Module>/            build.bat, config/, README.md
  src/               main/, util/ (Config, Log, PacketPrimitives), framework/, protocol/, servers|domain/...
analysis/REPORT_<module>.md, IMPL_*.md, harnesses
```

Reuse the shared skeleton (`util/Config.*`, `util/Log.*`, the framework's framing classes) — copy, don't
fork, so fixes propagate. `build.bat` pattern and MSVC invocation are in
`ChannelChattingServer/build.bat` (VS2022 BuildTools 14.44.35207, WinSDK 10.0.26100.0, `ws2_32.lib`;
`setlocal EnableDelayedExpansion` for the source glob).

Compile-check a single file fast:
`powershell -File analysis\compile_check.ps1 /D_CRT_SECURE_NO_WARNINGS <files.cpp>` (note: no ws2_32 at link).

## 5. Parallel-agent discipline (what worked)

- Split by **directory ownership** (framework / protocol / domain / servers / voice-aux), one agent each,
  all on `opencode/hy4-flash-free`; each writes `analysis/IMPL_<area>.md` with the extern symbols it left.
- One integrator pass afterwards: define the extern bridge (see `ChannelChattingServer/src/InteropGlue.cpp`),
  fix include-order/rename collisions, link, boot, e2e.
- **Beware the reserved-name trap**: a directory named `aux` breaks git on Windows (AUX device). We
  renamed `src/aux` -> `src/auxclients`.

## 6. Layout & locking lessons from ChannelChattingServer (hard-won)

- Keep PDB/layout offsets with `static_assert(offsetof(...))` in **both** the domain header and any
  mirror type in the protocol TU — the handler's mirror Session and Domain.h's Session drifted apart
  and corrupted uuid fields until we asserted offsets.
- Shim containers must match the original in-memory slot sizes (our `Array` had to be 0x10:
  heap-allocated list + heap lock), or cross-TU field reads land in the wrong place.
- Locking: the original's CRITICAL_SECTION is **recursive** — our shim now uses `std::recursive_mutex`.
  "AndLock" contract: the lock stays held until the matching `Unlock`; Hash tracks per-thread LIFO
  groups so one `Unlock` releases exactly one operation's stripes.
- Async framework: create + IOCP-associate the session socket on first use; check `SO_ERROR` after
  ConnectEx (refused connects can complete with ok==TRUE); return failed sessions to the free pool;
  clear `m_sendInFlight` when a send completes; `PacketPool::FreePacket` must not double-free
  (the dtor frees the buffer).
- `ConnectTcpSessionHandler` success flag: `result==1` is success, `0` is failure (we had it inverted).

## 7. Verification bar before calling a module "done"

1. Builds clean via its `build.bat`.
2. Boots, logs the original-style lines, opens its listeners (probe with raw TCP connects).
3. Wire layer difftested against the original exe if it has a listener (0 mismatches).
4. e2e smoke: fake peer(s) + scripted client driving login/main flows; all checks green.
5. Commit to the repo (one top-level dir per module); keep original-binary artifacts (exe/pdb/map/dumps)
   gitignored — they stay local under `D:\service`.
