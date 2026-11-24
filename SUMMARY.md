// ============================================================================
// Summary of the reverse engineering of D:\service\ChannelChattingServer
// ============================================================================
//
// WHAT THE PROGRAM IS
//   ChannelChattingServer.exe — the channel-based chat server for NCSoft's
//   Blade & Soul (signature string "BNS-CHATTING-START"; the binary also
//   carries the China/Tencent build's TDR/TLOG/UIC/QQ modules).
//   x64 Windows executable, MSVC 2015 (VS2015 Update-era CRT), built
//   2016-11-15, FileVersion 1.0.0.37, ProductVersion 1.0.315.20161115,
//   ~1.5 MB, statically linked CRT, IOCP-based, runs as a Windows service.
//
// HOW IT WAS REVERSE ENGINEERED (all artifacts in analysis/)
//   * The shipped PDB (10.8 MB) was dumped with a custom DIA-SDK tool
//     (analysis/pdb_dump/pdbdump.cpp) -> complete class layouts with the
//     ORIGINAL member names/offsets/types, all function signatures with rvas,
//     all enums/typedefs/globals (pdb_dump/*.txt).
//   * The linker .map gave the original project structure (which .obj each
//     symbol came from: ChattingPacketParserHandler.obj, AccountServer.obj, ...).
//   * The .exe was disassembled with dumpbin and every decorated symbol was
//     undecorated (undname.exe) -> analysis/disasm_readable.txt (21 MB).
//   * Packet type ids were recovered from the packet constructors' immediate
//     operands and from the HandleMessage dispatch jump tables
//     (analysis/packet_ids.txt, packet_dispatch_map.txt).
//   * All string constants were extracted with their rvas
//     (analysis/strings_with_rva.txt); runtime logs in D:\service\...\log
//     confirmed the behaviour.
//   * Four deep-dive reports were produced by analysis agents reading the
//     disassembly: REPORT_chatlogic.md, REPORT_framework.md,
//     REPORT_interserver.md, REPORT_voice.md (~450 KB total).
//
// ARCHITECTURE (recovered)
//   main -> (service install/uninstall or SCM service_main) ->
//   ChatServer::Initialize:
//     load XML config -> log -> version banner -> [gtest mode] ->
//     two IOCP thread pools (internal 2/256, external 3/256) ->
//     optional webgate/log/relay/UIC clients -> new ChatServer ->
//     ServerFramework::Init + StartServer -> MainLoop(1000ms)
//   Five TCP listeners (from <MODULES>):
//     10241 AccountServer  (game clients, CONNECTION_TYPE 6,  max 200000)
//     10254 A2GServer      (game servers,  type 24, max 50)
//     20241 GateServer     (gate/web,      type 25, max 100)
//     10255 Watchdog       (type 255, max 5)
//     10261 ManagementServer (GM tools,  type 23, max 20)
//
// WIRE PROTOCOL (proven equivalent by differential testing, see below)
//   little-endian; header = uint16 length (total incl. 4-byte header) |
//   uint16 type; payload fields in declaration order at natural width
//   (int32 _seq is u16 on the wire);
//   _P_String = u16 charCount + UTF-16LE; _P_StringA/_P_Binary = u16 len + bytes;
//   _P_VarArray<T> = u16 count + elements; ncUuid = 2 x uint64.
//   Write() returns p == start + _length, exactly like the original.
//
// KEY BEHAVIOURS RECOVERED
//   * Two-phase login: Prerecv + PreprocessLogin cache identity on the Session;
//     then the game server (A2G, packet 0x4005 signature login with a 64-byte
//     TwoFish blob keyed by SIGNATURE_LOGIN.KEY) or the NP web gate (0x4006)
//     must answer before S2C_LOGIN_RESULT (0x4002).  The 64-byte blob plaintext
//     is {u32 gameID @0x00, u64 gameServerID @0x04, u64 gameUserID @0x0C,
//     i32 unixtime @0x14, char[24] "BNS-CHATTING-START" @0x20}
//     (offsets verified against disasm 0xD3833-0xD38C7: field compares read
//     rsp+40h/44h/4Ch and the strcmp/time read rsp+60h/54h with dec base rsp+40h).
//     ALLOWED_DIFFTIME=3000 is SECONDS vs time().
//   * Papering (anti-spam): token bucket PAPERING_MAX=4 refilled over
//     PAPERING_TERM=4s per (channel,member); exhaustion => S2C_KICK cause 0x2C8
//     (712) and a BLOCKING_TIME=120s block. Times in config are seconds, stored
//     as ms internally.
//   * Channel model: ChannelMng hash by channelId + SuffixTree by name; members,
//     banned list, single operator (opId), flags, password, voiceState.
//   * Result codes: 0x2BC..0x2D1 channel errors, 0x323..0x32F login errors,
//     0x3E8 internal, 0xFFF malformed/consistency, 0x6A double login, etc.
//   * Voice chat delegates rooms to a RelayClientAgent (async Job queue);
//     disabled by default in the shipped config.
//
// PROOF OF EQUIVALENCE OF THE RECONSTRUCTED PROTOCOL LAYER
//   analysis/difftest + readtest load the ORIGINAL exe into a test process and
//   call its real Read()/Write() by rva next to the reconstructed ones:
//     writes: 57 classes x 3000 trials = 171,000 trials, 0 failures
//     reads:  49 classes x 2000 trials = 98,000 trials, 0 failures
//             + 569,348 truncated-packet probes, 0 disagreements
//
// RECONSTRUCTION (buildable, runnable, verified end-to-end)
//   C:\serverside_re\channelchatting\ChannelChattingServer\
//     src\            all layers: framework/ (IOCP+framing), chat/ (registries,
//                     channel ops, papering), protocol/ (Packets.*, handler,
//                     TwoFish), servers/ (5 listeners), voice/, aux/, util/,
//                     InteropGlue.cpp (cross-layer bridge)
//     build.bat       MSVC build -> build\ChannelChattingServer.exe
//     config\         original ChannelChattingServer.xml
//   Run:  cd build && ChannelChattingServer.exe     (console mode)
//
// END-TO-END VERIFICATION (analysis/e2e_full.ps1, all green)
//   * fake game server on 10254 registers (G2A_GAME_SERVER_ID) and answers
//     A2G_AUTHENTICATE_USER with G2A_AUTHENTICATE_USER_RESULT result=0
//   * client on 10241: C2S_VERSION_INFO -> 0x4031 result=0
//   * C2S_SIGNATURE_LOGIN with a real TwoFish-encrypted blob -> A2G round trip
//     -> S2C_LOGIN_RESULT 0x4002 result=0
//   * C2S_GET_CHAT_ID_FROM_GLOBAL -> 0x4004 result=0 gameUserId=<dbCharId>
//   * C2S_CREATE_CHANNEL -> 0x400C result=0 channelId=0x80000001
//   * second client C2S_JOIN_CHANNEL -> 0x400E result=0 same channelId;
//     first client gets S2C_JOINED_CHANNEL 0x000F broadcast
//   * C2S_CHANNEL_CHATTING from A -> S2C_CHANNEL_CHATTING 0x001A broadcast to B
//     with correct channelId and text
//   * Watchdog 10255: type 0x0803 -> A2M_GET_RUN_TIME_INFO_RESULT 0x0803
//   (23/23 checks pass; see analysis/e2e_last.txt)
//
//   Note: this machine also runs the original Blade & Soul stack under
//   D:\service; its GameDaemon/ArenaLobby processes connect to port 10254 of
//   whatever server is listening there (gameId=54), which is a nice live
//   confirmation that the A2G listener speaks the real protocol.
// ============================================================================
