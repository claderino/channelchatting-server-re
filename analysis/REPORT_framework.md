# ChannelChattingServer.exe — Network / Server Framework Layer

Reverse-engineering report for a faithful C++ reimplementation of the framework layer
(TCP/UDP IOCP engine, session/packet machinery, server templates, timeouts, hash maps,
and the webgate NP framing).  Binary: x64, PDB-recovered symbols.

Sources (all read-only):
- `analysis/disasm_readable.txt` — symbolized disassembly; citations `L<n>` are 1-based line numbers in this file.
- `analysis/pdb_dump/udts.txt` — class/struct layouts; citations `udts.txt L<n>` are 1-based line numbers.
- `analysis/pdb_dump/functions.txt` — rva/length/signature index.
- `analysis/pdb_dump/enums.txt` — enums.
- `analysis/strings_with_rva.txt` and the PE image (`.rdata`) — literal strings.

Conventions: rva values are image-relative (image base `0x140000000`). Pseudocode is
reconstruction from x64 disassembly; names follow the PDB. `folded` notes mark symbols
that MSVC ICF merged (identical code), e.g. `std::list<...>::size` is really
`TcpSession::GetAppData()` when called on `TcpSession*` (`[rcx+0x20]`), and
`std::ios_base::rdstate` is `Packet::GetPacketLength()` (`[rcx+0x14]`).

---

## 1. Architecture

### 1.1 Ownership diagram

```
 g_chatServer (ChatServer : ServerFramework : IConnection + TcpNodeHandlerServerTemplate<AccountServer,Session>)
   |  +0x00  IConnection vtable          (StartServiceW/StopService/Pause/KeepAlive/Connect/~dtor)
   |  +0x58  TcpNodeHandlerServerTemplate subobject (vtable: Connect/Disconnect/Receive/Send/DestroyNode)
   |          +0x00  AutoDestroyWrapper<IoThreadPool>  (main pool)   -> io_thread_pool*
   |          +0x10  AutoDestroyWrapper<TcpNode>       (listening node) -> TcpNode*
   |          +0x20  TimeoutManagerHandlerTemplate<Session>*  (+0x00 vtable, +0x08 ReferenceCount,
   |                     +0x18 TimeoutManager*)                     refcount held by ServerTemplate
   |          +0x38  SessionTemplate "server" fields: timeout period/count ints (+0x80/+0x84)
   |
   +-- ConnectionManager (Manager, 0x60) -- array of IConnection* (connections, net.connectSessionCount)
   |       StartServiceW/StopService/Connect(n)/KeepAlive per connection
   |
   +-- framework (NetworkFramework*) -- singleton factory, no data (sizeof 1)
   +-- ioThreadPool (AutoDestroyWrapper<IoThreadPool>)  -- IOCP handle + worker threads
   |       io_thread_pool{config@0, iocp@8, lock@0x10, threadList@0x38/0x40, referenceCount@0x48}
   |          io_thread{threadHandle, pool, prev, next}  (one per _beginthreadex)
   |
   +-- ioThreadPool_Ex (second AutoDestroyWrapper<IoThreadPool>) -- external clients (webgate, relay, log, etc.)

 TcpNode (0x68, one per listening/connecting endpoint)
   nodeHandle_ ----------> node (0xE0, malloc'd C struct)
      node.nodeConfig{srcIp[64],srcPort,rcvBuf,sndBuf,6 handler fn ptrs} @0
      nodeType (1 tcp-server, 2 tcp-client, 3 udp) @0x80
      nodeSocket (listen socket) @0x88
      freeSendInfoLock @0x90 / freeSendInfo @0xB8  (send_info freelist)
      currentSessionCount @0xC0 / availableSessionCount @0xC4
      maxSessionCount @0xC8 / destroyCount @0xCC / destroyParam @0xD0
      ioThreadPoolHandle @0xD8
   tcpNodeHandler_ ------> ServerTemplate's TcpNodeHandlerServerTemplate vtable
   referenceCount_, destroyed_, tcpSessionLock_ (CRITICAL_SECTION @0x18)
   frontTcpSession_/backTcpSession_ (active list), frontFreeTcpSession_/backFreeTcpSession_
   freeTcpSessionCount_

 TcpSession (0x40)  -- 1 per engine `session`; the framework's "port" object
   +0x00 node_ (TcpNode*), +0x08 session_ (engine session*)
   +0x10 dstAddr[64], +0x18 dstPort, +0x28/+0x30/+0x38 list links & appData slot
   engine `session` (0x198, malloc'd C struct):
      +0x00 socket (SOCKET, -1 invalid), +0x08 connectEvent{OVERLAPPED, session* back ptr @+0x20}
      +0x30 outputBuffer[128] (AcceptEx remote addr / UDP from), +0xB0 addrinfo (client ConnectEx)
      +0xB8 receiveEvent{OVERLAPPED, session* @+0xD8}, +0xE0 receiveWsaBuf{len,buf=+0xF0}
      +0x100 sendEvent{OVERLAPPED, session* @+0x120}
      +0x128 send WSABUF array, +0x130 count, +0x138 sendInfoLock, +0x160/+0x168 send queue
      +0x170 disconnectCount, +0x174 dR1, +0x178 dR2, +0x17C destroyCount, +0x180 destroyReference
      +0x188 appData -> Session* (the C++ SessionTemplate), +0x190 node -> engine node

 Session (0x2D0) : Timeout (+0x00) + ReferenceCount (+0x28) + SessionTemplate fields
   +0x38 TcpSession*, +0x40 AutoDestroyWrapper<PacketParser> -> PacketParser*
   + app-level fields (uuid, channels, flags...) from `class Session` in udts.txt
 PacketParser (0x38): headerLen=2, handler, pool, partial offset, header buf, partial Packet*, appData=Session*
 PacketPool (0x28): one striped CRITICAL_SECTION per pool slot, free lists, alloc/free cursors

 AccountServer (singleton) : ServerTemplate<AccountServer,Session>
   holds ChatServer* + app managers (UserCache, SessionMng, ChannelMng, Directory, ...)
```

### 1.2 Receive / send data flow

```
 client connect
   ServerFramework::MainLoop -> ConnectionManager::Connect(n) -> IConnection::Connect(n)
     -> ServerTemplate::Connect(n): need = n - (avail - current); TcpNode::ConnectTcpSession(need,NULL,0)
        -> pops TcpSessions from free list -> ConnectSession(s,ip,port)
           -> server: CreateTcpSocket + AcceptEx(listenSock, acceptSock, outputBuffer[128], 0,0,128,...)
   IOCP completion (key=2, overlapped=&session->connectEvent)
     -> ProcessNetwork: associate accepted socket with IOCP key 2; SO_UPDATE_ACCEPT_CONTEXT;
        getpeername/getnameinfo => peer ip/port; node->connectSessionHandler(s, ip, port, 1)
          -> TcpNode::ConnectSessionHandler -> TcpNodeHandlerServerTemplate::ConnectTcpSessionHandler
             -> SessionTemplate<Session>::AllocSession(tcpSession, pool, parserHandler)
                -> PacketParser::Create(2,handler,pool) + new Session(tcpSession,parser)
             -> Session::Retain(); TcpSession::SetAppData(session); AttachTimeout(session)
             -> TcpNode::ConnectSessionHandler puts the TcpSession back on the free list (result=1)
        -> RequestReceive(s): WSARecv with session->receiveWsaBuf, completion = &session->receiveEvent

 WSARecv completion (key=2, overlapped=&session->receiveEvent)
   -> ProcessNetwork -> ProcessReceiveBuffer(s,bytes) -> node->receiveDataHandler(s, buf, bytes, ip, port)
      -> TcpNode::ReceiveDataHandler -> handler->ReceiveDataHandler(node, tcpSession, data, len)
         -> TcpNodeHandlerServerTemplate::ReceiveDataHandler:
              UpdateTimeout(session); session->ParseData(data,len) -> PacketParser::ParseData
              -> PacketParserHandlerTemplate::PacketHandler -> Session::ProcessPacket(...)
   -> RequestReceive(s) again (one outstanding recv per session)

 application send
   WritePacket_W::Write(buf) (fills length-prefixed wire buffer)
     -> SendPacket<W>(tcpSession, W, pool): p=pool->AllocPacket(W::GetLength()); W::Write(p->buf);
        p->SetPacketLength(len); tcpSession->SendPacket(p) [extra ref moves to completion]
     -> SendDataTo(s, buf, len, p): send_info queue; WSASend (gather of up to sndBuf bytes)
   WSASend completion -> ProcessNetwork -> ProcessSendBuffer(s,bytes) -> node->sendDataHandler(...,result=1)
      -> TcpNode::SendDataHandler -> handler->SendPacketHandler(node,tcpSession,packet,result)
         -> AutoReleaseWrapper<Packet> releases the Packet ref; queue drains -> RequestSend again

 timeout / disconnect
   MainLoop -> Manager.KeepAlive -> ServerTemplate::KeepAlive -> CheckTimeout(period,count)
      -> TimeoutManager::CheckTimeout -> handler->TimeoutHandler(manager,timeout)
         -> dynamic_cast<Session*> -> DetachTimeout -> Retain -> Session::Disconnect() [S2C_KICK] -> Release
   Session::Disconnect -> TcpSession::Disconnect -> ++disconnectCount==1 -> dR1 chain -> socket close
      -> dR2==-1: flush queued sends with result 0, disconnectSessionHandler, counters--, destroy chain
      -> destroyReference==-1: destroySessionHandler, DecreaseMaxSessionCount, FreeSession
```

### 1.3 Enums (verbatim, `enums.txt`)

```
649: enum PARSEMODE : int32_t { PARSE_NONE=0, PARSE_HEADER=1, PARSE_CONTENTS=2 }
655: enum HEADERTYPE : int32_t { HEADER_NONE=0, HEADER_REQUEST=1, HEADER_RESPONSE=2 }
722: enum connection_service_state_t : int32_t { STOPPED=0, STARTED=1, PAUSED=2, ERROR=<variant> }
1387: enum node_type : int32_t { NODE_TYPE_TCP_SERVER=1, NODE_TYPE_TCP_CLIENT=2, NODE_TYPE_UDP_NODE=3 }
```

---

## 2. Startup / shutdown sequence (ChatServer)

`ChatServer::service_main` (L268691, rva `0xEE3B0`): derives working directory from
`GetModuleFileNameA`, `RegisterServiceCtrlHandlerExA`, sets service status STARTING,
calls `ChatServer::Initialize(argc,argv)`, sets RUNNING, then `g_chatServer->MainLoop(1000)`
(L268837, `edx=0x3E8`), sets STOPPING, `ChatServer::Finialize`, sets STOPPED.

`ChatServer::Initialize` (L267835, rva `0xED800`):
1. `LoadConfiguration()`; on failure print and return -1.
2. `SetLogLibConfig`, read version resources, unit-test config (if enabled → `testing::InitGoogleTest` + `Run`, return).
3. Read spam-protection / spam-report / network / minidump config. `NETWORK_CONFIG` (L12158) gives
   `maxIocpThreads, maxThreads, maxIocpThreadsExternal, maxThreadsExternal`.
4. `cMiniDump::Install(...)`, `LoadChatServerList`, `PrintConfiguration`.
5. `NetworkFramework::MakeNetworkFramework()` → global `framework`.
6. Two IO pools: `IoThreadPool::Create(ecx=maxThreads, edx=maxIocpThreads)` stored in
   `ioThreadPool` (L268217), and `Create(ecx=maxThreadsExternal, edx=maxIocpThreadsExternal)`
   stored in `ioThreadPool_Ex` (L268241).  Failures → -1.
7. Optional subsystems: mail report, performance monitor, `WebGateClient::CreateClients(pool,maxThreads)`
   (L268354), log clients, `AionLogClient::CreateClient`, `RelayClientAgent::CreateRelayClients`,
   Tencent UIC/TLog clients, `CMailReport::SendMail` startup notice.
8. `g_chatServer = new ChatServer(ioThreadPool, ioThreadPool_Ex)` (size `0x3D8`) (L268601-268633).
9. `g_chatServer->ServerFramework::Init(configParser)` (L268643) and `StartServer()` (L268648);
   any failure → `LogClient::StopService()`, return -1.

`ChatServer::ChatServer(AutoDestroyWrapper<IoThreadPool>&, AutoDestroyWrapper<IoThreadPool>&)`
(L23865, rva `0x185F0`): `ServerFramework::ServerFramework()`; installs ChatServer vtable;
forwards both pool wrappers into `ServerTemplate<AccountServer,Session>` ctor (L9609, `0xA580`):
`IConnection::IConnection()` → `TcpNodeHandlerServerTemplate` ctor (`0xB950`: TcpNodeHandler ctor,
vtable, pool wrapper at +8, `AutoDestroyWrapper<TcpNode>` at +0x10, +0x20 = NULL timeout manager),
server vtable, config ints at +0x80/+0x84.

`ChatServer::MakeConnectionObject(int)` (rva `0xED440`) returns the singleton `AccountServer`
via `ServerFrameworkConnectionManager`; `AccountServer::StartServiceW` (rva `0xF22C0`) is the
`IConnection::StartServiceW` entry used by `ConnectionManager`.

`ChatServer::Finialize` (rva `0xED0A0`): stop spam client; if `g_chatServer->+0x8 != 0`
`ServerFramework::StopServer()`; log cache/session/channel sizes; delete log/relay/webgate clients;
reset both pool wrappers (joins IO threads); final mail; `delete g_chatServer`;
`delete framework`; `LOG_LIB::FinializeLobLib()`.

`ChatServer::service_handler` (rva `0xEC2A0`) handles SERVICE_CONTROL_STOP (code 1) by setting
`g_chatServer->+0x8 = 1` — the global stop flag checked in `ServerFramework::MainLoop`.

---

## 3. Class / struct layouts (verbatim from `pdb_dump/udts.txt`)

The blocks below are copied untruncated from `udts.txt`; each header gives the exact 1-based line
range in that file, and each member line is prefixed with its `udts.txt` line number. Members are
listed with their byte offset from the start of the object. Methods are listed with their rva when
the PDB contains one (rva 0 = not emitted in this binary).

Note: the PDB contains no standalone `class Connection`; the connection abstraction is
`IConnection` (L13685) plus the concrete `ServerFramework::ServerFrameworkConnectionManager`
(L12250), both included below. `NetworkFramework` (L21322) is an empty singleton factory.


=====[udts.txt L4296-4315]=====
4296: class Packet {  // sizeof=40 (0x28)
4297:     PacketPool* packetPool_;  // +0x0000 (size 0)
4298:     char* packetBuffer_;  // +0x0008 (size 0)
4299:     int32_t packetBufferLength_;  // +0x0010 (size 0)
4300:     int32_t packetLength_;  // +0x0014 (size 0)
4301:     unsigned long referenceCount_;  // +0x0018 (size 0)
4302:     Packet* nextPacket_;  // +0x0020 (size 0)
4303:     // method: void Packet(class PacketPool *, int)   rva=0x00000000 len=0x0
4304:     // method: void ~Packet()   rva=0x00000000 len=0x0
4305:     // method: void Retain()   rva=0x00000000 len=0x0
4306:     // method: void Packet::Release()   rva=0x00055c40 len=0x20
4307:     // method: class Packet * Clone()   rva=0x00000000 len=0x0
4308:     // method: char * Packet::GetPacketBuffer()   rva=0x00002ca0 len=0xf
4309:     // method: int Packet::GetPacketBufferLength()   rva=0x0001c410 len=0xe
4310:     // method: void Packet::SetPacketLength(int)   rva=0x00001ce0 len=0x16
4311:     // method: int Packet::GetPacketLength()   rva=0x00001d00 len=0xe
4312:     // method: int Packet::InitPacket()   rva=0x00055c00 len=0x3b
4313:     // method: void DeinitPacket()   rva=0x00000000 len=0x0
4314:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
4315: };
=====[udts.txt L4317-4339]=====
4317: class PacketPool {  // sizeof=40 (0x28)
4318:     int32_t packetBufferLength_;  // +0x0000 (size 0)
4319:     int32_t packetPoolCount_;  // +0x0004 (size 0)
4320:     int32_t referenceCount_;  // +0x0008 (size 0)
4321:     int32_t destroyed_;  // +0x000c (size 0)
4322:     _RTL_CRITICAL_SECTION* packetLock_;  // +0x0010 (size 0)
4323:     Packet** freePacket_;  // +0x0018 (size 0)
4324:     unsigned long allocIndex_;  // +0x0020 (size 0)
4325:     unsigned long freeIndex_;  // +0x0024 (size 0)
4326:     // method: void PacketPool(int, int)   rva=0x00000000 len=0x0
4327:     // method: void ~PacketPool()   rva=0x00000000 len=0x0
4328:     // method: class PacketPool * PacketPool::Create(int, int)   rva=0x00055e70 len=0x8c
4329:     // method: void PacketPool::Destroy()   rva=0x00055f00 len=0x41
4330:     // method: int PreparePacket(int)   rva=0x00000000 len=0x0
4331:     // method: class Packet * PacketPool::AllocPacket(int)   rva=0x00055f50 len=0x125
4332:     // method: int PacketPool::InitPacketPool()   rva=0x00055c60 len=0xf8
4333:     // method: void PacketPool::DeinitPacketPool()   rva=0x00055d60 len=0x106
4334:     // method: void DecreaseReferenceCount()   rva=0x00000000 len=0x0
4335:     // method: void PacketPool::FreePacket(class Packet *)   rva=0x00056080 len=0xe4
4336:     // method: void PushFreePacket(int, class Packet *)   rva=0x00000000 len=0x0
4337:     // method: class Packet * PopFreePacket(int)   rva=0x00000000 len=0x0
4338:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
4339: };
=====[udts.txt L4341-4360]=====
4341: class PacketParser {  // sizeof=56 (0x38)
4342:     int32_t packetHeaderLength_;  // +0x0000 (size 0)
4343:     PacketParserHandler* packetParserHandler_;  // +0x0008 (size 0)
4344:     PacketPool* packetPool_;  // +0x0010 (size 0)
4345:     int32_t packetOffset_;  // +0x0018 (size 0)
4346:     char* packetHeader_;  // +0x0020 (size 0)
4347:     Packet* packet_;  // +0x0028 (size 0)
4348:     void* appData_;  // +0x0030 (size 0)
4349:     // method: void PacketParser(int, class PacketParserHandler *, class PacketPool *)   rva=0x00000000 len=0x0
4350:     // method: void ~PacketParser()   rva=0x00000000 len=0x0
4351:     // method: class PacketParser * PacketParser::Create(int, class PacketParserHandler *, class PacketPool *)   rva=0x000561c0 len=0xa3
4352:     // method: void PacketParser::Destroy()   rva=0x00056270 len=0x54
4353:     // method: int PacketParser::ResetParser()   rva=0x000562d0 len=0x40
4354:     // method: int PacketParser::ParseData(char *, int)   rva=0x00056310 len=0x24f
4355:     // method: void PacketParser::SetAppData(void *)   rva=0x000031c0 len=0x19
4356:     // method: void * PacketParser::GetAppData()   rva=0x000031e0 len=0xf
4357:     // method: int PacketParser::InitPacketParser()   rva=0x00056170 len=0x44
4358:     // method: void DeinitPacketParser()   rva=0x00000000 len=0x0
4359:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
4360: };
=====[udts.txt L4492-4498]=====
4492: class PacketParserHandler {  // sizeof=8 (0x8)
4493:     // method: int GetPacketLength(class PacketParser *, char *)   rva=0x00000000 len=0x0
4494:     // method: void PacketHandler(class PacketParser *, class Packet *)   rva=0x00000000 len=0x0
4495:     // method: void PacketParserHandler(const class PacketParserHandler & const)   rva=0x00000000 len=0x0
4496:     // method: void PacketParserHandler::PacketParserHandler()   rva=0x00004c30 len=0x1a
4497:     // method: class PacketParserHandler & const operator=(const class PacketParserHandler & const)   rva=0x00000000 len=0x0
4498: };
=====[udts.txt L4362-4371]=====
4362: class TcpNodeHandler {  // sizeof=8 (0x8)
4363:     // method: void ConnectTcpSessionHandler(class TcpNode *, class TcpSession *, int)   rva=0x00000000 len=0x0
4364:     // method: void DisconnectTcpSessionHandler(class TcpNode *, class TcpSession *)   rva=0x00000000 len=0x0
4365:     // method: void ReceiveDataHandler(class TcpNode *, class TcpSession *, char *, int)   rva=0x00000000 len=0x0
4366:     // method: void SendPacketHandler(class TcpNode *, class TcpSession *, class Packet *, int)   rva=0x00000000 len=0x0
4367:     // method: void DestroyTcpNodeHandler(class TcpNode *)   rva=0x00000000 len=0x0
4368:     // method: void TcpNodeHandler(const class TcpNodeHandler & const)   rva=0x00000000 len=0x0
4369:     // method: void TcpNodeHandler::TcpNodeHandler()   rva=0x000056f0 len=0x1a
4370:     // method: class TcpNodeHandler & const operator=(const class TcpNodeHandler & const)   rva=0x00000000 len=0x0
4371: };
=====[udts.txt L4382-4418]=====
4382: class TcpNode {  // sizeof=104 (0x68)
4383:     void* nodeHandle_;  // +0x0000 (size 0)
4384:     TcpNodeHandler* tcpNodeHandler_;  // +0x0008 (size 0)
4385:     int32_t referenceCount_;  // +0x0010 (size 0)
4386:     int32_t destroyed_;  // +0x0014 (size 0)
4387:     _RTL_CRITICAL_SECTION tcpSessionLock_;  // +0x0018 (size 0)
4388:     TcpSession* frontTcpSession_;  // +0x0040 (size 0)
4389:     TcpSession* backTcpSession_;  // +0x0048 (size 0)
4390:     TcpSession* frontFreeTcpSession_;  // +0x0050 (size 0)
4391:     TcpSession* backFreeTcpSession_;  // +0x0058 (size 0)
4392:     int32_t freeTcpSessionCount_;  // +0x0060 (size 0)
4393:     // method: void TcpNode::TcpNode(void *, class TcpNodeHandler *)   rva=0x00056900 len=0x45
4394:     // method: void ~TcpNode()   rva=0x00000000 len=0x0
4395:     // method: int TcpNode::Destroy()   rva=0x00056950 len=0x146
4396:     // method: int TcpNode::CreateFreeTcpSession(int)   rva=0x00056aa0 len=0x384
4397:     // method: int TcpNode::GetFreeTcpSessionCount()   rva=0x00010630 len=0xe
4398:     // method: int ConnectTcpSession(int, const char *, unsigned short, int *)   rva=0x00000000 len=0x0
4399:     // method: int TcpNode::ConnectTcpSession(int, const char *, unsigned short)   rva=0x00056f70 len=0x6d
4400:     // method: int TcpNode::ConnectTcpSession(const char *, unsigned short)   rva=0x00056f60 len=0x8
4401:     // method: int TcpNode::ConnectTcpSession(const char *, unsigned short, void *)   rva=0x00056e30 len=0x125
4402:     // method: int TcpNode::GetCurrentTcpSessionCount()   rva=0x000572f0 len=0x1d
4403:     // method: int TcpNode::GetAvailableTcpSessionCount()   rva=0x00057310 len=0x1d
4404:     // method: int TcpNode::GetMaxTcpSessionCount()   rva=0x00057330 len=0x1d
4405:     // method: void TcpNode::ConnectSessionHandler(void *, const char *, unsigned short, int)   rva=0x00056fe0 len=0xae
4406:     // method: void TcpNode::DisconnectSessionHandler(void *)   rva=0x00057090 len=0x9d
4407:     // method: void TcpNode::ReceiveDataHandler(void *, char *, int, const char *, unsigned short)   rva=0x00057130 len=0x3d
4408:     // method: void TcpNode::SendDataHandler(void *, char *, int, const char *, unsigned short, void *, int)   rva=0x00057170 len=0x40
4409:     // method: void TcpNode::DestroySessionHandler(void *)   rva=0x000571b0 len=0xf5
4410:     // method: void TcpNode::DestroyNodeHandler(void *, void *)   rva=0x000572b0 len=0x3f
4411:     // method: void DecreaseReferenceCount()   rva=0x00000000 len=0x0
4412:     // method: void PushBackTcpSession(class TcpSession *)   rva=0x00000000 len=0x0
4413:     // method: class TcpSession * PopFrontTcpSession()   rva=0x00000000 len=0x0
4414:     // method: void PushBackFreeTcpSession(class TcpSession *)   rva=0x00000000 len=0x0
4415:     // method: void EraseFreeTcpSession(class TcpSession *)   rva=0x00000000 len=0x0
4416:     // method: class TcpSession * PopFrontFreeTcpSession()   rva=0x00000000 len=0x0
4417:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
4418: };
=====[udts.txt L4428-4449]=====
4428: class TcpSession {  // sizeof=64 (0x40)
4429:     TcpNode* tcpNode_;  // +0x0000 (size 0)
4430:     void* sessionHandle_;  // +0x0008 (size 0)
4431:     char* dstIp_;  // +0x0010 (size 0)
4432:     uint16_t dstPort_;  // +0x0018 (size 0)
4433:     void* appData_;  // +0x0020 (size 0)
4434:     TcpSession* prevFreeTcpSession_;  // +0x0028 (size 0)
4435:     TcpSession* nextFreeTcpSession_;  // +0x0030 (size 0)
4436:     TcpSession* nextTcpSession_;  // +0x0038 (size 0)
4437:     // method: void TcpSession(class TcpNode *, void *)   rva=0x00000000 len=0x0
4438:     // method: void ~TcpSession()   rva=0x00000000 len=0x0
4439:     // method: void TcpSession::Disconnect()   rva=0x00057420 len=0x2b
4440:     // method: int TcpSession::SendPacket(class Packet *)   rva=0x00057450 len=0x64
4441:     // method: const char * TcpSession::GetDstIp()   rva=0x0002dc70 len=0xf
4442:     // method: unsigned short TcpSession::GetDstPort()   rva=0x00003190 len=0xf
4443:     // method: void TcpSession::SetAppData(void *)   rva=0x000031a0 len=0x19
4444:     // method: void * TcpSession::GetAppData()   rva=0x00049140 len=0xf
4445:     // method: int TcpSession::SetDstAddr(const char *, unsigned short)   rva=0x00057390 len=0x8e
4446:     // method: int TcpSession::InitSession()   rva=0x00057350 len=0x3c
4447:     // method: void DeinitSession()   rva=0x00000000 len=0x0
4448:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
4449: };
=====[udts.txt L4451-4468]=====
4451: class NpPacketParser {  // sizeof=72 (0x48)
4452:     PARSEMODE m_parseMode;  // +0x0008 (size 0)
4453:     NpPacketParser::HeaderInfo m_headerInfo;  // +0x0010 (size 0)
4454:     Packet* m_prevPacket;  // +0x0030 (size 0)
4455:     NpPacketParserHandler* m_npPacketParserHandler;  // +0x0038 (size 0)
4456:     PacketPool* m_packetPool;  // +0x0040 (size 0)
4457:     // method: void NpPacketParser(const class NpPacketParser & const)   rva=0x00000000 len=0x0
4458:     // method: void NpPacketParser::NpPacketParser(class NpPacketParserHandler *, class PacketPool *)   rva=0x00001d10 len=0x72
4459:     // method: void NpPacketParser::~NpPacketParser()   rva=0x00001d90 len=0x15
4460:     // method: class NpPacketParser * NpPacketParser::Create(class NpPacketParserHandler *, class PacketPool *)   rva=0x000fef70 len=0x86
4461:     // method: void NpPacketParser::Destroy()   rva=0x000fef10 len=0x4e
4462:     // method: void NpPacketParser::Reset()   rva=0x000ff600 len=0x5d
4463:     // method: void NpPacketParser::ParseData(char *, int)   rva=0x000ff000 len=0x5ed
4464:     // method: void NpPacketParser::ParseHeader(char *, int)   rva=0x000feab0 len=0x44f
4465:     // method: void NpPacketParser::ParseContents(char *, int)   rva=0x000fe9d0 len=0xd6
4466:     // method: class NpPacketParser & const operator=(const class NpPacketParser & const)   rva=0x00000000 len=0x0
4467:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
4468: };
=====[udts.txt L4420-4426]=====
4420: class NpPacketParserHandler {  // sizeof=8 (0x8)
4421:     // method: void HandleResponse(int, unsigned int, char *, int)   rva=0x00000000 len=0x0
4422:     // method: void HandleRequest(char *, unsigned int, char *, int)   rva=0x00000000 len=0x0
4423:     // method: void NpPacketParserHandler(const class NpPacketParserHandler & const)   rva=0x00000000 len=0x0
4424:     // method: void NpPacketParserHandler::NpPacketParserHandler()   rva=0x00050df0 len=0x1a
4425:     // method: class NpPacketParserHandler & const operator=(const class NpPacketParserHandler & const)   rva=0x00000000 len=0x0
4426: };
=====[udts.txt L4470-4478]=====
4470: struct NpPacketParser::HeaderInfo {  // sizeof=32 (0x20)
4471:     HEADERTYPE type;  // +0x0000 (size 0)
4472:     char* uri;  // +0x0008 (size 0)
4473:     int32_t status;  // +0x0010 (size 0)
4474:     int32_t transactionId;  // +0x0014 (size 0)
4475:     int32_t contentlength;  // +0x0018 (size 0)
4476:     // method: void NpPacketParser::HeaderInfo::HeaderInfo()   rva=0x00001db0 len=0x47
4477:     // method: void NpPacketParser::HeaderInfo::Clear()   rva=0x00001e00 len=0x42
4478: };
=====[udts.txt L12585-12605]=====
12585: class TcpNodeHandlerServerTemplate<AccountServer,Session> {  // sizeof=40 (0x28)
12586:     // base TcpNodeHandler @ +0x0000 (size 8)
12587:     AutoDestroyWrapper<IoThreadPool>& m_ioThreadPool;  // +0x0008 (size 0)
12588:     AutoDestroyWrapper<TcpNode> m_tcpNode;  // +0x0010 (size 0)
12589:     TimeoutManagerHandlerTemplate<Session>* m_timeoutManager;  // +0x0020 (size 0)
12590:     // method: void TcpNodeHandlerServerTemplate<AccountServer,Session>(const class TcpNodeHandlerServerTemplate<AccountServer,Session> & const)   rva=0x00000000 len=0x0
12591:     // method: void TcpNodeHandlerServerTemplate<AccountServer,Session>::TcpNodeHandlerServerTemplate<AccountServer,Session>(class AutoDestroyWrapper<IoThreadPool> & const)   rva=0x0000b950 len=0x5f
12592:     // method: void TcpNodeHandlerServerTemplate<AccountServer,Session>::~TcpNodeHandlerServerTemplate<AccountServer,Session>()   rva=0x0000a660 len=0x2e
12593:     // method: class TcpNodeHandlerServerTemplate<AccountServer,Session> & const operator=(const class TcpNodeHandlerServerTemplate<AccountServer,Session> & const)   rva=0x00000000 len=0x0
12594:     // method: void TcpNodeHandlerServerTemplate<AccountServer,Session>::ConnectTcpSessionHandler(class TcpNode *, class TcpSession *, int)   rva=0x0000c910 len=0x12e
12595:     // method: void TcpNodeHandlerServerTemplate<AccountServer,Session>::DisconnectTcpSessionHandler(class TcpNode *, class TcpSession *)   rva=0x0000ca40 len=0xd1
12596:     // method: void TcpNodeHandlerServerTemplate<AccountServer,Session>::ReceiveDataHandler(class TcpNode *, class TcpSession *, char *, int)   rva=0x0000cb20 len=0xbe
12597:     // method: void TcpNodeHandlerServerTemplate<AccountServer,Session>::SendPacketHandler(class TcpNode *, class TcpSession *, class Packet *, int)   rva=0x0000cbe0 len=0xce
12598:     // method: void TcpNodeHandlerServerTemplate<AccountServer,Session>::DestroyTcpNodeHandler(class TcpNode *)   rva=0x00002d50 len=0xb
12599:     // method: void DisconnectSessionHandler(class AccountServer *, class Session *)   rva=0x00000000 len=0x0
12600:     // method: void TcpNodeHandlerServerTemplate<AccountServer,Session>::UpdateTimeout(class TcpSession *)   rva=0x0000ccb0 len=0x7f
12601:     // method: const wchar_t * GetServerName()   rva=0x00000000 len=0x0
12602:     // method: class PacketPool * GetPacketPool()   rva=0x00000000 len=0x0
12603:     // method: class PacketParserHandler * GetPacketParserHandler()   rva=0x00000000 len=0x0
12604:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
12605: };
=====[udts.txt L9734-9748]=====
9734: class SessionTemplate<Session> {  // sizeof=80 (0x50)
9735:     // base Timeout @ +0x0000 (size 40)
9736:     // base ReferenceCount @ +0x0028 (size 16)
9737:     TcpSession* m_session;  // +0x0038 (size 0)
9738:     AutoDestroyWrapper<PacketParser> m_parser;  // +0x0040 (size 0)
9739:     // method: void SessionTemplate<Session>(const class SessionTemplate<Session> & const)   rva=0x00000000 len=0x0
9740:     // method: void SessionTemplate<Session>::SessionTemplate<Session>(class TcpSession *, class PacketParser *)   rva=0x00048c30 len=0x7b
9741:     // method: void SessionTemplate<Session>::~SessionTemplate<Session>()   rva=0x00048cb0 len=0x59
9742:     // method: class Session * SessionTemplate<Session>::AllocSession(class TcpSession *, class PacketPool *, class PacketParserHandler *)   rva=0x0000d8c0 len=0x117
9743:     // method: int SessionTemplate<Session>::ParseData(char *, int)   rva=0x00032390 len=0x3b
9744:     // method: class TcpSession * SessionTemplate<Session>::GetSession()   rva=0x000323d0 len=0xf
9745:     // method: void SessionTemplate<Session>::Disconnect()   rva=0x0004f870 len=0x28
9746:     // method: class SessionTemplate<Session> & const operator=(const class SessionTemplate<Session> & const)   rva=0x00000000 len=0x0
9747:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
9748: };
=====[udts.txt L5043-5061]=====
5043: class ServerTemplate<AccountServer,Session> {  // sizeof=136 (0x88)
5044:     // base IConnection @ +0x0000 (size 88)
5045:     // base TcpNodeHandlerServerTemplate<AccountServer,Session> @ +0x0058 (size 40)
5046:     unsigned long m_timeoutPeriod;  // +0x0080 (size 0)
5047:     int32_t m_timeoutCount;  // +0x0084 (size 0)
5048:     // method: void ServerTemplate<AccountServer,Session>(const class ServerTemplate<AccountServer,Session> & const)   rva=0x00000000 len=0x0
5049:     // method: void ServerTemplate<AccountServer,Session>::ServerTemplate<AccountServer,Session>(class AutoDestroyWrapper<IoThreadPool> & const, int, int)   rva=0x0000a580 len=0x7f
5050:     // method: void ServerTemplate<AccountServer,Session>::~ServerTemplate<AccountServer,Session>()   rva=0x0000a600 len=0x52
5051:     // method: int ServerTemplate<AccountServer,Session>::StartServiceW()   rva=0x0000cd30 len=0x2ea
5052:     // method: int ServerTemplate<AccountServer,Session>::StopService()   rva=0x0000d020 len=0x96
5053:     // method: void ServerTemplate<AccountServer,Session>::Connect(int)   rva=0x0000d0c0 len=0x109
5054:     // method: void ServerTemplate<AccountServer,Session>::KeepAlive()   rva=0x00006370 len=0x33
5055:     // method: void ServerTemplate<AccountServer,Session>::DisconnectSessionHandler(class AccountServer *, class Session *)   rva=0x00032710 len=0x10
5056:     // method: const wchar_t * GetServerName()   rva=0x00000000 len=0x0
5057:     // method: class PacketPool * GetPacketPool()   rva=0x00000000 len=0x0
5058:     // method: class PacketParserHandler * GetPacketParserHandler()   rva=0x00000000 len=0x0
5059:     // method: class ServerTemplate<AccountServer,Session> & const operator=(const class ServerTemplate<AccountServer,Session> & const)   rva=0x00000000 len=0x0
5060:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
5061: };
=====[udts.txt L12230-12248]=====
12230: class ServerFramework {  // sizeof=128 (0x80)
12231:     int32_t serviceStop;  // +0x0008 (size 0)
12232:     int32_t Initialized;  // +0x000c (size 0)
12233:     ServerFramework::ServerFrameworkConnectionManager Manager;  // +0x0010 (size 0)
12234:     std::unique_ptr<ConfigurationManager,std::default_delete<ConfigurationManager> > m_configurationManager;  // +0x0078 (size 0)
12235:     // method: void ServerFramework(const class ServerFramework & const)   rva=0x00000000 len=0x0
12236:     // method: void ServerFramework::ServerFramework()   rva=0x00103440 len=0xac
12237:     // method: void ServerFramework::~ServerFramework()   rva=0x001033e0 len=0x54
12238:     // method: int ServerFramework::Init(class ChannelChattingServerConfigParser & const)   rva=0x00103280 len=0x155
12239:     // method: int ServerFramework::StartServer()   rva=0x00102fa0 len=0xc6
12240:     // method: int ServerFramework::StopServer()   rva=0x001030e0 len=0x18b
12241:     // method: void ServerFramework::MainLoop(unsigned long)   rva=0x00102d90 len=0x117
12242:     // method: int ServerFramework::Deinit()   rva=0x00102eb0 len=0xe1
12243:     // method: class IConnection * MakeConnectionObject(int)   rva=0x00000000 len=0x0
12244:     // method: void ServerFramework::KeepAlive()   rva=0x00037460 len=0x6
12245:     // method: class ServerFramework & const operator=(const class ServerFramework & const)   rva=0x00000000 len=0x0
12246:     // method: void __local_vftable_ctor_closure()   rva=0x00000000 len=0x0
12247:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
12248: };
=====[udts.txt L12250-12259]=====
12250: class ServerFramework::ServerFrameworkConnectionManager {  // sizeof=104 (0x68)
12251:     // base ConnectionManager @ +0x0000 (size 96)
12252:     ServerFramework* Framework;  // +0x0060 (size 0)
12253:     // method: void ServerFrameworkConnectionManager(const class ServerFramework::ServerFrameworkConnectionManager & const)   rva=0x00000000 len=0x0
12254:     // method: void ServerFramework::ServerFrameworkConnectionManager::ServerFrameworkConnectionManager(class ServerFramework *)   rva=0x00048680 len=0x3f
12255:     // method: void ServerFramework::ServerFrameworkConnectionManager::~ServerFrameworkConnectionManager()   rva=0x000486c0 len=0x27
12256:     // method: class IConnection * ServerFramework::ServerFrameworkConnectionManager::MakeConnectionObject(int)   rva=0x000486f0 len=0x2e
12257:     // method: class ServerFramework::ServerFrameworkConnectionManager & const operator=(const class ServerFramework::ServerFrameworkConnectionManager & const)   rva=0x00000000 len=0x0
12258:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
12259: };
=====[udts.txt L21322-21330]=====
21322: class NetworkFramework {  // sizeof=1 (0x1)
21323:     static int32_t s_count;  // rva=0x00175d44
21324:     // method: class NetworkFramework * NetworkFramework::MakeNetworkFramework()   rva=0x00018810 len=0x59
21325:     // method: void NetworkFramework::~NetworkFramework()   rva=0x00018870 len=0x21
21326:     // method: void NetworkFramework(const class NetworkFramework & const)   rva=0x00000000 len=0x0
21327:     // method: void NetworkFramework::NetworkFramework()   rva=0x000188a0 len=0x5c
21328:     // method: class NetworkFramework & const operator=(const class NetworkFramework & const)   rva=0x00000000 len=0x0
21329:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
21330: };
=====[udts.txt L12276-12300]=====
12276: class ConnectionManager {  // sizeof=96 (0x60)
12277:     std::map<int,IConnection *,std::less<int>,std::allocator<std::pair<int const ,IConnection *> > > Connections;  // +0x0008 (size 0)
12278:     _RTL_CRITICAL_SECTION ConnectionsLock;  // +0x0028 (size 0)
12279:     int32_t NumberOfServiceInfos;  // +0x0050 (size 0)
12280:     connection_service_info_t* ServiceInfos;  // +0x0058 (size 0)
12281:     // method: void ConnectionManager(const class ConnectionManager & const)   rva=0x00000000 len=0x0
12282:     // method: void ConnectionManager::ConnectionManager()   rva=0x001021b0 len=0x79
12283:     // method: void ConnectionManager::~ConnectionManager()   rva=0x00102310 len=0xd2
12284:     // method: void ConnectionManager::Lock()   rva=0x0002dc20 len=0x20
12285:     // method: void ConnectionManager::Unlock()   rva=0x0003a860 len=0x20
12286:     // method: connection_service_state_t ConnectionManager::AttachConnection(const struct connection_config_t *)   rva=0x00101eb0 len=0x17b
12287:     // method: connection_service_state_t ConnectionManager::DetachConnection(int)   rva=0x00101db0 len=0xfa
12288:     // method: connection_service_state_t ConnectionManager::StartServiceW(int)   rva=0x00101ba0 len=0x1ff
12289:     // method: connection_service_state_t ConnectionManager::StopService(int)   rva=0x00102040 len=0x165
12290:     // method: connection_service_state_t PauseService(int)   rva=0x00000000 len=0x0
12291:     // method: void ConnectionManager::Connect()   rva=0x00101ad0 len=0xc8
12292:     // method: void ConnectionManager::KeepAlive()   rva=0x00101910 len=0x1ac
12293:     // method: int GetNumberOfServiceInfos()   rva=0x00000000 len=0x0
12294:     // method: struct connection_service_info_t * GetServiceInfos()   rva=0x00000000 len=0x0
12295:     // method: void ConnectionManager::InvalidateAllConnections()   rva=0x00101860 len=0x9f
12296:     // method: void ConnectionManager::DetachInvalidConnections()   rva=0x00102230 len=0xd0
12297:     // method: class IConnection * MakeConnectionObject(int)   rva=0x00000000 len=0x0
12298:     // method: class ConnectionManager & const operator=(const class ConnectionManager & const)   rva=0x00000000 len=0x0
12299:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
12300: };
=====[udts.txt L13685-13713]=====
13685: class IConnection {  // sizeof=88 (0x58)
13686:     connection_config_t ConnectionConfig;  // +0x0008 (size 0)
13687:     int32_t ReferenceCount;  // +0x004c (size 0)
13688:     int32_t Validity;  // +0x0050 (size 0)
13689:     connection_service_state_t ServiceState;  // +0x0054 (size 0)
13690:     // method: int StartServiceW()   rva=0x00000000 len=0x0
13691:     // method: int IConnection::StopService()   rva=0x00013180 len=0x8
13692:     // method: void IConnection::PauseConnection(int, class IConnection *)   rva=0x000033a0 len=0xf
13693:     // method: void IConnection::KeepAlive()   rva=0x00037460 len=0x6
13694:     // method: void IConnection::Connect(int)   rva=0x000518e0 len=0xa
13695:     // method: int IConnection::GetCurrentServiceCount()   rva=0x00013180 len=0x8
13696:     // method: int IConnection::GetMaxServiceCount()   rva=0x00013180 len=0x8
13697:     // method: void IConnection(const class IConnection & const)   rva=0x00000000 len=0x0
13698:     // method: void IConnection::IConnection()   rva=0x000033b0 len=0x5f
13699:     // method: void IConnection::~IConnection()   rva=0x00003410 len=0x15
13700:     // method: int IConnection::SetConfig(const struct connection_config_t *)   rva=0x0002dae0 len=0x40
13701:     // method: const struct connection_config_t & const IConnection::GetConfig()   rva=0x0000c360 len=0xf
13702:     // method: int IConnection::GetConnectionType()   rva=0x0002db20 len=0xe
13703:     // method: int GetConnectionAppData()   rva=0x00000000 len=0x0
13704:     // method: void IConnection::Retain()   rva=0x0002db30 len=0x12
13705:     // method: void IConnection::Release()   rva=0x0002db50 len=0x69
13706:     // method: void IConnection::SetValidity(int)   rva=0x0002dbc0 len=0x16
13707:     // method: int IConnection::GetValidity()   rva=0x0002dbe0 len=0xe
13708:     // method: void IConnection::SetServiceState(connection_service_state_t)   rva=0x0002dbf0 len=0x16
13709:     // method: connection_service_state_t IConnection::GetServiceState()   rva=0x0002dc10 len=0xe
13710:     // method: class IConnection & const operator=(const class IConnection & const)   rva=0x00000000 len=0x0
13711:     // method: void __local_vftable_ctor_closure()   rva=0x00000000 len=0x0
13712:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
13713: };
=====[udts.txt L11961-11972]=====
11961: class Timeout {  // sizeof=40 (0x28)
11962:     TimeoutManager* timeoutManager_;  // +0x0008 (size 0)
11963:     unsigned long timeoutTimeStamp_;  // +0x0010 (size 0)
11964:     Timeout* prevTimeout_;  // +0x0018 (size 0)
11965:     Timeout* nextTimeout_;  // +0x0020 (size 0)
11966:     // method: void Timeout(const class Timeout & const)   rva=0x00000000 len=0x0
11967:     // method: void Timeout::Timeout()   rva=0x00056560 len=0x3d
11968:     // method: void Timeout::~Timeout()   rva=0x000565d0 len=0xb
11969:     // method: class Timeout & const operator=(const class Timeout & const)   rva=0x00000000 len=0x0
11970:     // method: void __local_vftable_ctor_closure()   rva=0x00000000 len=0x0
11971:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
11972: };
=====[udts.txt L10356-10372]=====
10356: class TimeoutManager {  // sizeof=64 (0x40)
10357:     TimeoutManagerHandler* timeoutManagerHandler_;  // +0x0000 (size 0)
10358:     _RTL_CRITICAL_SECTION timeoutLock_;  // +0x0008 (size 0)
10359:     Timeout* frontTimeout_;  // +0x0030 (size 0)
10360:     Timeout* backTimeout_;  // +0x0038 (size 0)
10361:     // method: void TimeoutManager(class TimeoutManagerHandler *)   rva=0x00000000 len=0x0
10362:     // method: void ~TimeoutManager()   rva=0x00000000 len=0x0
10363:     // method: class TimeoutManager * TimeoutManager::Create(class TimeoutManagerHandler *)   rva=0x000565e0 len=0x68
10364:     // method: void TimeoutManager::Destroy()   rva=0x00056650 len=0x26
10365:     // method: int TimeoutManager::AttachTimeout(class Timeout *)   rva=0x00056680 len=0x8c
10366:     // method: int TimeoutManager::DetachTimeout(class Timeout *)   rva=0x00056710 len=0x90
10367:     // method: int TimeoutManager::UpdateTimeout(class Timeout *)   rva=0x000567a0 len=0xc7
10368:     // method: void TimeoutManager::CheckTimeout(unsigned long, unsigned long)   rva=0x00056870 len=0x88
10369:     // method: void PushBackTimeout(class Timeout *)   rva=0x00000000 len=0x0
10370:     // method: void EraseTimeout(class Timeout *)   rva=0x00000000 len=0x0
10371:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
10372: };
=====[udts.txt L10021-10026]=====
10021: class TimeoutManagerHandler {  // sizeof=8 (0x8)
10022:     // method: void TimeoutHandler(class TimeoutManager *, class Timeout *)   rva=0x00000000 len=0x0
10023:     // method: void TimeoutManagerHandler(const class TimeoutManagerHandler & const)   rva=0x00000000 len=0x0
10024:     // method: void TimeoutManagerHandler::TimeoutManagerHandler()   rva=0x00006870 len=0x1a
10025:     // method: class TimeoutManagerHandler & const operator=(const class TimeoutManagerHandler & const)   rva=0x00000000 len=0x0
10026: };
=====[udts.txt L8923-8938]=====
8923: class TimeoutManagerHandlerTemplate<Session> {  // sizeof=32 (0x20)
8924:     // base TimeoutManagerHandler @ +0x0000 (size 8)
8925:     // base ReferenceCount @ +0x0008 (size 16)
8926:     TimeoutManager* m_disconnectManager;  // +0x0018 (size 0)
8927:     // method: void TimeoutManagerHandlerTemplate<Session>(const class TimeoutManagerHandlerTemplate<Session> & const)   rva=0x00000000 len=0x0
8928:     // method: void TimeoutManagerHandlerTemplate<Session>::TimeoutManagerHandlerTemplate<Session>()   rva=0x0000eda0 len=0xa4
8929:     // method: void TimeoutManagerHandlerTemplate<Session>::~TimeoutManagerHandlerTemplate<Session>()   rva=0x0000ee50 len=0x4c
8930:     // method: void TimeoutManagerHandlerTemplate<Session>::TimeoutHandler(class TimeoutManager *, class Timeout *)   rva=0x0000eea0 len=0xba
8931:     // method: int TimeoutManagerHandlerTemplate<Session>::AttachTimeout(class Session *)   rva=0x0000ef60 len=0x57
8932:     // method: int TimeoutManagerHandlerTemplate<Session>::DetachTimeout(class Session *)   rva=0x00006810 len=0x57
8933:     // method: int TimeoutManagerHandlerTemplate<Session>::UpdateTimeout(class Session *)   rva=0x0000efc0 len=0x26
8934:     // method: void TimeoutManagerHandlerTemplate<Session>::CheckTimeout(unsigned long, unsigned long)   rva=0x0000eff0 len=0x2e
8935:     // method: class TimeoutManagerHandlerTemplate<Session> & const operator=(const class TimeoutManagerHandlerTemplate<Session> & const)   rva=0x00000000 len=0x0
8936:     // method: void __local_vftable_ctor_closure()   rva=0x00000000 len=0x0
8937:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
8938: };
=====[udts.txt L13889-13899]=====
13889: class ReferenceCount {  // sizeof=16 (0x10)
13890:     long m_refCount;  // +0x0008 (size 0)
13891:     // method: void ReferenceCount::Retain()   rva=0x000c9de0 len=0x12
13892:     // method: void ReferenceCount::Release()   rva=0x000c9d70 len=0x68
13893:     // method: void ReferenceCount(const class ReferenceCount & const)   rva=0x00000000 len=0x0
13894:     // method: void ReferenceCount::ReferenceCount()   rva=0x000c9d40 len=0x26
13895:     // method: void ReferenceCount::~ReferenceCount()   rva=0x000c9d20 len=0x15
13896:     // method: class ReferenceCount & const operator=(const class ReferenceCount & const)   rva=0x00000000 len=0x0
13897:     // method: void __local_vftable_ctor_closure()   rva=0x00000000 len=0x0
13898:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
13899: };
=====[udts.txt L4962-4971]=====
4962: class CriticalSection {  // sizeof=48 (0x30)
4963:     _RTL_CRITICAL_SECTION cs;  // +0x0000 (size 0)
4964:     uint32_t nLock;  // +0x0028 (size 0)
4965:     static uint32_t nLockGlobal;  // rva=0x00175518
4966:     // method: void CriticalSection::CriticalSection()   rva=0x00002d60 len=0x2a
4967:     // method: void CriticalSection::~CriticalSection()   rva=0x00002d90 len=0x19
4968:     // method: void CriticalSection::Enter()   rva=0x00002db0 len=0x2f
4969:     // method: void CriticalSection::Leave()   rva=0x00002de0 len=0x2f
4970:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
4971: };
=====[udts.txt L11069-11079]=====
11069: class CriticalSectionArray {  // sizeof=32 (0x20)
11070:     _RTL_CRITICAL_SECTION* cs;  // +0x0000 (size 0)
11071:     int32_t n;  // +0x0008 (size 0)
11072:     uint32_t* nLockArray;  // +0x0010 (size 0)
11073:     uint32_t nLock;  // +0x0018 (size 0)
11074:     // method: void CriticalSectionArray::CriticalSectionArray(int)   rva=0x00017e00 len=0xb8
11075:     // method: void CriticalSectionArray::~CriticalSectionArray()   rva=0x00017ec0 len=0x8b
11076:     // method: void CriticalSectionArray::Enter(int)   rva=0x00002e10 len=0x57
11077:     // method: void CriticalSectionArray::Leave(int)   rva=0x00002e70 len=0x81
11078:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
11079: };
=====[udts.txt L9471-9476]=====
9471: class SimpleLock {  // sizeof=8 (0x8)
9472:     _RTL_CRITICAL_SECTION* cs;  // +0x0000 (size 0)
9473:     // method: void SimpleLock::SimpleLock(struct _RTL_CRITICAL_SECTION *)   rva=0x0001ac20 len=0x30
9474:     // method: void SimpleLock::~SimpleLock()   rva=0x0001ac50 len=0x1c
9475:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
9476: };
=====[udts.txt L10743-10748]=====
10743: class ScopeLock {  // sizeof=8 (0x8)
10744:     CriticalSection* cs;  // +0x0000 (size 0)
10745:     // method: void ScopeLock::ScopeLock(class CriticalSection *)   rva=0x00002f00 len=0x2f
10746:     // method: void ScopeLock::~ScopeLock()   rva=0x00002f30 len=0x1b
10747:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
10748: };
=====[udts.txt L25898-25905]=====
25898: class ScopeCriticalSection {  // sizeof=8 (0x8)
25899:     _RTL_CRITICAL_SECTION& m_lock;  // +0x0000 (size 0)
25900:     // method: void ScopeCriticalSection(const class ScopeCriticalSection & const)   rva=0x00000000 len=0x0
25901:     // method: void ScopeCriticalSection(struct _RTL_CRITICAL_SECTION & const)   rva=0x00000000 len=0x0
25902:     // method: void ScopeCriticalSection::~ScopeCriticalSection()   rva=0x00060370 len=0xa
25903:     // method: class ScopeCriticalSection & const operator=(const class ScopeCriticalSection & const)   rva=0x00000000 len=0x0
25904:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
25905: };
=====[udts.txt L10374-10385]=====
10374: class AutoDestroyWrapper<TcpNode> {  // sizeof=16 (0x10)
10375:     // base AutoResourceManagement<TcpNode> @ +0x0000 (size 16)
10376:     // method: void AutoDestroyWrapper<TcpNode>(const class AutoDestroyWrapper<TcpNode> & const)   rva=0x00000000 len=0x0
10377:     // method: void AutoDestroyWrapper<TcpNode>::AutoDestroyWrapper<TcpNode>(class TcpNode *)   rva=0x000058b0 len=0x36
10378:     // method: void AutoDestroyWrapper<TcpNode>::~AutoDestroyWrapper<TcpNode>()   rva=0x000044e0 len=0x3b
10379:     // method: void AutoDestroyWrapper<TcpNode>::Reset(class TcpNode *)   rva=0x00004520 len=0x2b
10380:     // method: void AutoDestroyWrapper<TcpNode>::Destroy()   rva=0x00005500 len=0x35
10381:     // method: class AutoDestroyWrapper<TcpNode> & const operator=(const class AutoDestroyWrapper<TcpNode> & const)   rva=0x00000000 len=0x0
10382:     // method: void __dflt_ctor_closure()   rva=0x00000000 len=0x0
10383:     // method: void __local_vftable_ctor_closure()   rva=0x00000000 len=0x0
10384:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
10385: };
=====[udts.txt L11220-11231]=====
11220: class AutoDestroyWrapper<IoThreadPool> {  // sizeof=16 (0x10)
11221:     // base AutoResourceManagement<IoThreadPool> @ +0x0000 (size 16)
11222:     // method: void AutoDestroyWrapper<IoThreadPool>(const class AutoDestroyWrapper<IoThreadPool> & const)   rva=0x00000000 len=0x0
11223:     // method: void AutoDestroyWrapper<IoThreadPool>::AutoDestroyWrapper<IoThreadPool>(class IoThreadPool *)   rva=0x00019420 len=0x36
11224:     // method: void AutoDestroyWrapper<IoThreadPool>::~AutoDestroyWrapper<IoThreadPool>()   rva=0x00019460 len=0x3b
11225:     // method: void AutoDestroyWrapper<IoThreadPool>::Reset(class IoThreadPool *)   rva=0x000194a0 len=0x2b
11226:     // method: void AutoDestroyWrapper<IoThreadPool>::Destroy()   rva=0x00019890 len=0x35
11227:     // method: class AutoDestroyWrapper<IoThreadPool> & const operator=(const class AutoDestroyWrapper<IoThreadPool> & const)   rva=0x00000000 len=0x0
11228:     // method: void __dflt_ctor_closure()   rva=0x00000000 len=0x0
11229:     // method: void __local_vftable_ctor_closure()   rva=0x00000000 len=0x0
11230:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
11231: };
=====[udts.txt L11648-11659]=====
11648: class AutoDestroyWrapper<PacketPool> {  // sizeof=16 (0x10)
11649:     // base AutoResourceManagement<PacketPool> @ +0x0000 (size 16)
11650:     // method: void AutoDestroyWrapper<PacketPool>(const class AutoDestroyWrapper<PacketPool> & const)   rva=0x00000000 len=0x0
11651:     // method: void AutoDestroyWrapper<PacketPool>::AutoDestroyWrapper<PacketPool>(class PacketPool *)   rva=0x00004d10 len=0x36
11652:     // method: void AutoDestroyWrapper<PacketPool>::~AutoDestroyWrapper<PacketPool>()   rva=0x00003e00 len=0x31
11653:     // method: void AutoDestroyWrapper<PacketPool>::Reset(class PacketPool *)   rva=0x00003e40 len=0x2b
11654:     // method: void AutoDestroyWrapper<PacketPool>::Destroy()   rva=0x00004d50 len=0x35
11655:     // method: class AutoDestroyWrapper<PacketPool> & const operator=(const class AutoDestroyWrapper<PacketPool> & const)   rva=0x00000000 len=0x0
11656:     // method: void __dflt_ctor_closure()   rva=0x00000000 len=0x0
11657:     // method: void __local_vftable_ctor_closure()   rva=0x00000000 len=0x0
11658:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
11659: };
=====[udts.txt L11780-11791]=====
11780: class AutoDestroyWrapper<PacketParser> {  // sizeof=16 (0x10)
11781:     // base AutoResourceManagement<PacketParser> @ +0x0000 (size 16)
11782:     // method: void AutoDestroyWrapper<PacketParser>(const class AutoDestroyWrapper<PacketParser> & const)   rva=0x00000000 len=0x0
11783:     // method: void AutoDestroyWrapper<PacketParser>::AutoDestroyWrapper<PacketParser>(class PacketParser *)   rva=0x00004c90 len=0x36
11784:     // method: void AutoDestroyWrapper<PacketParser>::~AutoDestroyWrapper<PacketParser>()   rva=0x00003d70 len=0x31
11785:     // method: void AutoDestroyWrapper<PacketParser>::Reset(class PacketParser *)   rva=0x00003db0 len=0x2b
11786:     // method: void AutoDestroyWrapper<PacketParser>::Destroy()   rva=0x00004cd0 len=0x35
11787:     // method: class AutoDestroyWrapper<PacketParser> & const operator=(const class AutoDestroyWrapper<PacketParser> & const)   rva=0x00000000 len=0x0
11788:     // method: void __dflt_ctor_closure()   rva=0x00000000 len=0x0
11789:     // method: void __local_vftable_ctor_closure()   rva=0x00000000 len=0x0
11790:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
11791: };
=====[udts.txt L12858-12869]=====
12858: class AutoReleaseWrapper<Packet> {  // sizeof=16 (0x10)
12859:     // base AutoResourceManagement<Packet> @ +0x0000 (size 16)
12860:     // method: void AutoReleaseWrapper<Packet>(const class AutoReleaseWrapper<Packet> & const)   rva=0x00000000 len=0x0
12861:     // method: void AutoReleaseWrapper<Packet>::AutoReleaseWrapper<Packet>(class Packet *)   rva=0x00005620 len=0x36
12862:     // method: void AutoReleaseWrapper<Packet>::~AutoReleaseWrapper<Packet>()   rva=0x00005660 len=0x31
12863:     // method: void AutoReleaseWrapper<Packet>::Reset(class Packet *)   rva=0x000056a0 len=0x2b
12864:     // method: void AutoReleaseWrapper<Packet>::Release()   rva=0x00005990 len=0x35
12865:     // method: class AutoReleaseWrapper<Packet> & const operator=(const class AutoReleaseWrapper<Packet> & const)   rva=0x00000000 len=0x0
12866:     // method: void __dflt_ctor_closure()   rva=0x00000000 len=0x0
12867:     // method: void __local_vftable_ctor_closure()   rva=0x00000000 len=0x0
12868:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
12869: };
=====[udts.txt L5215-5228]=====
5215: class AutoResourceManagement<Packet> {  // sizeof=16 (0x10)
5216:     Packet* m_resource;  // +0x0008 (size 0)
5217:     // method: void AutoResourceManagement<Packet>(const class AutoResourceManagement<Packet> & const)   rva=0x00000000 len=0x0
5218:     // method: void AutoResourceManagement<Packet>::AutoResourceManagement<Packet>(class Packet *)   rva=0x000059d0 len=0x2d
5219:     // method: void AutoResourceManagement<Packet>::~AutoResourceManagement<Packet>()   rva=0x000056d0 len=0x15
5220:     // method: void Reset(class Packet *)   rva=0x00000000 len=0x0
5221:     // method: bool operator!()   rva=0x00000000 len=0x0
5222:     // method: bool operator bool()   rva=0x00000000 len=0x0
5223:     // method: class Packet & const operator*()   rva=0x00000000 len=0x0
5224:     // method: class Packet * operator->()   rva=0x00000000 len=0x0
5225:     // method: class Packet * Get()   rva=0x00000000 len=0x0
5226:     // method: class AutoResourceManagement<Packet> & const operator=(const class AutoResourceManagement<Packet> & const)   rva=0x00000000 len=0x0
5227:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
5228: };
=====[udts.txt L8827-8875]=====
8827: class Session {  // sizeof=720 (0x2d0)
8828:     // base SessionTemplate<Session> @ +0x0000 (size 80)
8829:     uint64_t gameServerID;  // +0x0050 (size 0)
8830:     ncUuid uuid;  // +0x0058 (size 0)
8831:     wchar_t[65] chatName;  // +0x0068 (size 0)
8832:     wchar_t[65] playncName;  // +0x00ea (size 0)
8833:     uint32_t gameID;  // +0x016c (size 0)
8834:     wchar_t[65] gameName;  // +0x0170 (size 0)
8835:     int32_t loginMsgIndex;  // +0x01f4 (size 0)
8836:     uint32_t race;  // +0x01f8 (size 0)
8837:     uint32_t chattingAvailable;  // +0x01fc (size 0)
8838:     uint16_t clientType;  // +0x0200 (size 0)
8839:     unsigned long createdTick;  // +0x0204 (size 0)
8840:     uint32_t loginSeq;  // +0x0208 (size 0)
8841:     bool logged;  // +0x020c (size 0)
8842:     uint16_t seed;  // +0x020e (size 0)
8843:     long penaltyCount;  // +0x0210 (size 0)
8844:     unsigned long countStartTick;  // +0x0214 (size 0)
8845:     long arrivedPacket;  // +0x0218 (size 0)
8846:     uint32_t lastChatTime;  // +0x021c (size 0)
8847:     uint32_t blockedTime;  // +0x0220 (size 0)
8848:     uint8_t availableCount;  // +0x0224 (size 0)
8849:     unsigned long channelLockIndex;  // +0x0228 (size 0)
8850:     static long channelLockIndexCriteria;  // rva=0x001763f0
8851:     static CriticalSection[256] channelLock;  // rva=0x0017e980
8852:     Array<unsigned int,unsigned int,1,0> channel;  // +0x0230 (size 0)
8853:     GuildChannelRequestContainer<GUILD_CHANNEL_CREATE_REQ> m_guildChannelCreateReq;  // +0x0240 (size 0)
8854:     GuildChannelRequestContainer<GUILD_CHANNEL_JOIN_REQ> m_guildChannelJoinReq;  // +0x0288 (size 0)
8855:     // method: void Session::~Session()   rva=0x00103c10 len=0x7d
8856:     // method: void Session::AddGuildChannelCreateReq(const wchar_t *, unsigned char, const wchar_t *, int, int, int, unsigned int)   rva=0x0002e7a0 len=0xd8
8857:     // method: bool Session::TakeGuildChannelCreateReq(const wchar_t *, class GUILD_CHANNEL_CREATE_REQ & const)   rva=0x00003470 len=0x35
8858:     // method: void Session::AddGuildChannelJoinReq(const wchar_t *, const wchar_t *, int, int)   rva=0x00027fc0 len=0xad
8859:     // method: bool Session::TakeGuildChannelJoinReq(const wchar_t *, class GUILD_CHANNEL_JOIN_REQ & const)   rva=0x000034b0 len=0x35
8860:     // method: void Session(const class Session & const)   rva=0x00000000 len=0x0
8861:     // method: void Session::Session(class TcpSession *, class PacketParser *)   rva=0x00103ca0 len=0x1f7
8862:     // method: void Session::Disconnect()   rva=0x00103f50 len=0x27
8863:     // method: void Session::Disconnect(int)   rva=0x00103ea0 len=0xa7
8864:     // method: void Session::IsLoggedIn()   rva=0x00028070 len=0x51
8865:     // method: void Session::IsValidTraffic()   rva=0x000280d0 len=0x82
8866:     // method: void IncrementPenalty()   rva=0x00000000 len=0x0
8867:     // method: class TcpSession * Session::GetHandle()   rva=0x00006f80 len=0x18
8868:     // method: int Session::GetChannelSize()   rva=0x00028160 len=0x79
8869:     // method: void Session::AddChannel(unsigned int)   rva=0x000281e0 len=0x74
8870:     // method: void Session::RemoveChannel(unsigned int)   rva=0x00028260 len=0x71
8871:     // method: void Session::GetChannels(class std::vector<unsigned int,std::allocator<unsigned int> > *)   rva=0x00006fa0 len=0xd2
8872:     // method: void Session::ClearChannels()   rva=0x00007080 len=0x69
8873:     // method: class Session & const operator=(const class Session & const)   rva=0x00000000 len=0x0
8874:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
8875: };
=====[udts.txt L11695-11704]=====
11695: class SessionWrapper {  // sizeof=8 (0x8)
11696:     Session* session;  // +0x0000 (size 0)
11697:     // method: void SessionWrapper::SetKey(class ncUuid)   rva=0x00002d50 len=0xb
11698:     // method: class ncUuid SessionWrapper::GetKey()   rva=0x000035c0 len=0x49
11699:     // method: bool SessionWrapper::IsSameKey(class ncUuid)   rva=0x00003610 len=0x2c
11700:     // method: void SetKey2(const wchar_t *)   rva=0x00000000 len=0x0
11701:     // method: const wchar_t * SessionWrapper::GetKey2()   rva=0x00013180 len=0x8
11702:     // method: bool SessionWrapper::IsSameKey2(const wchar_t *)   rva=0x00003640 len=0xd
11703:     // method: bool SessionWrapper::CanDelete()   rva=0x00003650 len=0x8
11704: };
=====[udts.txt L4830-4839]=====
4830: class ScopeSession {  // sizeof=8 (0x8)
4831:     Session* m_session;  // +0x0000 (size 0)
4832:     // method: void ScopeSession::ScopeSession()   rva=0x000034f0 len=0x17
4833:     // method: void ScopeSession::ScopeSession(class Session *)   rva=0x000070f0 len=0x44
4834:     // method: void ScopeSession::~ScopeSession()   rva=0x00003510 len=0x18
4835:     // method: class Session * ScopeSession::GetSession()   rva=0x00048780 len=0xe
4836:     // method: void ScopeSession::SetSession(class Session *)   rva=0x00003530 len=0x46
4837:     // method: void ScopeSession::Release()   rva=0x00003580 len=0x39
4838:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
4839: };
=====[udts.txt L11939-11959]=====
11939: class SessionMng {  // sizeof=112 (0x70)
11940:     Hash<SessionWrapper,ncUuid,1666727,12000,0,0,wchar_t const *> hash;  // +0x0000 (size 0)
11941:     static SessionMng* instance;  // rva=0x00175bb8
11942:     static uint32_t nLockSessionMng;  // rva=0x001763f4
11943:     long nSessionObject;  // +0x0068 (size 0)
11944:     // method: void SessionMng::SessionMng()   rva=0x00017f50 len=0x35
11945:     // method: void SessionMng::~SessionMng()   rva=0x00017f90 len=0x63
11946:     // method: class SessionMng * SessionMng::GetInstance()   rva=0x00003660 len=0x8
11947:     // method: bool SessionMng::FindFromUuid(const class ncUuid & const, class ScopeSession & const)   rva=0x00003670 len=0x94
11948:     // method: class Session * SessionMng::FindAndLock(const class ncUuid & const)   rva=0x00007140 len=0x96
11949:     // method: void SessionMng::Unlock(const class ncUuid & const)   rva=0x000071e0 len=0x46
11950:     // method: bool SessionMng::Add(class Session *)   rva=0x00103b10 len=0xf2
11951:     // method: bool SessionMng::Remove(class Session *)   rva=0x00103960 len=0x1a9
11952:     // method: int SessionMng::GetSize()   rva=0x00018000 len=0x18
11953:     // method: void SessionMng::IncreaseSessionObjectCount()   rva=0x0003a770 len=0x12
11954:     // method: void SessionMng::DecreaseSessionObjectCount()   rva=0x00048b40 len=0x12
11955:     // method: int SessionMng::GetSessionObjectCount()   rva=0x00045740 len=0xe
11956:     // method: unsigned int SessionMng::GetLockCount()   rva=0x00018020 len=0x7
11957:     // method: int SessionMng::GetHashLockCount()   rva=0x00018460 len=0x18
11958:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
11959: };
=====[udts.txt L10491-10514]=====
10491: class UserCache {  // sizeof=112 (0x70)
10492:     std::map<ncUuid,User *,std::less<ncUuid>,std::allocator<std::pair<ncUuid const ,User *> > > userMap;  // +0x0000 (size 0)
10493:     std::map<std::basic_string<wchar_t,std::char_traits<wchar_t>,std::allocator<wchar_t> >,ncUuid,std::less<std::basic_string<wchar_t,std::char_traits<wchar_t>,std::allocator<wchar_t> > >,std::allocator<std::pair<std::basic_string<wchar_t,std::char_traits<wchar_t>,std::allocator<wchar_t> > const ,ncUuid> > > userNameMap;  // +0x0020 (size 0)
10494:     CriticalSection cs;  // +0x0040 (size 0)
10495:     static UserCache* instance;  // rva=0x00176460
10496:     static uint32_t nLockUserCache;  // rva=0x00176414
10497:     // method: void UserCache(const class UserCache & const)   rva=0x00000000 len=0x0
10498:     // method: void UserCache::UserCache()   rva=0x00018480 len=0x61
10499:     // method: void UserCache::~UserCache()   rva=0x000184f0 len=0x87
10500:     // method: class UserCache * UserCache::GetInstance()   rva=0x00007480 len=0x8
10501:     // method: class User * UserCache::GetUser(class ncUuid)   rva=0x00007490 len=0x6b
10502:     // method: class ncUuid UserCache::GetUserId(const wchar_t *)   rva=0x00007500 len=0x116
10503:     // method: void UserCache::RemoveUser(class ncUuid)   rva=0x00007620 len=0x68
10504:     // method: void UserCache::RemoveUserId(const wchar_t *)   rva=0x00007690 len=0xcf
10505:     // method: class User * UserCache::AddAndLock(class ncUuid, const wchar_t *, bool *)   rva=0x00007760 len=0x31d
10506:     // method: class User * UserCache::FindAndLock(const wchar_t *)   rva=0x00007c80 len=0xc6
10507:     // method: class User * UserCache::FindAndLock(class ncUuid)   rva=0x00007a80 len=0x8f
10508:     // method: void UserCache::Remove(class ncUuid)   rva=0x00007b10 len=0x118
10509:     // method: void UserCache::Unlock(class ncUuid)   rva=0x00007c30 len=0x41
10510:     // method: int UserCache::GetSize()   rva=0x00018580 len=0x18
10511:     // method: unsigned int UserCache::GetLockCount()   rva=0x000185a0 len=0x7
10512:     // method: class UserCache & const operator=(const class UserCache & const)   rva=0x00000000 len=0x0
10513:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
10514: };
=====[udts.txt L12705-12747]=====
12705: class ChannelMng {  // sizeof=408 (0x198)
12706:     static uint32_t seq;  // rva=0x00175510
12707:     SuffixTree suffxTree;  // +0x0000 (size 0)
12708:     CriticalSection csSuffixTree;  // +0x0030 (size 0)
12709:     Hash<Channel,unsigned int,1666727,12000,0,1,wchar_t const *> hash;  // +0x0060 (size 0)
12710:     static ChannelMng* instance;  // rva=0x00175508
12711:     static uint32_t nLockChannelMng;  // rva=0x00175d3c
12712:     uint32_t channelCreated;  // +0x00c8 (size 0)
12713:     uint32_t channelDestroyed;  // +0x00cc (size 0)
12714:     uint32_t channelChatting;  // +0x00d0 (size 0)
12715:     bool channelBroadcast;  // +0x00d4 (size 0)
12716:     CriticalSection csBroadcast;  // +0x00d8 (size 0)
12717:     CriticalSection csChannelList;  // +0x0108 (size 0)
12718:     SuffixTree openChannelSuffixTree;  // +0x0138 (size 0)
12719:     CriticalSection csOpenChannelSuffixTree;  // +0x0168 (size 0)
12720:     // method: void ChannelMng::ChannelMng()   rva=0x00018100 len=0xe5
12721:     // method: void ChannelMng::~ChannelMng()   rva=0x000181f0 len=0xd7
12722:     // method: void ChannelMng::SetChannelBroadcast(bool)   rva=0x00037880 len=0x154
12723:     // method: bool ChannelMng::GetChannelBroadcast()   rva=0x0002e9b0 len=0x4e
12724:     // method: class Channel * ChannelMng::FindAndLock(const wchar_t *)   rva=0x00028630 len=0x45
12725:     // method: class Channel * ChannelMng::FindAndLock(unsigned int)   rva=0x00007f90 len=0x43
12726:     // method: class Channel * ChannelMng::AddAndLock(const wchar_t *, unsigned char, bool *)   rva=0x0002ea00 len=0xd3
12727:     // method: class Channel * ChannelMng::AddAndLock(unsigned int, const wchar_t *, bool *)   rva=0x000493e0 len=0xc6
12728:     // method: class Channel * ChannelMng::AddAndLock2(const wchar_t *, bool *)   rva=0x0002eae0 len=0xe6
12729:     // method: unsigned int ChannelMng::CreateChannelId()   rva=0x0002ebd0 len=0x19
12730:     // method: bool ChannelMng::Remove(unsigned int)   rva=0x00028680 len=0x10a
12731:     // method: void ChannelMng::Unlock(unsigned int)   rva=0x00007fe0 len=0x31
12732:     // method: void ChannelMng::GetOpenChannelList(class Array<unsigned int,unsigned int,1,0> & const)   rva=0x00102490 len=0x61
12733:     // method: bool ChannelMng::Search(const wchar_t *, class Array<unsigned int,unsigned int,1,0> & const)   rva=0x001023f0 len=0x92
12734:     // method: void ChannelMng::SetChannelPublic(unsigned int, const wchar_t *, int)   rva=0x001029a0 len=0x78
12735:     // method: class ChannelMng * ChannelMng::GetInstance()   rva=0x00008020 len=0x8
12736:     // method: int ChannelMng::GetSize()   rva=0x000182d0 len=0x1f
12737:     // method: void ChannelMng::IncrementChannelCreated()   rva=0x0002ebf0 len=0x14
12738:     // method: void ChannelMng::IncrementChannelDestroyed()   rva=0x00028790 len=0x14
12739:     // method: void ChannelMng::IncrementChatting()   rva=0x000287b0 len=0x14
12740:     // method: unsigned int ChannelMng::GetChannelCreated()   rva=0x0004f550 len=0x11
12741:     // method: unsigned int ChannelMng::GetChannelDestroyed()   rva=0x0004f570 len=0x11
12742:     // method: unsigned int ChannelMng::GetChannelChatting()   rva=0x0004f590 len=0x11
12743:     // method: unsigned int ChannelMng::GetLockCount()   rva=0x000182f0 len=0x7
12744:     // method: int ChannelMng::GetHashLockCount()   rva=0x00018300 len=0x1f
12745:     // method: int ChannelMng::GetHashLockCount2()   rva=0x00018320 len=0x1f
12746:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
12747: };
=====[udts.txt L11563-11582]=====
11563: class Directory {  // sizeof=104 (0x68)
11564:     Hash<DirEntry,ncUuid,4369061,12000,0,0,wchar_t const *> hash;  // +0x0000 (size 0)
11565:     static Directory* instance;  // rva=0x00175828
11566:     static uint32_t nLockDirectory;  // rva=0x0017618c
11567:     // method: void Directory::Directory()   rva=0x000183e0 len=0x35
11568:     // method: void Directory::~Directory()   rva=0x00018420 len=0x23
11569:     // method: class Directory * Directory::GetInstance()   rva=0x00007240 len=0x8
11570:     // method: int Directory::GetSize()   rva=0x00018000 len=0x18
11571:     // method: bool HasOnline(class ncUuid)   rva=0x00000000 len=0x0
11572:     // method: DirOnline GetOnline(class ncUuid)   rva=0x00000000 len=0x0
11573:     // method: bool Directory::SetOnline(class ncUuid, DirOnline)   rva=0x00104030 len=0xfe
11574:     // method: void Directory::RemoveEntry(class ncUuid)   rva=0x00103f80 len=0x9f
11575:     // method: unsigned int Directory::GetLockCount()   rva=0x00018450 len=0x7
11576:     // method: int Directory::GetHashLockCount()   rva=0x00018460 len=0x18
11577:     // method: class DirEntry * Directory::AddAndLock(class ncUuid, bool *)   rva=0x000301a0 len=0x60
11578:     // method: class DirEntry * Directory::FindAndLock(class ncUuid)   rva=0x00030200 len=0x56
11579:     // method: void Directory::Remove(class ncUuid)   rva=0x00030260 len=0x3a
11580:     // method: void Directory::Unlock(class ncUuid)   rva=0x000302a0 len=0x44
11581:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
11582: };
=====[udts.txt L13147-13162]=====
13147: class LoginReqSessionMng {  // sizeof=104 (0x68)
13148:     Hash<SessionWrapper,ncUuid,1666727,12000,0,0,wchar_t const *> hash;  // +0x0000 (size 0)
13149:     static LoginReqSessionMng* instance;  // rva=0x00175bb0
13150:     static uint32_t nLockLoginReq;  // rva=0x001763f8
13151:     // method: void LoginReqSessionMng::LoginReqSessionMng()   rva=0x00018030 len=0x29
13152:     // method: void LoginReqSessionMng::~LoginReqSessionMng()   rva=0x00018060 len=0x23
13153:     // method: class Session * LoginReqSessionMng::FindAndLock(class ncUuid)   rva=0x00003710 len=0x6f
13154:     // method: bool LoginReqSessionMng::AddAndLock(class ncUuid, class Session *, bool *)   rva=0x000282e0 len=0xa2
13155:     // method: bool LoginReqSessionMng::Remove(class ncUuid, int)   rva=0x00003780 len=0x4d
13156:     // method: void LoginReqSessionMng::Unlock(class ncUuid)   rva=0x000037d0 len=0x44
13157:     // method: class LoginReqSessionMng * LoginReqSessionMng::GetInstance()   rva=0x00003820 len=0x8
13158:     // method: int GetSize()   rva=0x00000000 len=0x0
13159:     // method: unsigned int LoginReqSessionMng::GetLockCount()   rva=0x00018090 len=0x7
13160:     // method: int LoginReqSessionMng::GetHashLockCount()   rva=0x00018460 len=0x18
13161:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
13162: };
=====[udts.txt L9857-9904]=====
9857: class Hash<SessionWrapper,ncUuid,1666727,12000,0,0,wchar_t const *> {  // sizeof=104 (0x68)
9858:     void** bucket;  // +0x0000 (size 0)
9859:     CriticalSectionArray* csBucket;  // +0x0008 (size 0)
9860:     void** bucket2;  // +0x0010 (size 0)
9861:     CriticalSectionArray* csBucket2;  // +0x0018 (size 0)
9862:     void*[2] lru;  // +0x0020 (size 0)
9863:     CriticalSection csLru;  // +0x0030 (size 0)
9864:     long size;  // +0x0060 (size 0)
9865:     // method: void Hash<SessionWrapper,ncUuid,1666727,12000,0,0,wchar_t const *>()   rva=0x00000000 len=0x0
9866:     // method: void ~Hash<SessionWrapper,ncUuid,1666727,12000,0,0,wchar_t const *>()   rva=0x00000000 len=0x0
9867:     // method: void * FindPrev(class ncUuid, int)   rva=0x00000000 len=0x0
9868:     // method: void * FindPrev2(const wchar_t *, int)   rva=0x00000000 len=0x0
9869:     // method: bool Remove(class ncUuid)   rva=0x00000000 len=0x0
9870:     // method: void * Find(class ncUuid, int)   rva=0x00000000 len=0x0
9871:     // method: class SessionWrapper * FindAndLock(class ncUuid)   rva=0x00000000 len=0x0
9872:     // method: bool FindAndLockPair(class ncUuid, class ncUuid, class SessionWrapper * *, class SessionWrapper * *)   rva=0x00000000 len=0x0
9873:     // method: class SessionWrapper * FindAndLock2(const wchar_t *)   rva=0x00000000 len=0x0
9874:     // method: void * Add(class ncUuid, int, bool *)   rva=0x00000000 len=0x0
9875:     // method: class SessionWrapper * AddAndLock(class ncUuid, const wchar_t *, bool *)   rva=0x00000000 len=0x0
9876:     // method: class SessionWrapper * AddAndLock(class ncUuid, bool *)   rva=0x00000000 len=0x0
9877:     // method: bool AddAndLockPair(class ncUuid, class ncUuid, class SessionWrapper * *, class SessionWrapper * *, bool *, bool *)   rva=0x00000000 len=0x0
9878:     // method: class SessionWrapper * AddAndLock2(const wchar_t *,  *, bool *)   rva=0x00000000 len=0x0
9879:     // method: void LockBucket(int)   rva=0x00000000 len=0x0
9880:     // method: void LockBucketPair(int, int)   rva=0x00000000 len=0x0
9881:     // method: void UnlockBucket(int)   rva=0x00000000 len=0x0
9882:     // method: void LockBucket2(int)   rva=0x00000000 len=0x0
9883:     // method: void UnlockBucket2(int)   rva=0x00000000 len=0x0
9884:     // method: void Unlock(class ncUuid)   rva=0x00000000 len=0x0
9885:     // method: int GetSize()   rva=0x00000000 len=0x0
9886:     // method: int GetBucketCount()   rva=0x00000000 len=0x0
9887:     // method: int GetLockCount()   rva=0x00000000 len=0x0
9888:     // method: int GetLockCountof2ndkey()   rva=0x00000000 len=0x0
9889:     // method: void * GetBucketHead(int)   rva=0x00000000 len=0x0
9890:     // method: void * GetBucketHead2(int)   rva=0x00000000 len=0x0
9891:     // method: void * GetLruHead()   rva=0x00000000 len=0x0
9892:     // method: void DeleteLru(void *)   rva=0x00000000 len=0x0
9893:     // method: void AddLru(void *)   rva=0x00000000 len=0x0
9894:     // method: void Hit(void *)   rva=0x00000000 len=0x0
9895:     // method: void Reclaim()   rva=0x00000000 len=0x0
9896:     // method: void * New()   rva=0x00000000 len=0x0
9897:     // method: void Delete(void *)   rva=0x00000000 len=0x0
9898:     // method: void * & const Next(void *)   rva=0x00000000 len=0x0
9899:     // method: void * & const Next2(void *)   rva=0x00000000 len=0x0
9900:     // method: void * & const NextLru(void *)   rva=0x00000000 len=0x0
9901:     // method: void * & const PrevLru(void *)   rva=0x00000000 len=0x0
9902:     // method: class SessionWrapper * Data(void *)   rva=0x00000000 len=0x0
9903:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
9904: };
=====[udts.txt L11114-11161]=====
11114: class Hash<Channel,unsigned int,1666727,12000,0,1,wchar_t const *> {  // sizeof=104 (0x68)
11115:     void** bucket;  // +0x0000 (size 0)
11116:     CriticalSectionArray* csBucket;  // +0x0008 (size 0)
11117:     void** bucket2;  // +0x0010 (size 0)
11118:     CriticalSectionArray* csBucket2;  // +0x0018 (size 0)
11119:     void*[2] lru;  // +0x0020 (size 0)
11120:     CriticalSection csLru;  // +0x0030 (size 0)
11121:     long size;  // +0x0060 (size 0)
11122:     // method: void Hash<Channel,unsigned int,1666727,12000,0,1,wchar_t const *>()   rva=0x00000000 len=0x0
11123:     // method: void ~Hash<Channel,unsigned int,1666727,12000,0,1,wchar_t const *>()   rva=0x00000000 len=0x0
11124:     // method: void * FindPrev(unsigned int, int)   rva=0x00000000 len=0x0
11125:     // method: void * FindPrev2(const wchar_t *, int)   rva=0x00000000 len=0x0
11126:     // method: bool Remove(unsigned int)   rva=0x00000000 len=0x0
11127:     // method: void * Find(unsigned int, int)   rva=0x00000000 len=0x0
11128:     // method: class Channel * FindAndLock(unsigned int)   rva=0x00000000 len=0x0
11129:     // method: bool FindAndLockPair(unsigned int, unsigned int, class Channel * *, class Channel * *)   rva=0x00000000 len=0x0
11130:     // method: class Channel * FindAndLock2(const wchar_t *)   rva=0x00000000 len=0x0
11131:     // method: void * Add(unsigned int, int, bool *)   rva=0x00000000 len=0x0
11132:     // method: class Channel * AddAndLock(unsigned int, const wchar_t *, bool *)   rva=0x00000000 len=0x0
11133:     // method: class Channel * AddAndLock(unsigned int, bool *)   rva=0x00000000 len=0x0
11134:     // method: bool AddAndLockPair(unsigned int, unsigned int, class Channel * *, class Channel * *, bool *, bool *)   rva=0x00000000 len=0x0
11135:     // method: class Channel * AddAndLock2(const wchar_t *,  *, bool *)   rva=0x00000000 len=0x0
11136:     // method: void LockBucket(int)   rva=0x00000000 len=0x0
11137:     // method: void LockBucketPair(int, int)   rva=0x00000000 len=0x0
11138:     // method: void UnlockBucket(int)   rva=0x00000000 len=0x0
11139:     // method: void LockBucket2(int)   rva=0x00000000 len=0x0
11140:     // method: void UnlockBucket2(int)   rva=0x00000000 len=0x0
11141:     // method: void Unlock(unsigned int)   rva=0x00000000 len=0x0
11142:     // method: int GetSize()   rva=0x00000000 len=0x0
11143:     // method: int GetBucketCount()   rva=0x00000000 len=0x0
11144:     // method: int GetLockCount()   rva=0x00000000 len=0x0
11145:     // method: int GetLockCountof2ndkey()   rva=0x00000000 len=0x0
11146:     // method: void * GetBucketHead(int)   rva=0x00000000 len=0x0
11147:     // method: void * GetBucketHead2(int)   rva=0x00000000 len=0x0
11148:     // method: void * GetLruHead()   rva=0x00000000 len=0x0
11149:     // method: void DeleteLru(void *)   rva=0x00000000 len=0x0
11150:     // method: void AddLru(void *)   rva=0x00000000 len=0x0
11151:     // method: void Hit(void *)   rva=0x00000000 len=0x0
11152:     // method: void Reclaim()   rva=0x00000000 len=0x0
11153:     // method: void * New()   rva=0x00000000 len=0x0
11154:     // method: void Delete(void *)   rva=0x00000000 len=0x0
11155:     // method: void * & const Next(void *)   rva=0x00000000 len=0x0
11156:     // method: void * & const Next2(void *)   rva=0x00000000 len=0x0
11157:     // method: void * & const NextLru(void *)   rva=0x00000000 len=0x0
11158:     // method: void * & const PrevLru(void *)   rva=0x00000000 len=0x0
11159:     // method: class Channel * Data(void *)   rva=0x00000000 len=0x0
11160:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
11161: };
=====[udts.txt L13745-13792]=====
13745: class Hash<DirEntry,ncUuid,4369061,12000,0,0,wchar_t const *> {  // sizeof=104 (0x68)
13746:     void** bucket;  // +0x0000 (size 0)
13747:     CriticalSectionArray* csBucket;  // +0x0008 (size 0)
13748:     void** bucket2;  // +0x0010 (size 0)
13749:     CriticalSectionArray* csBucket2;  // +0x0018 (size 0)
13750:     void*[2] lru;  // +0x0020 (size 0)
13751:     CriticalSection csLru;  // +0x0030 (size 0)
13752:     long size;  // +0x0060 (size 0)
13753:     // method: void Hash<DirEntry,ncUuid,4369061,12000,0,0,wchar_t const *>()   rva=0x00000000 len=0x0
13754:     // method: void ~Hash<DirEntry,ncUuid,4369061,12000,0,0,wchar_t const *>()   rva=0x00000000 len=0x0
13755:     // method: void * FindPrev(class ncUuid, int)   rva=0x00000000 len=0x0
13756:     // method: void * FindPrev2(const wchar_t *, int)   rva=0x00000000 len=0x0
13757:     // method: bool Remove(class ncUuid)   rva=0x00000000 len=0x0
13758:     // method: void * Find(class ncUuid, int)   rva=0x00000000 len=0x0
13759:     // method: class DirEntry * FindAndLock(class ncUuid)   rva=0x00000000 len=0x0
13760:     // method: bool FindAndLockPair(class ncUuid, class ncUuid, class DirEntry * *, class DirEntry * *)   rva=0x00000000 len=0x0
13761:     // method: class DirEntry * FindAndLock2(const wchar_t *)   rva=0x00000000 len=0x0
13762:     // method: void * Add(class ncUuid, int, bool *)   rva=0x00000000 len=0x0
13763:     // method: class DirEntry * AddAndLock(class ncUuid, const wchar_t *, bool *)   rva=0x00000000 len=0x0
13764:     // method: class DirEntry * AddAndLock(class ncUuid, bool *)   rva=0x00000000 len=0x0
13765:     // method: bool AddAndLockPair(class ncUuid, class ncUuid, class DirEntry * *, class DirEntry * *, bool *, bool *)   rva=0x00000000 len=0x0
13766:     // method: class DirEntry * AddAndLock2(const wchar_t *,  *, bool *)   rva=0x00000000 len=0x0
13767:     // method: void LockBucket(int)   rva=0x00000000 len=0x0
13768:     // method: void LockBucketPair(int, int)   rva=0x00000000 len=0x0
13769:     // method: void UnlockBucket(int)   rva=0x00000000 len=0x0
13770:     // method: void LockBucket2(int)   rva=0x00000000 len=0x0
13771:     // method: void UnlockBucket2(int)   rva=0x00000000 len=0x0
13772:     // method: void Unlock(class ncUuid)   rva=0x00000000 len=0x0
13773:     // method: int GetSize()   rva=0x00000000 len=0x0
13774:     // method: int GetBucketCount()   rva=0x00000000 len=0x0
13775:     // method: int GetLockCount()   rva=0x00000000 len=0x0
13776:     // method: int GetLockCountof2ndkey()   rva=0x00000000 len=0x0
13777:     // method: void * GetBucketHead(int)   rva=0x00000000 len=0x0
13778:     // method: void * GetBucketHead2(int)   rva=0x00000000 len=0x0
13779:     // method: void * GetLruHead()   rva=0x00000000 len=0x0
13780:     // method: void DeleteLru(void *)   rva=0x00000000 len=0x0
13781:     // method: void AddLru(void *)   rva=0x00000000 len=0x0
13782:     // method: void Hit(void *)   rva=0x00000000 len=0x0
13783:     // method: void Reclaim()   rva=0x00000000 len=0x0
13784:     // method: void * New()   rva=0x00000000 len=0x0
13785:     // method: void Delete(void *)   rva=0x00000000 len=0x0
13786:     // method: void * & const Next(void *)   rva=0x00000000 len=0x0
13787:     // method: void * & const Next2(void *)   rva=0x00000000 len=0x0
13788:     // method: void * & const NextLru(void *)   rva=0x00000000 len=0x0
13789:     // method: void * & const PrevLru(void *)   rva=0x00000000 len=0x0
13790:     // method: class DirEntry * Data(void *)   rva=0x00000000 len=0x0
13791:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
13792: };
=====[udts.txt L15734-15781]=====
15734: class Hash<Room,unsigned int,1666727,12000,0,1,unsigned int> {  // sizeof=104 (0x68)
15735:     void** bucket;  // +0x0000 (size 0)
15736:     CriticalSectionArray* csBucket;  // +0x0008 (size 0)
15737:     void** bucket2;  // +0x0010 (size 0)
15738:     CriticalSectionArray* csBucket2;  // +0x0018 (size 0)
15739:     void*[2] lru;  // +0x0020 (size 0)
15740:     CriticalSection csLru;  // +0x0030 (size 0)
15741:     long size;  // +0x0060 (size 0)
15742:     // method: void Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>()   rva=0x0003aea0 len=0x1a7
15743:     // method: void Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::~Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>()   rva=0x0003b050 len=0x1f6
15744:     // method: void * Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::FindPrev(unsigned int, int)   rva=0x0000b330 len=0x92
15745:     // method: void * Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::FindPrev2(unsigned int, int)   rva=0x0003d530 len=0x92
15746:     // method: bool Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::Remove(unsigned int)   rva=0x0003b250 len=0x23e
15747:     // method: void * Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::Find(unsigned int, int)   rva=0x0000b3d0 len=0x6c
15748:     // method: class Room * Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::FindAndLock(unsigned int)   rva=0x0003b490 len=0xdf
15749:     // method: bool FindAndLockPair(unsigned int, unsigned int, class Room * *, class Room * *)   rva=0x00000000 len=0x0
15750:     // method: class Room * Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::FindAndLock2(unsigned int)   rva=0x0003b570 len=0x161
15751:     // method: void * Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::Add(unsigned int, int, bool *)   rva=0x0003d5d0 len=0x137
15752:     // method: class Room * Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::AddAndLock(unsigned int, unsigned int, bool *)   rva=0x0003b6e0 len=0x61f
15753:     // method: class Room * AddAndLock(unsigned int, bool *)   rva=0x00000000 len=0x0
15754:     // method: bool AddAndLockPair(unsigned int, unsigned int, class Room * *, class Room * *, bool *, bool *)   rva=0x00000000 len=0x0
15755:     // method: class Room * AddAndLock2(unsigned int,  *, bool *)   rva=0x00000000 len=0x0
15756:     // method: void Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::LockBucket(int)   rva=0x00005120 len=0x30
15757:     // method: void LockBucketPair(int, int)   rva=0x00000000 len=0x0
15758:     // method: void Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::UnlockBucket(int)   rva=0x0003d710 len=0x40
15759:     // method: void Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::LockBucket2(int)   rva=0x0003d750 len=0x38
15760:     // method: void Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::UnlockBucket2(int)   rva=0x0003d790 len=0x38
15761:     // method: void Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::Unlock(unsigned int)   rva=0x0003bd00 len=0x38
15762:     // method: int Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::GetSize()   rva=0x00010630 len=0xe
15763:     // method: int GetBucketCount()   rva=0x00000000 len=0x0
15764:     // method: int GetLockCount()   rva=0x00000000 len=0x0
15765:     // method: int GetLockCountof2ndkey()   rva=0x00000000 len=0x0
15766:     // method: void * Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::GetBucketHead(int)   rva=0x0000b480 len=0x1b
15767:     // method: void * Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::GetBucketHead2(int)   rva=0x00005890 len=0x1d
15768:     // method: void * Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::GetLruHead()   rva=0x0000b4a0 len=0x2f
15769:     // method: void Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::DeleteLru(void *)   rva=0x0000b4d0 len=0xb7
15770:     // method: void Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::AddLru(void *)   rva=0x0002fab0 len=0xd0
15771:     // method: void Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::Hit(void *)   rva=0x0000c200 len=0x146
15772:     // method: void Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::Reclaim()   rva=0x0003d7d0 len=0x20c
15773:     // method: void * Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::New()   rva=0x0003eee0 len=0x151
15774:     // method: void Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::Delete(void *)   rva=0x0003d9e0 len=0x130
15775:     // method: void * & const Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::Next(void *)   rva=0x00019740 len=0x10
15776:     // method: void * & const Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::Next2(void *)   rva=0x0003db10 len=0x14
15777:     // method: void * & const Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::NextLru(void *)   rva=0x0000b8d0 len=0x29
15778:     // method: void * & const Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::PrevLru(void *)   rva=0x0003db30 len=0x29
15779:     // method: class Room * Hash<Room,unsigned int,1666727,12000,0,1,unsigned int>::Data(void *)   rva=0x0000b900 len=0x4f
15780:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
15781: };
=====[udts.txt L10133-10136]=====
10133: class HashNode<SessionWrapper> {  // sizeof=16 (0x10)
10134:     void* next;  // +0x0000 (size 0)
10135:     SessionWrapper data;  // +0x0008 (size 0)
10136: };
=====[udts.txt L10722-10726]=====
10722: class HashNodeS<SessionWrapper> {  // sizeof=24 (0x18)
10723:     void* next;  // +0x0000 (size 0)
10724:     void* next2;  // +0x0008 (size 0)
10725:     SessionWrapper data;  // +0x0010 (size 0)
10726: };
=====[udts.txt L12620-12625]=====
12620: class HashNodeL<SessionWrapper> {  // sizeof=32 (0x20)
12621:     void* next;  // +0x0000 (size 0)
12622:     void* nextLru;  // +0x0008 (size 0)
12623:     void* prevLru;  // +0x0010 (size 0)
12624:     SessionWrapper data;  // +0x0018 (size 0)
12625: };
=====[udts.txt L8998-9004]=====
8998: class HashNodeLS<SessionWrapper> {  // sizeof=40 (0x28)
8999:     void* next;  // +0x0000 (size 0)
9000:     void* next2;  // +0x0008 (size 0)
9001:     void* nextLru;  // +0x0010 (size 0)
9002:     void* prevLru;  // +0x0018 (size 0)
9003:     SessionWrapper data;  // +0x0020 (size 0)
9004: };
=====[udts.txt L15679-15687]=====
15679: class HashNode<Room> {  // sizeof=72 (0x48)
15680:     void* next;  // +0x0000 (size 0)
15681:     Room data;  // +0x0008 (size 0)
15682:     // method: void HashNode<Room>(const class HashNode<Room> & const)   rva=0x00000000 len=0x0
15683:     // method: void HashNode<Room>::HashNode<Room>()   rva=0x000400a0 len=0x24
15684:     // method: void HashNode<Room>::~HashNode<Room>()   rva=0x0003ebe0 len=0x1f
15685:     // method: class HashNode<Room> & const operator=(const class HashNode<Room> & const)   rva=0x00000000 len=0x0
15686:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
15687: };
=====[udts.txt L15689-15698]=====
15689: class HashNodeS<Room> {  // sizeof=80 (0x50)
15690:     void* next;  // +0x0000 (size 0)
15691:     void* next2;  // +0x0008 (size 0)
15692:     Room data;  // +0x0010 (size 0)
15693:     // method: void HashNodeS<Room>(const class HashNodeS<Room> & const)   rva=0x00000000 len=0x0
15694:     // method: void HashNodeS<Room>::HashNodeS<Room>()   rva=0x00040070 len=0x24
15695:     // method: void HashNodeS<Room>::~HashNodeS<Room>()   rva=0x0003ebc0 len=0x1f
15696:     // method: class HashNodeS<Room> & const operator=(const class HashNodeS<Room> & const)   rva=0x00000000 len=0x0
15697:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
15698: };
=====[udts.txt L15667-15677]=====
15667: class HashNodeL<Room> {  // sizeof=88 (0x58)
15668:     void* next;  // +0x0000 (size 0)
15669:     void* nextLru;  // +0x0008 (size 0)
15670:     void* prevLru;  // +0x0010 (size 0)
15671:     Room data;  // +0x0018 (size 0)
15672:     // method: void HashNodeL<Room>(const class HashNodeL<Room> & const)   rva=0x00000000 len=0x0
15673:     // method: void HashNodeL<Room>::HashNodeL<Room>()   rva=0x00040040 len=0x24
15674:     // method: void HashNodeL<Room>::~HashNodeL<Room>()   rva=0x0003eba0 len=0x1f
15675:     // method: class HashNodeL<Room> & const operator=(const class HashNodeL<Room> & const)   rva=0x00000000 len=0x0
15676:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
15677: };
=====[udts.txt L15700-15711]=====
15700: class HashNodeLS<Room> {  // sizeof=96 (0x60)
15701:     void* next;  // +0x0000 (size 0)
15702:     void* next2;  // +0x0008 (size 0)
15703:     void* nextLru;  // +0x0010 (size 0)
15704:     void* prevLru;  // +0x0018 (size 0)
15705:     Room data;  // +0x0020 (size 0)
15706:     // method: void HashNodeLS<Room>(const class HashNodeLS<Room> & const)   rva=0x00000000 len=0x0
15707:     // method: void HashNodeLS<Room>::HashNodeLS<Room>()   rva=0x00040010 len=0x24
15708:     // method: void HashNodeLS<Room>::~HashNodeLS<Room>()   rva=0x0003eb80 len=0x1f
15709:     // method: class HashNodeLS<Room> & const operator=(const class HashNodeLS<Room> & const)   rva=0x00000000 len=0x0
15710:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
15711: };
=====[udts.txt L13867-13873]=====
13867: class HashNode<Channel> {  // sizeof=304 (0x130)
13868:     void* next;  // +0x0000 (size 0)
13869:     Channel data;  // +0x0008 (size 0)
13870:     // method: void HashNode<Channel>::HashNode<Channel>()   rva=0x0002fd50 len=0x24
13871:     // method: void HashNode<Channel>::~HashNode<Channel>()   rva=0x0000bb60 len=0x1f
13872:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
13873: };
=====[udts.txt L13281-13288]=====
13281: class HashNodeS<Channel> {  // sizeof=312 (0x138)
13282:     void* next;  // +0x0000 (size 0)
13283:     void* next2;  // +0x0008 (size 0)
13284:     Channel data;  // +0x0010 (size 0)
13285:     // method: void HashNodeS<Channel>::HashNodeS<Channel>()   rva=0x0002fd20 len=0x24
13286:     // method: void HashNodeS<Channel>::~HashNodeS<Channel>()   rva=0x0000bb40 len=0x1f
13287:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
13288: };
=====[udts.txt L9654-9662]=====
9654: class HashNodeL<Channel> {  // sizeof=320 (0x140)
9655:     void* next;  // +0x0000 (size 0)
9656:     void* nextLru;  // +0x0008 (size 0)
9657:     void* prevLru;  // +0x0010 (size 0)
9658:     Channel data;  // +0x0018 (size 0)
9659:     // method: void HashNodeL<Channel>::HashNodeL<Channel>()   rva=0x0002fcf0 len=0x24
9660:     // method: void HashNodeL<Channel>::~HashNodeL<Channel>()   rva=0x0000bb20 len=0x1f
9661:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
9662: };
=====[udts.txt L11027-11036]=====
11027: class HashNodeLS<Channel> {  // sizeof=328 (0x148)
11028:     void* next;  // +0x0000 (size 0)
11029:     void* next2;  // +0x0008 (size 0)
11030:     void* nextLru;  // +0x0010 (size 0)
11031:     void* prevLru;  // +0x0018 (size 0)
11032:     Channel data;  // +0x0020 (size 0)
11033:     // method: void HashNodeLS<Channel>::HashNodeLS<Channel>()   rva=0x0002fcc0 len=0x24
11034:     // method: void HashNodeLS<Channel>::~HashNodeLS<Channel>()   rva=0x0000bb00 len=0x1f
11035:     // method: void * __vecDelDtor(unsigned int)   rva=0x00000000 len=0x0
11036: };
=====[udts.txt L9523-9527]=====
9523: class HashNode<DirEntry> {  // sizeof=32 (0x20)
9524:     void* next;  // +0x0000 (size 0)
9525:     DirEntry data;  // +0x0008 (size 0)
9526:     // method: void HashNode<DirEntry>::HashNode<DirEntry>()   rva=0x000312f0 len=0x24
9527: };
=====[udts.txt L11295-11300]=====
11295: class HashNodeS<DirEntry> {  // sizeof=40 (0x28)
11296:     void* next;  // +0x0000 (size 0)
11297:     void* next2;  // +0x0008 (size 0)
11298:     DirEntry data;  // +0x0010 (size 0)
11299:     // method: void HashNodeS<DirEntry>::HashNodeS<DirEntry>()   rva=0x000312c0 len=0x24
11300: };
=====[udts.txt L12440-12446]=====
12440: class HashNodeL<DirEntry> {  // sizeof=48 (0x30)
12441:     void* next;  // +0x0000 (size 0)
12442:     void* nextLru;  // +0x0008 (size 0)
12443:     void* prevLru;  // +0x0010 (size 0)
12444:     DirEntry data;  // +0x0018 (size 0)
12445:     // method: void HashNodeL<DirEntry>::HashNodeL<DirEntry>()   rva=0x00031290 len=0x24
12446: };
=====[udts.txt L10575-10582]=====
10575: class HashNodeLS<DirEntry> {  // sizeof=56 (0x38)
10576:     void* next;  // +0x0000 (size 0)
10577:     void* next2;  // +0x0008 (size 0)
10578:     void* nextLru;  // +0x0010 (size 0)
10579:     void* prevLru;  // +0x0018 (size 0)
10580:     DirEntry data;  // +0x0020 (size 0)
10581:     // method: void HashNodeLS<DirEntry>::HashNodeLS<DirEntry>()   rva=0x00031260 len=0x24
10582: };
=====[udts.txt L25153-25164]=====
25153: struct node_config {  // sizeof=128 (0x80)
25154:     char[64] srcIp;  // +0x0000 (size 0)
25155:     uint16_t srcPort;  // +0x0040 (size 0)
25156:     int32_t receiveBufferSize;  // +0x0044 (size 0)
25157:     int32_t sendBufferSize;  // +0x0048 (size 0)
25158:     void(...)* connectSessionHandler;  // +0x0050 (size 0)
25159:     void(...)* disconnectSessionHandler;  // +0x0058 (size 0)
25160:     void(...)* receiveDataHandler;  // +0x0060 (size 0)
25161:     void(...)* sendDataHandler;  // +0x0068 (size 0)
25162:     void(...)* destroySessionHandler;  // +0x0070 (size 0)
25163:     void(...)* destroyNodeHandler;  // +0x0078 (size 0)
25164: };
=====[udts.txt L25143-25146]=====
25143: struct io_thread_pool_config {  // sizeof=8 (0x8)
25144:     int32_t concurrentThreadCount;  // +0x0000 (size 0)
25145:     int32_t workerThreadCount;  // +0x0004 (size 0)
25146: };
=====[udts.txt L25182-25194]=====
25182: struct node {  // sizeof=224 (0xe0)
25183:     node_config nodeConfig;  // +0x0000 (size 0)
25184:     node_type nodeType;  // +0x0080 (size 0)
25185:     uint64_t nodeSocket;  // +0x0088 (size 0)
25186:     _RTL_CRITICAL_SECTION freeSendInfoLock;  // +0x0090 (size 0)
25187:     send_info* freeSendInfo;  // +0x00b8 (size 0)
25188:     int32_t currentSessionCount;  // +0x00c0 (size 0)
25189:     int32_t availableSessionCount;  // +0x00c4 (size 0)
25190:     int32_t maxSessionCount;  // +0x00c8 (size 0)
25191:     int32_t destroyCount;  // +0x00cc (size 0)
25192:     void* destroyParam;  // +0x00d0 (size 0)
25193:     void* ioThreadPoolHandle;  // +0x00d8 (size 0)
25194: };
=====[udts.txt L25223-25230]=====
25223: struct send_info {  // sizeof=40 (0x28)
25224:     char* data;  // +0x0000 (size 0)
25225:     int32_t length;  // +0x0008 (size 0)
25226:     int32_t offset;  // +0x000c (size 0)
25227:     addrinfo* addrinfo;  // +0x0010 (size 0)
25228:     void* param;  // +0x0018 (size 0)
25229:     send_info* next;  // +0x0020 (size 0)
25230: };
=====[udts.txt L25244-25254]=====
25244: struct io_task_queue {  // sizeof=144 (0x90)
25245:     io_task_queue_config ioTaskQueueConfig;  // +0x0000 (size 0)
25246:     _RTL_CRITICAL_SECTION ioTaskLock;  // +0x0010 (size 0)
25247:     io_task* frontIoTask;  // +0x0038 (size 0)
25248:     io_task* backIoTask;  // +0x0040 (size 0)
25249:     _RTL_CRITICAL_SECTION freeIoTaskLock;  // +0x0048 (size 0)
25250:     io_task* freeIoTask;  // +0x0070 (size 0)
25251:     int32_t postedCount;  // +0x0078 (size 0)
25252:     void* appData;  // +0x0080 (size 0)
25253:     void* ioThreadPoolHandle;  // +0x0088 (size 0)
25254: };
=====[udts.txt L25265-25270]=====
25265: struct io_task {  // sizeof=32 (0x20)
25266:     int32_t ioTaskType;  // +0x0000 (size 0)
25267:     void* ioTaskParam;  // +0x0008 (size 0)
25268:     io_task_queue* ioTaskQueue;  // +0x0010 (size 0)
25269:     io_task* nextIoTask;  // +0x0018 (size 0)
25270: };
=====[udts.txt L25272-25277]=====
25272: struct io_thread {  // sizeof=32 (0x20)
25273:     void* threadHandle;  // +0x0000 (size 0)
25274:     io_thread_pool* ioThreadPool;  // +0x0008 (size 0)
25275:     io_thread* prevIoThread;  // +0x0010 (size 0)
25276:     io_thread* nextIoThread;  // +0x0018 (size 0)
25277: };
=====[udts.txt L25256-25263]=====
25256: struct io_thread_pool {  // sizeof=80 (0x50)
25257:     io_thread_pool_config ioThreadPoolConfig;  // +0x0000 (size 0)
25258:     void* completionPortHandle;  // +0x0008 (size 0)
25259:     _RTL_CRITICAL_SECTION ioThreadLock;  // +0x0010 (size 0)
25260:     io_thread* frontIoThread;  // +0x0038 (size 0)
25261:     io_thread* backIoThread;  // +0x0040 (size 0)
25262:     int32_t referenceCount;  // +0x0048 (size 0)
25263: };
=====[udts.txt L25199-25221]=====
25199: struct session {  // sizeof=408 (0x198)
25200:     uint64_t sessionSocket;  // +0x0000 (size 0)
25201:     session_event connectEvent;  // +0x0008 (size 0)
25202:     char[128] outputBuffer;  // +0x0030 (size 0)
25203:     addrinfo* addrinfo;  // +0x00b0 (size 0)
25204:     session_event receiveEvent;  // +0x00b8 (size 0)
25205:     _WSABUF receiveWsaBuf;  // +0x00e0 (size 0)
25206:     char* receiveBuffer;  // +0x00f0 (size 0)
25207:     int32_t dstAddrLen;  // +0x00f8 (size 0)
25208:     session_event sendEvent;  // +0x0100 (size 0)
25209:     _WSABUF* sendWsaBuf;  // +0x0128 (size 0)
25210:     int32_t sendWsaBufCount;  // +0x0130 (size 0)
25211:     _RTL_CRITICAL_SECTION sendInfoLock;  // +0x0138 (size 0)
25212:     send_info* frontSendInfo;  // +0x0160 (size 0)
25213:     send_info* backSendInfo;  // +0x0168 (size 0)
25214:     int32_t disconnectCount;  // +0x0170 (size 0)
25215:     int32_t disconnectReference1;  // +0x0174 (size 0)
25216:     int32_t disconnectReference2;  // +0x0178 (size 0)
25217:     int32_t destroyCount;  // +0x017c (size 0)
25218:     int32_t destroyReference;  // +0x0180 (size 0)
25219:     void* appData;  // +0x0188 (size 0)
25220:     node* node;  // +0x0190 (size 0)
25221: };
=====[udts.txt L12749-12754]=====
12749: struct NETWORK_CONFIG {  // sizeof=16 (0x10)
12750:     int32_t maxIocpThreads;  // +0x0000 (size 0)
12751:     int32_t maxThreads;  // +0x0004 (size 0)
12752:     int32_t maxIocpThreadsExternal;  // +0x0008 (size 0)
12753:     int32_t maxThreadsExternal;  // +0x000c (size 0)
12754: };
=====[udts.txt L12158-12164]=====
12158: struct connection_config_t {  // sizeof=68 (0x44)
12159:     int32_t connectionId;  // +0x0000 (size 0)
12160:     int32_t connectionType;  // +0x0004 (size 0)
12161:     int32_t configType;  // +0x0008 (size 0)
12162:     connection_config_t::net_t net;  // +0x000c (size 0)
12163:     int32_t appData;  // +0x0040 (size 0)
12164: };

### 3.1 Relevant enums (verbatim from `pdb_dump/enums.txt`)

```
649: enum PARSEMODE : int32_t {  // sizeof=4
650:     PARSE_NONE = 0,
651:     PARSE_HEADER = 1,
652:     PARSE_CONTENTS = 2,
653: }
655: enum HEADERTYPE : int32_t {  // sizeof=4
656:     HEADER_NONE = 0,
657:     HEADER_REQUEST = 1,
658:     HEADER_RESPONSE = 2,
659: }
722: enum connection_service_state_t : int32_t {  // sizeof=4
723:     CONNECTION_SERVICE_STATE_ERROR = <variant>,
724:     CONNECTION_SERVICE_STATE_STOPPED = 0,
725:     CONNECTION_SERVICE_STATE_STARTED = 1,
726:     CONNECTION_SERVICE_STATE_PAUSED = 2,
727: }
1387: enum node_type : int32_t {  // sizeof=4
1388:     NODE_TYPE_TCP_SERVER = 1,
1389:     NODE_TYPE_TCP_CLIENT = 2,
1390:     NODE_TYPE_UDP_NODE = 3,
1391: }
```


## 4. Function semantics

Citations are `disasm_readable.txt L<n>` (and rva where useful). Code is pseudocode;
only framework-relevant branches are shown.

### 4.1 Process lifecycle / ServerFramework

**`ServerFramework::ServerFramework`** (rva `0x103440`, L293299): constructs
`ServerFrameworkConnectionManager` at `this+0x10` (L293318) and `ConfigurationManager` at
`this+0x78` (L293326); `this+0x08` = service-stop flag (0), `this+0x0C` = Initialized (0).

**`ServerFramework::Init(configParser)`** (rva `0x103280`, L293169):
```cpp
if (this->Initialized) return -1;
signal(SIGINT, sigint_handler);                    // L293181
ConfigurationManager cfg(this+0x78);
if (cfg.Load(parser) != 0) { printf(...); return -1; }   // L293188
Manager.InvalidateAllConnections();               // L293206
for (auto const& c : cfg.GetConnections()) {       // std::list<connection_config_t>
    if (Manager.AttachConnection(&c) == -1) { printf("connection %d ...", c.connectionId); return -1; } // L293231
}
Manager.DetachInvalidConnections();               // L293246
this->Initialized = 1;                            // L293248
return 0;
```
`sigint_handler` sets the global stop flag (equivalent to `service_handler`'s `g_chatServer->+8 = 1`).

**`ServerFramework::StartServer`** (rva `0x102FA0`, L292938): for every configured connection,
`rc = Manager.StartServiceW(c.connectionId)` (L292973); if `rc != CONNECTION_SERVICE_STATE_STARTED (1)`
printf error and return -1; else 0.  The connection object is created by
`ChatServer::MakeConnectionObject(int)` (rva `0xED440`) → `AccountServer` singleton.

**`ServerFramework::MainLoop(periodMs)`** (rva `0x102D90`, L292778):
```cpp
AutoDestroyWrapper<PeriodicTimer> timer(PeriodicTimer::Create(periodMs));  // L292785
for (;;) {
    if (timer->Wait() != 0) break;                 // L292810 (waitable auto-reset timer)
    if (WaitForSingleObject(eventHandle, 0) == WAIT_OBJECT_0) break;       // L292819
    if (this->serviceStop == 1) break;              // L292824
    Manager.Connect();                             // L292830
    Manager.KeepAlive();                           // L292834
    this->KeepAlive();                             // L292838, vtable +0x10 (ChatServer: no-op, L37460/rva 0x37460 = bare ret)
}
```
`PeriodicTimer::Create/Start/Wait/Destroy` (L88988/L89037/L89084/L89022): auto-reset waitable
timer (`CreateWaitableTimerA(NULL, FALSE, NULL)`), due time `-period*10000` (relative 100 ns),
period `period` ms; `Wait` = `WaitForSingleObject(h, INFINITE)` mapped to 0/-1.

**`ServerFramework::StopServer`** (rva `0x1030E0`, L293042): logs; for each configured connection
`rc = Manager.StopService(id)` (L293105); if `rc != STOPPED(0)` printf/log and return -1; else 0.
**`ServerFramework::Deinit`** (rva `0x102EB0`, L292867): releases configuration/manager state;
**`~ServerFramework`** (rva `0x1033E0`) tears down both.

### 4.2 ConnectionManager / IConnection

Layout: `ConnectionManager` (0x60) has a lock at +0x00 (`JobMng::Lock` folded, rva `0x2DC20`),
`std::map<int,IConnection*> connections` at +0x08, cached service-info array at +0x58 with
count +0x50.  `IConnection` (0x58, L13685) vtable slots:
`+0x00 StartServiceW`, `+0x08 StopService`, `+0x10 PauseConnection`, `+0x18 KeepAlive`,
`+0x20 Connect(int)`, `+0x28 GetServiceState`, `+0x30 scalar deleting dtor`.

- **`ConnectionManager::Connect`** (rva `0x101AD0`, L291419): `Lock()` (L291425); iterate the
  map; for each connection whose `GetServiceState() != STOPPED` (L291449), call
  `conn->Connect(cfg->net.connectSessionCount)` through vtable slot `+0x20` (L291460);
  `Unlock()` (L291465).  For `ServerTemplate<AccountServer,Session>::Connect(int n)` this
  tops up pending AcceptEx operations (see 4.5).
- **`ConnectionManager::KeepAlive`** (rva `0x101910`, L291296): `Lock` (L291302); rebuild the
  cached 0xC-byte-per-connection service-info array at +0x58 (free old if capacity insufficient:
  L291311-L291325; count +0x50 reset at L291327; fill loop L291331-L291383); then for each
  non-stopped connection call vtable `+0x18` = `IConnection::KeepAlive` (L291391); `Unlock`.
- **`AttachConnection(const connection_config_t*)`** (rva `0x101EB0`, L291684): lock, create the
  connection via virtual `MakeConnectionObject(connectionType)`, store by `connectionId`, mark
  attached, return `CONNECTION_SERVICE_STATE_STOPPED`.  `DetachConnection(int)` (rva `0x101DB0`),
  `InvalidateAllConnections` (rva `0x101860`, L291240), `DetachInvalidConnections` (rva `0x102230`,
  L291935), `StartServiceW/StopService` (rva `0x101BA0`/`0x102040`) all hold the same lock and
  forward to the corresponding `IConnection` vtable calls.

### 4.3 Reference counting / locks / RAII wrappers

- **`ReferenceCount`** (0x10, L13889): `+8` long refcount. ctor (rva `0xC9D40`, L227229) sets 0.
  `Retain` (rva `0xC9DE0`, L227286) = `InterlockedIncrement(&ref)`.
  `Release` (rva `0xC9D70`, L227250) = `if (InterlockedDecrement(&ref) == 0) delete this` (virtual dtor).
- **`CriticalSection`** (0x30, L4962): wraps `_RTL_CRITICAL_SECTION` at +8; ctor rva `0x2D60`,
  `Enter` rva `0x2DB0` (L1881), `Leave` rva `0x2DE0` (L1895), dtor `0x2D90`.
- **`CriticalSectionArray`** (0x20, L11069): ctor(int n) rva `0x17E00` allocates `n` CRITICAL_SECTIONs;
  `Enter(i)` rva `0x2E10` (L1909) / `Leave(i)` rva `0x2E70` (L1933) index into it. `Hash` uses
  12,000 of these for 1,666,727 buckets.
- **`SimpleLock`** (0x8, L9471): ctor(rva `0x1AC20`, L26238) stores an existing `_RTL_CRITICAL_SECTION*`;
  dtor `0x1AC50` (L26250) leaves it.
- **`ScopeLock`** (0x8, L10743): ctor(rva `0x2F00`, L1969) calls `CriticalSection::Enter`;
  dtor(rva `0x2F30`, L1982) calls `Leave`.  `ScopeCriticalSection` (rva `0x60370`) analogous.
- **`AutoDestroyWrapper<T>` / `AutoResourceManagement<T>`** (0x10, e.g. L11220/L11648/L5215):
  hold `T*` at +8, virtual dtor calls `T::Destroy()`; `Reset(T*)` (virtual) destroys old and adopts
  new. `AutoReleaseWrapper<Packet>` (0x10, L12858) calls `Packet::Release()` on destruction;
  used by `PacketParserHandlerTemplate::PacketHandler` and `TcpNodeHandlerServerTemplate::SendPacketHandler`.
  `AutoDestroyWrapper<IoThreadPool>::Reset(NULL)` joins/stops all IO threads (see 4.4).

### 4.4 IOCP pool and thread model

- **`IoThreadPool::Create(int concurrent, int workers)`** (rva `0x574C0`, L88593): requires
  `consecutive > 0`, `workers >= 0`; fills `io_thread_pool_config{concurrentThreadCount=workers,
  workerThreadCount=concurrent}` into `CreateIoThreadPool` — the field names describe the
  IOCP concurrency limit (+0) and the number of threads (+4) respectively (see struct at
  `udts.txt L25143`). `CreateIoThreadPool(cfg,&out)` (rva `0x59B50`, L91366):
  ```
  pool = malloc(0x50); zero; pool+0 = cfg+0; pool+4 = cfg+4; InitCriticalSection(pool+0x10)
  pool->iocp = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, cfg->concurrentThreadCount)
  for i in 0 .. cfg->workerThreadCount-1:
      t = malloc(0x20){handle=0, pool, prev=next=0}; push_back(pool->threadList@0x38/0x40) under lock
      t->handle = _beginthreadex(NULL, 0, IoThreadProc, t, 0, NULL)     // L91460
  ```
- **`SelectSocket(socket, pool)`** (rva `0x59E60`, L91590):
  `CreateIoCompletionPort(socket, pool->iocp(+8), 2 /*completion key*/, 0) == pool->iocp`.
  Listening sockets are also selected (key 2); client sockets are selected before ConnectEx;
  accept sockets are associated only after AcceptEx completes (key 2).
- **`IoThreadProc(thread)`** (rva `0x59AD0`, L91330): loop
  `GetQueuedCompletionStatus(pool->iocp,&bytes,&key,&ov,INFINITE)`; exit if `!ok && (!ov || !key)`
  (L91341-L91345); `key==1` → `ProcessIoTask(ov)` (out-of-band task injection); `key==2` →
  `ProcessNetwork(ov, ok, bytes)`; otherwise ignore. Ends with `_endthreadex(0)`.
- **`ProcessIoTask(task)`** (rva `0x59A00`, L91272): `io_task{type@0,param@8,queue@0x10}`;
  call `arg->handler[p](queue,type,arg)`, recycle the task into the queue's free list under
  `queue->freeIoTaskLock(+0x48)`, then if more tasks are queued post
  `PostQueuedCompletionStatus(iocp, 0, 1, NULL)`; else decrement the pool reference count (+0x78).
- **`IoThreadPool::Destroy`** (rva `0x57540`, L88632) / **`DestroyIoThreadPool`** (rva `0x59CF0`,
  L91486): if pool->referenceCount(+0x48) > 0 spin with `SwitchToThread()/Sleep(100)` or return 3;
  under lock post one `PostQueuedCompletionStatus(iocp,0,0,NULL)` per thread (completion key 0
  makes IoThreadProc exit), wait for each thread handle, close/unlink/free, close IOCP, delete CS,
  free.  This is what `AutoDestroyWrapper<IoThreadPool>::Reset(NULL)` invokes at shutdown.
- **`Framework::Init` / `Deinit`** (rva `0x579D0`/`0x57A20`, L88958/L88981): `WSAStartup(0x0202, &data)`
  mapped to 0/-1, and `WSACleanup()` → 0.

Threading summary: one `_beginthreadex` per `maxThreads` per pool; sockets and tasks share one
IOCP per pool; IO callbacks run on IO threads; the single MainLoop thread owns configuration,
accept top-ups (`Connect`) and timeout sweeps (`KeepAlive`). All mutable data crossing threads
is protected either by CRITICAL_SECTIONs (node free-send-info, session send-info, TcpSession free
list, TimeoutManager list, Hash bucket arrays) or by atomics (`Interlocked*` on session/node
reference and counter fields). No overlapped operation is ever issued twice per event object:
each session has exactly one outstanding WSARecv, and WSASend is serialised by `sendInfoLock`.
### 4.5 Packet / PacketPool / PacketParser

- **`Packet::InitPacket`** (rva `0x55C00`, L86733): `packetBuffer_ = new char[packetBufferLength_]`;
  returns 0 on success, -1 if allocation failed.
- **`Packet::Release`** (rva `0x55C40`, L86753):
  `if (InterlockedDecrement(&referenceCount_) == 0) packetPool_->FreePacket(this)`.
  The folded `std::list<...>::size` used on `Packet*` is `Packet::GetPacketBuffer()` (`[rcx+8]`);
  folded `std::ios_base::rdstate` is `Packet::GetPacketLength()` (`[rcx+0x14]`).
- **`PacketPool::Create(bufferLength, count)`** (rva `0x55E70`, L86909): reject
  `bufferLength < 0 || count <= 0`; `new PacketPool{packetBufferLength_=bufferLength,
  packetPoolCount_=count, referenceCount_=0, destroyed_=0, allocIndex_=freeIndex_=0xFFFFFFFF}`;
  `InitPacketPool()` allocates `count` CRITICAL_SECTIONs (`packetLock_`) and a `Packet*`
  free-list array (`freePacket_`), initializes all CS and zeroes all list heads (L86764).
  Failure unwinds and returns NULL.
- **`PacketPool::Destroy`** (rva `0x55F00`, L86955): `InterlockedCompareExchange(&destroyed_,1,0)==0`
  then `InterlockedDecrement(&referenceCount_)==-1` → `DeinitPacketPool()` + `delete this`.
- **`PacketPool::AllocPacket(n)`** (rva `0x55F50`, L86978):
  ```cpp
  if (n <= 0 || destroyed_) return nullptr;
  Packet* p;
  if (packetBufferLength_ < n) {
      p = new Packet(this, /*own buffer length*/ n);        // unpooled: new packet, own buffer
  } else {
      unsigned stripe = (InterlockedIncrement(&allocIndex_)) % packetPoolCount_;
      EnterCriticalSection(&packetLock_[stripe]);
      p = freePacket_[stripe];
      if (p) { freePacket_[stripe] = p->nextPacket_; p->nextPacket_ = nullptr; }
      LeaveCriticalSection(&packetLock_[stripe]);
      if (!p) p = new Packet(this, packetBufferLength_);
  }
  if (!p || p->InitPacket() != 0) { delete p; return nullptr; }
  InterlockedIncrement(&p->referenceCount_);      // returned reference = 1
  InterlockedIncrement(&referenceCount_);
  return p;
  ```
  Note: the pool's normal strategy is striped free lists; the instantiation used by this server
  is `PacketPool::Create(0, 1)` (see 4.12), so every packet is freshly allocated at the *requested*
  size and destroyed on free (`freePacketLength 0 < n` branch).
- **`PacketPool::FreePacket(p)`** (rva `0x56080`, L87066): if `p->packetPool_ != this` → return;
  if `packetBufferLength_ < p->packetBufferLength_` → `delete[] p->buffer; delete p;` (unpooled
  destruction); else push onto `freePacket_[(++freeIndex_) % count]` under that stripe's lock.
  Then `InterlockedDecrement(&referenceCount_)`; if it becomes -1 → `DeinitPacketPool()` + delete pool.
  `DeinitPacketPool` (rva `0x55D60`, L86836) walks every stripe, `delete[] buffer` + `delete`
  for each remaining packet, leaves/deletes every CS, and frees both arrays.
- **`PacketParser::Create(headerLength, handler, pool)`** (rva `0x561C0`, L87154): validates
  `headerLength >= 0`, handler and pool non-null; allocates 0x38 bytes, sets
  `packetHeaderLength_`, handler, pool, `packetOffset_=0`, NULLs for header/packet/appData;
  `InitPacketParser()` (rva `0x56170`, L87130) allocates `new char[headerLength]` if >0.
  `Destroy` (rva `0x56270`, L87205) releases a partial packet, `delete[] header`, deletes self.
  `ResetParser` (rva `0x562D0`, L87232) zeroes offset and drops the partial packet.
- **`PacketParser::ParseData(data, len)`** (rva `0x56310`, L87254) — exact TCP framing.
  `int off = packetOffset_`, `int used = 0`; returns **0 on success, -1 on error**:
  ```cpp
  if (!data) return -1;                              // L87261
  if (len <= 0) return -1;                           // L87269-L87270 (jle -> -1)
  if (off > 0) {                                     // L87278: header accumulation in progress
      if (packetHeaderLength_ > off) {
          if (packetHeaderLength_ > off + len) {     // L87284: still incomplete
              memmove(packetHeader_ + off, data, len);
              off += len; return 0;
          }
          int need = packetHeaderLength_ - off;
          memmove(packetHeader_ + off, data, need);
          used = need; off = packetHeaderLength_;
          int total = handler_->GetPacketLength(this, packetHeader_);   // vtable +0, L87305
          if (packetHeaderLength_ > total) return -1;                   // L87306
          packet_ = pool_->AllocPacket(total); if (!packet_) return -1; // L87310
          memmove(packet_->buffer, packetHeader_, packetHeaderLength_); // L87319
      }
      // packet_ may already exist from a previous call: fill it from this chunk
      char* buf = packet_->GetPacketBuffer();
      int total = handler_->GetPacketLength(this, buf);                 // called again, L87327
      int room = total - off, left = len - used;
      int take = min(room, left);
      memmove(buf + off, data + used, take);                            // L87340 / L87348
      if (room > left) { off += take; return 0; }
      packetOffset_ = 0; used += take;
      packet_->SetPacketLength(total);
      handler_->PacketHandler(this, packet_);        // vtable +8, L87361; consumes the packet ref
      packet_ = nullptr;
  }
  // subsequent whole packets in the same chunk (L87368 loop)
  while (len - used > 0) {
      if (packetHeaderLength_ > len - used) {        // trailing partial header
          memmove(packetHeader_, data + used, len - used);
          packetOffset_ = len - used; return 0;      // L87416-L87422
      }
      int total = handler_->GetPacketLength(this, data + used);  // (int16) at chunk start
      if (packetHeaderLength_ > total) return -1;
      packet_ = pool_->AllocPacket(total); if (!packet_) return -1;
      memmove(packet_->buffer, data + used, total);
      packet_->SetPacketLength(total);
      handler_->PacketHandler(this, packet_); packet_ = nullptr; used += total;
  }
  return 0;                                          // L87423
  ```
  `PacketParserHandlerTemplate<Session>::GetPacketLength` (rva `0x37F90`, L56035) is literally
  `return (int)(int16_t)buf[0];` — the first two bytes are a **little-endian signed 16-bit total
  packet length**; header length is **2** (from `SessionTemplate::AllocSession`, L12898).
  Framing therefore is: `[u16 totalLength][totalLength-2 bytes of body]`, with `total >= 2`.
  The parser keeps only a partial header (`packetHeader_`) or a partially filled `Packet`
  (`packet_->buffer`, `packetOffset_`) across `ParseData` calls; on success it returns the number
  of bytes consumed and the handler owns one Packet reference.  A malformed length (<2 or larger
  than the pool's configured max) or failed `AllocPacket` returns -1 and resets the parser.

### 4.6 NpPacketParser — webgate (NP) stream framing

`NpPacketParser` (0x48, udts L4451): `+8 PARSEMODE`, `+0x10 HeaderInfo`, `+0x30 Packet* prevPacket`,
`+0x38 NpPacketParserHandler*`, `+0x40 PacketPool*`.  `HeaderInfo` (0x20): `+0 int state
(HEADERTYPE)`, `+8 char* uri`, `+0x10 int`, `+0x14 int`, `+0x18 int`; `Clear` (rva `0x1E00`, L871)
zeroes all.  `Create` (rva `0xFEF70`, L288324) requires handler; `Destroy` (rva `0xFE10`, L288286)
calls the scalar deleting destructor; `Reset` (rva `0xFF600`, L288754) releases `prevPacket`,
resets PARSEMODE to NONE and clears HeaderInfo.

**`NpPacketParser::ParseData(data,len)`** (rva `0xFF000`, L288366) — framing algorithm:
```cpp
if (!data || len <= 0) return;
Packet* work;
if (m_prevPacket) {                       // prepend last incomplete segment
    int old = m_prevPacket->GetPacketLength();
    work = pool->AllocPacket(old + len);
    if (!work) return;
    buf = work->GetPacketBuffer(); memset(buf,0,old+len);
    memmove(buf, m_prevPacket->buffer, old); memmove(buf+old, data, len);
    work->SetPacketLength(old+len); m_prevPacket->Release(); m_prevPacket = nullptr;
} else {
    work = pool->AllocPacket(len); if (!work) return;
    memmove(work->buffer, data, len); work->SetPacketLength(len);
}
char* begin = work->buffer, *end = begin + work->GetPacketLength();
char* start = begin, *scan = begin, *mark = nullptr;        // mark = start of next message body
// scan for a delimiter (first match wins at each position):
//   "\r\n\r\n"                -> mark = scan+4, PARSEMODE = PARSE_HEADER (1), zero the 4 bytes
//   case-insensitive "</Reply>"   -> mark = scan+9,  PARSE_CONTENTS (2)
//   case-insensitive "</Message>" -> mark = scan+11, PARSE_CONTENTS (2)
//   '}'                       -> mark = scan+1,  PARSE_CONTENTS (2)
// when a delimiter is found:
if (mark > start) {
    Packet* seg = pool->AllocPacket(mark - start);
    memmove(seg->buffer, start, mark - start); seg->SetPacketLength(mark-start);
    if (mode == PARSE_HEADER) ParseHeader(seg->buffer, seg->GetPacketLength());
    else if (mode == PARSE_CONTENTS) ParseContents(seg->buffer, seg->GetPacketLength());
    seg->Release();
}
// loop: if end > mark, set start = scan = mark and scan again; otherwise
if (mark == nullptr && start < end) {    // no delimiter: save trailing bytes for next call
    m_prevPacket = pool->AllocPacket(end - start);
    memmove(m_prevPacket->buffer, start, end-start); m_prevPacket->SetPacketLength(end-start);
}
work->Release();
```
Delimiter strings verified from `.rdata`: L288558 `</Reply>` at RVA `0x1397B8`, L288574
`</Message>` at `0x1397C8`, L288590 `'}'`; CR-LF-CR-LF at L288521-288544. A segment beginning
with `'{'` or `'<'` is a complete JSON/XML message, terminated by `'}'`, `</Reply>` or `</Message>`.

**`ParseHeader`** (rva `0xFEAB0`, L288013) parses an HTTP-like header with `strtok_s`:
`token0 = strtok_s(buf, "\r\n", &ctx)`. If `token0` is `"POST"` (4 chars at `0x122D34`),
`token1 = strtok_s(NULL, " \t\n\r", &ctx)` → stored in `HeaderInfo+0x18` (request URI); then
tokens split by `"\r\n"` are matched by prefixes `"s:"`, `"t:"` → `NpPacketParser+0x24`,
`"l:"` → `+0x28` (L288052-L288124); sets `HeaderInfo.state = HEADER_REQUEST (1)`.
If `token0` is `"GET"`, `"HTTP"`, `"STS"` (L288129-L288150), or the second family
(L288151-L288264), it parses `"Content-Length:"` (RVA `0x1397D8`), `"l:"`, `"s:"`, `"t:"` into
`NpPacketParser+0x20/+0x24/+0x28` and sets `state = HEADER_RESPONSE (2)`.

**`ParseContents`** (rva `0xFE9D0`, L287949): if the segment starts with `'{'` (RVA `0x120ED4`)
or `'<'` (RVA `0x120EE4`), dispatch through the handler vtable:
```cpp
if (header.state == HEADER_RESPONSE)     // vtable +0x00
    handler->HandleResponse(parser, parser->+0x20, parser->+0x24, buf, len);  // (int,int,char*,int)
else if (header.state == HEADER_REQUEST) // vtable +0x08
    handler->HandleRequest(parser, header.uri(+0x18), parser->+0x24, buf, len); // (char*,uint,char*,int)
```
`NpClientTemplate<WebGateClient>::Initialize` (rva `0x52600`, L82854):
`PacketPool::Create(0,1)` at +0xB0; `IoThreadPool::CreateTcpClient("0.0.0.0", configured port, 0,
configured sndbuf, handler=this+8)` at +0xB8; `NpPacketParser::Create(this+8, pool)` at +0x50;
`TimeoutManager::Create(this+0x10)` at +0xC0.  All four must succeed or the function returns false.

### 4.7 Timeout machinery

- **`Timeout`** (0x28, L11961): vtable, `+8 TimeoutManager*`, `+0x10 stamp` (DWORD),
  `+0x18 prev`, `+0x20 next`. ctor (rva `0x56560`, L87435) sets manager=NULL,
  `stamp=GetTickCount()`, prev=next=NULL.
- **`TimeoutManager::Create(handler)`** (rva `0x565E0`, L87476): `new TimeoutManager(0x40)` with
  handler at +0, CRITICAL_SECTION at +8, front/back list heads at +0x30/+0x38 (NULL).
  `Destroy` (rva `0x56650`, L87509): `DeleteCriticalSection` + delete.
- **`AttachTimeout(t)`** (rva `0x56680`, L87522): returns -1 if `!t` or `t->timeoutManager_ != NULL`;
  under the lock sets `t->manager=this`, `t->stamp=GetTickCount()`, `next=NULL`, appends to the
  FIFO back; 0 on success.
- **`DetachTimeout(t)`** (rva `0x56710`, L87564): -1 if `!t` or `t->manager != this`; under lock
  unlinks; clears `t->prev/next/manager`; 0.
- **`UpdateTimeout(t)`** (rva `0x567A0`, L87608): same guard; under lock unlink, reset stamp,
  append to back (i.e. touch → move to tail); 0.
- **`CheckTimeout(period, maxCount)`** (rva `0x56870`, L87667): under the lock, walks front→back:
  saves `next` first; `if ((DWORD)(GetTickCount() - t->stamp) <= period) break;` (the list is
  ordered by last touch, so the first fresh entry ends the scan); otherwise calls
  `handler->TimeoutHandler(manager, t)` (vtable +0); if `maxCount != 0 && --maxCount == 0`
  stops.  `maxCount==0` means unlimited.
- **`TimeoutManagerHandlerTemplate<Session>`** (0x20, L8923): `+0 vtable(TimeoutManagerHandler)`,
  `+8 ReferenceCount`, `+0x18 TimeoutManager*`. ctor (rva `0xEDA0`, L14201) creates the manager and
  throws `TimeoutManagerHandlerTemplateFail` (L28836) if creation fails.
  `AttachTimeout(s)` (rva `0xEF60`, L14315) forwards to the manager, and on success retains both
  the Session (`s+0x28`) and the handler (`this+8`).  `DetachTimeout(s)` (rva `0x6810`, L5703)
  forwards and on success releases both.  `UpdateTimeout` (rva `0xEFC0`) / `CheckTimeout`
  (rva `0xEFF0`) are forwarders.
  `TimeoutHandler(manager, timeout)` (rva `0xEEA0`, L14267): `dynamic_cast<Session*>(timeout)`;
  if cast succeeds and `timeout->manager == this->manager`: `DetachTimeout(s)`, `s->Retain()`,
  `s->Disconnect()` (vtable +8, app override sends S2C_KICK), `s->Release()`.
### 4.8 TcpNode / TcpSession (C++ wrapper layer)

- **`TcpNode::TcpNode(nodeHandle, handler)`** (rva `0x56900`, L87712): sets handle/handler,
  `referenceCount_=0`, `destroyed_=0`, initializes `tcpSessionLock_` at +0x18, zeroes both lists and
  `freeTcpSessionCount_`.
- **`TcpNode::Destroy`** (rva `0x56950`, L87734): `cmpxchg(&destroyed_,0,1)`; if already set return 1.
  Repeatedly pops `frontTcpSession_` under the session lock; for each `TcpSession s`:
  `if (s->session_ && ++session->destroyCount == 1) { DestroySocket; if (--destroyReference == -1) {
  node->destroySessionHandler(session); DecreaseMaxSessionCount(node); FreeSession(session); } }`.
  When the list is empty: `++nodeHandle->maxSessionCount`, `nodeHandle->destroyParam = this`,
  `DecreaseMaxSessionCount(nodeHandle)` (releases the placeholder → when the count reaches -1 the
  engine calls `destroyNodeHandler(node, destroyParam)` = `TcpNode::DestroyNodeHandler`).
- **`TcpNode::CreateFreeTcpSession(n)`** (rva `0x56AA0`, L87828): guard `n>0 && !destroyed_`.
  For i=n-1..0: stop if `node->destroyCount > 0`; `++node->maxSessionCount`;
  `es = AllocSession(node)`; on failure `DecreaseMaxSessionCount(node)` and unwind;
  `ts = new TcpSession(0x40){node_=this, session_=es, ...}`; `ts->InitSession()`
  (allocates `new char[0x40]` dstAddr at +0x10), failure deletes ts and unwinds; chain via ts+0x38.
  Success: for each ts, `InterlockedIncrement(&this->referenceCount_)`,
  `es->appData(+0x188) = ts` (the *wrapper*, not the C++ Session), lock, push_back to the free
  list, `++freeTcpSessionCount_`, unlock; return 0. Failure path force-destroys each es
  (destroyCount/destroyReference protocol + free session memory) and returns -1.
- **`TcpSession::InitSession`** (rva `0x57350`, L88479): `dstAddr_ = new char[0x40]` → 0/-1.
  **`SetDstAddr(ip,port)`** (rva `0x57390`, L88499): -1 if `!ip || port==0`; `n=strnlen(ip,0x40)`,
  -1 if n==0 or 0x40; `memmove`; NUL-terminate; `dstPort_=port`; 0.
- **`TcpNode::ConnectTcpSession(ip,port,appData)`** (rva `0x56E30`, L88087): if destroyed -1;
  pop a free TcpSession under `tcpSessionLock_`, `--freeTcpSessionCount_`; `SetAppData(appData)`;
  `r = ConnectSession(s->session_, ip, port)`; if r != 0 push it back to the free list and return -1;
  else 0.  Overloads: `(ip,port)` passes NULL appData (rva `0x56F60`); `(count,ip,port)` loops count
  times (rva `0x56F70`).
- **`TcpNode::ConnectSessionHandler(es,ip,port,result)`** (rva `0x56FE0`, L88215):
  `ts = es->appData`; `ts->SetDstAddr(ip,port)`; `node->handler->ConnectTcpSessionHandler(node,
  ts, result)` (vtable +0); **if `result != 0`**, push `ts` back to the free list and bump count.
  (For accepted sockets `result=1`, which is how the accepted TcpSession re-enters the pool;
  for failed client connects `result=0` and the engine teardown reclaims it.)
- **`TcpNode::DisconnectSessionHandler(es)`** (rva `0x57090`, L88265): get `ts=es->appData`;
  call handler vtable +8 `DisconnectTcpSessionHandler(node, ts)`; lock, unlink `ts` from the free
  list and push it to the back, `++freeTcpSessionCount_`, unlock.
- **`TcpNode::ReceiveDataHandler(es,data,len,ip,port)`** (rva `0x57130`, L88311): forwards
  `handler->ReceiveDataHandler(node, ts, data, len)` (vtable +0x10); ip/port are dropped.
- **`TcpNode::SendDataHandler(es,data,len,ip,port,param,result)`** (rva `0x57170`, L88331):
  forwards `handler->SendPacketHandler(node, ts, (Packet*)param, result)` (vtable +0x18).
- **`TcpNode::DestroySessionHandler(es)`** (rva `0x571B0`, L88351): `ts=es->appData`; unlink from
  free list under lock, `--freeTcpSessionCount_`; `delete[] ts->dstAddr`; `delete ts`;
  `if (--node->referenceCount_ == -1)` → `handler->DestroyTcpNodeHandler(node)` (vtable +0x20),
  DeleteCriticalSection, delete node.
- **`TcpNode::DestroyNodeHandle(handle,param)`** (rva `0x572B0`, L88420): `tcpNode=param`;
  `if (--tcpNode->referenceCount_ == -1)` → DestroyTcpNodeHandler + DeleteCS + delete.
- **`TcpNode::GetCurrent/Available/MaxTcpSessionCount`** (rva `0x572F0/57310/57330`,
  L88443/L88455/L88467): `handle ? handle->+0xC0/+0xC4/+0xC8 : -1`.
- **`TcpSession::Disconnect`** (rva `0x57420`, L88544): `es=session_`;
  `if (es && ++es->disconnectCount(+0x170) == 1) DecreaseDisconnectReference1(es)`.
- **`TcpSession::SendPacket(p)`** (rva `0x57450`, L88559): `!p → -1`;
  `len = p->GetPacketLength()`, `buf = p->GetPacketBuffer()`;
  `r = SendDataTo(session_, buf, len, /*param=*/p)`; return `r == 0 ? 0 : -1`.
  The caller must hand over one Packet reference: `SendPacket` never releases on success;
  the completion handler (`SendPacketHandler`) releases it.

- **`IoThreadPool::CreateTcpServer(ip,port,rcv,snd,handler)`** (rva `0x576B0`, L88732): validates
  ip+handler; zeroes a `node_config` (0x80), fills srcIp/srcPort/rcv/snd and the six TcpNode
  static callbacks (L88770-L88792), then `CreateNode(pool, NODE_TYPE_TCP_SERVER(1), &cfg, &handle)`
  and `new TcpNode(handle, handler)`; bumps/releases a placeholder node reference; returns node.
  **`CreateTcpClient`** (rva `0x57840`, L88846) is identical with `NODE_TYPE_TCP_CLIENT (2)`.
- **`IoThreadPool::Destroy`** (rva `0x57540`, L88632): see 4.4.

### 4.9 Engine socket/node/session internals

- **`AllocSession(node)`** (rva `0x57DD0`, L89246): `s = malloc(0x198)`, zero,
  `InitializeCriticalSection(s+0x138)`, `s->node(+0x190)=node`, self-links `+0x28/+0xD8/+0x120`,
  `socket = INVALID_SOCKET`, `receiveBuffer(+0xF0) = malloc(node->receiveBufferSize)`,
  `sendWsaBuf(+0x128) = malloc(0x10)`, `sendWsaBufCount(+0x130)=1`,
  `InterlockedIncrement(&s->disconnectCount)` → 1. On OOM `FreeSession(s)` and NULL.
- **`FreeSession(s)`** (rva `0x57D70`, L89220): free(+0x128), free(+0xF0),
  DeleteCriticalSection(+0x138), free(s).
- **`Alloc/FreeSendInfo`** (rva `0x57CE0`/`0x57C80`, L89179/L89155): pop/push 0x28-byte send_info
  from/to `node->freeSendInfo(+0xB8)` under `node->freeSendInfoLock(+0x90)`; allocate with
  `malloc(0x28)` if empty and zero all fields.  `ClearFreeSendInfo` (rva `0x57BB0`, L89100) drains
  and frees that list under the same lock.
- **`SetSocketOption(socket)`** (rva `0x57E90`, L89301): `ioctlsocket(FIONBIO, 1)` (non-blocking);
  `setsockopt(SOL_SOCKET, SO_RCVBUF, 0, 4)`; `SO_SNDBUF, 0, 4`; `SO_REUSEADDR, 1, 4` → 0/-1.
- **`CreateTcpSocket`** (rva `0x57F60`, L89360): `WSASocketA(AF_INET, SOCK_STREAM, IPPROTO_TCP,
  NULL, 0, WSA_FLAG_OVERLAPPED)`, SetSocketOption, `setsockopt(IPPROTO_TCP, TCP_NODELAY, 1, 4)`,
  closesocket on failure; returns SOCKET or `INVALID_SOCKET`.
- **`DestroySocket(s)`** (rva `0x57FF0`, L89401): CAS `s->socket → INVALID_SOCKET`; if won,
  closesocket(old).
- **`RequestSend(s)`** (rva `0x58030`, L89422): guards on node destroyCount/session destroyCount/
  disconnectCount; for TCP nodes, grows `s->sendWsaBuf` to `n` entries if needed; builds WSABUFs
  from the queue (`len = si->length - si->offset`, `buf = si->data + si->offset`, clamped so the
  total does not exceed `node->sendBufferSize`); then `WSASend` (or `WSASendTo` for UDP with
  `si->addrinfo`), completion `&s->sendEvent`. Returns 1 when posted or WSA_IO_PENDING, else 0.
- **`RequestReceive(s)`** (rva `0x58220`, L89567): guards; `s->receiveWsaBuf = {node->rcvBuf,
  s->receiveBuffer}`; UDP additionally zeroes `s->outputBuffer[128]` and uses a second WSABUF of
  128 bytes with `WSARecvFrom`; TCP uses `WSARecv`; completion `&s->receiveEvent`. Returns 1/0.
- **`RequestTcpConnect(s, ip, port)`** (rva `0x58380`, L89663): gets `ConnectEx` via
  `WSAIoctl(SIO_GET_EXTENSION_FUNCTION_POINTER, WSAID_CONNECTEX, 16, &fn, 8, &cb, NULL, NULL)`;
  `getaddrinfo(node->srcIp, itoa(node->srcPort), {AI_FLAGS=5,AF_INET,SOCK_STREAM,TCP})` and
  **`bind(s->socket, ...)` — for a TCP client node `srcIp:srcPort` is the local bind address
  required by ConnectEx**; then `getaddrinfo(ip, itoa(port), {flags=4,AF_INET,SOCK_STREAM,TCP})`,
  `s->addrinfo = result`, `ConnectEx(s->socket, ai_addr, ai_addrlen, NULL,0,NULL,&s->connectEvent)`.
  Returns 1 on success/pending, 0 on failure (frees addrinfo).
- **`RequestTcpAccept(s)`** (rva `0x585E0`, L89829): `AcceptEx(node->nodeSocket /*listen*/,
  s->socket, s->outputBuffer /*128-byte remote addr*/, 0 /*receive len*/, 0 /*local addr len*/,
  128 /*remote addr len*/, &n, &s->connectEvent)`; 1/0.
- **`RequestUdpBind(s)`** (rva `0x58660`, L89865) binds `s->socket` to node srcIp/srcPort using
  hints `{5,AF_INET,SOCK_DGRAM,IPPROTO_UDP}`.
- **`RequestTcpListen(node)`** (rva `0x58760`, L89934): `getaddrinfo(node srcIp/srcPort,
  {0,AF_INET,SOCK_STREAM,TCP})`, `bind(node->nodeSocket,+...)`, `listen(node->nodeSocket, 1)`
  (backlog **1**); 1/0.
- **`CreateNode(pool, nodeType, cfg, &out)`** (rva `0x59550`, L90921): validates config (srcIp
  length in 1..63; port nonzero for type 1; rcvBuf/sndBuf > 0), `malloc(0xE0)` zeroed, copies
  node_config, sets nodeType, socket=INVALID, initializes freeSendInfoLock, pool handle,
  `++pool->referenceCount`. Type 1 also creates a TCP socket, `SelectSocket` (IOCP key 2) and
  `RequestTcpListen`; any failure bumps destroyCount and calls `DecreaseMaxSessionCount`.
- **`DestroySession(s)`** (rva `0x596F0`, L91044): `if (++s->destroyCount == 1) { DestroySocket;
  DecreaseDestroyReference(s); }`.
- **`ConnectSession(s, ip, port)`** (rva `0x59760`, L91083):
  - type 1 (server): `CreateTcpSocket`, CAS into s->socket, `++destroyReference`, `RequestTcpAccept`,
    `++node->availableSessionCount`, return 0; failure destroys and returns 5.
  - type 2 (client): reject `!ip`, `port==0`, invalid ip string; if `port != node->srcPort &&
    node->availableSessionCount > 1` return **4**; then CreateTcpSocket, `SelectSocket`,
    `++destroyReference`, `RequestTcpConnect`, `++availableSessionCount`, 0 (failure → 5).
  - type 3 (UDP): if `node->srcPort == 0 && availableSessionCount > 1` return 4; create UDP socket,
    bind, `++available/current`, dR2=1, `RequestReceive`, 0 (failure → 5).
  - other/invalid → 1; node/session already destroying → 3; `!s` → 1.
- **`DisconnectSession(s)`** (rva `0x599D0`, L91256): `if (++s->disconnectCount == 1)
  DecreaseDisconnectReference1(s)`.
- **`DecreaseDisconnectReference1(s)`** (rva `0x58B80`, L90232): if `--dR1 == -1`: DestroySocket
  then `DecreaseDisconnectReference2(s)`.
- **`DecreaseDisconnectReference2(s)`** (rva `0x58930`, L90070): if `--dR2 == -1`:
  under `s->sendInfoLock`, for every queued send_info call `node->sendDataHandler(s, data, length,
  ip, port, param, /*result=*/0)` (UDP resolves ip/port via getnameinfo), then `FreeSendInfo`;
  for TCP nodes call `node->disconnectSessionHandler(0x58)(s)`; decrement node current/available
  counts; `DecreaseDestroyReference(s)`.
- **`DecreaseDestroyReference(s)`** (rva `0x588E0`, L90044): if `--destroyReference == -1`:
  `node->destroySessionHandler(0x70)(s)`, `DecreaseMaxSessionCount(node)`, `FreeSession(s)`.
- **`DecreaseMaxSessionCount(node)`** (rva `0x58860`, L90005): if `--maxSessionCount == -1`:
  `node->destroyNodeHandler(0x78)(node, destroyParam)`, `ClearFreeSendInfo(node)`, close
  nodeSocket, `--pool->referenceCount(+0x48)`, DeleteCriticalSection, free(node).
- **`SendDataTo(s, data, len, param)`** (rva `0x58BE0`, L90265): return codes
  `0=ok, 1=bad args, 2=AllocSendInfo failed, 3=destroying, 5=WSASend post failed, 6=disconnecting`.
  On success it enqueues (or immediately posts via `RequestSend`) and increments `dR1` twice
  (one reference for the queue/caller, one for the in-flight WSASend released by ProcessNetwork).

### 4.10 IO completion handling

- **`ProcessReceiveBuffer(s, bytes)`** (rva `0x59010`, L90556): guard bytes>0; TCP →
  `node->receiveDataHandler(+0x60)(s, s->receiveBuffer(+0xF0), bytes, NULL, 0)`; UDP → resolve
  source with `getnameinfo(s->outputBuffer(+0x30), s->dstAddrLen(+0xF8), host, 64, serv, 10,
  NI_NUMERICSERV)` and pass host/atoi(serv). Returns 1/0.
- **`ProcessSendBuffer(s, bytes)`** (rva `0x58E30`, L90427): runs under `s->sendInfoLock`; for each
  fully sent `send_info` from `frontSendInfo(+0x160)`: call `node->sendDataHandler(+0x68)(s, data,
  length, ip, port, param, /*result=*/1)`, pop, `FreeSendInfo`; a partially sent head just advances
  `offset`. Returns 1 if progress was made, 0 if `bytes <= 0`.
- **`ProcessNetwork(ov, ok, bytes)`** (rva `0x59120`, L90631): `s = (session*)((char*)ov + 0x20)`
  (the session pointer sits just after each 0x20-byte OVERLAPPED).
  - connect event (`ov == &s->connectEvent`): for type 1 (accept completion), if `ok` associate the
    accepted socket with IOCP (key 2) and `setsockopt(SO_UPDATE_ACCEPT_CONTEXT=0x700B,
    &node->nodeSocket, 8)`; on failure close/reject. Success resets `disconnectCount=0, dR2=0`,
    `++node->currentSessionCount`, `++dR2`, resolves peer ip/port with `getpeername` +
    `getnameinfo(...,NI_NUMERICSERV)`, calls `node->connectSessionHandler(+0x50)(s, ip, port, 1)`,
    then `RequestReceive(s)` (disconnect on failure). For type 2 (ConnectEx completion) resolve
    peer from `s->addrinfo`, free it, require `ok` and `setsockopt(SO_UPDATE_CONNECT_CONTEXT=0x7010)`,
    then the same success block. Failure paths call `connectSessionHandler(s, NULL, 0, 0)` and
    tear down the session (server also `--availableSessionCount`).
  - receive event: if `ok`, `ProcessReceiveBuffer` then `RequestReceive`; on failure or on those
    returning 0 → `DisconnectSession` + `DecreaseDisconnectReference2`.
  - send event: lock `sendInfoLock`; if `!ok`, unlock, `DisconnectSession` +
    `DecreaseDisconnectReference1`; else `ProcessSendBuffer`; if more queued sends exist,
    `RequestSend` again (keeping the in-flight dR1 reference); otherwise unlock and release the
    in-flight reference with `DecreaseDisconnectReference1`.

### 4.11 ServerTemplate / TcpNodeHandlerServerTemplate

`ServerTemplate<A,S>` derives from `IConnection` at +0 and
`TcpNodeHandlerServerTemplate<A,S>` at +0x58; +0x68 is an `AutoDestroyWrapper<TcpNode>`, +0x78
the timeout-manager handler, +0x80/+0x84 config ints (timeout period/count).  Vtable slots for
the handler subobject: `+0x00 ConnectTcpSessionHandler`, `+0x08 DisconnectTcpSessionHandler`,
`+0x10 ReceiveDataHandler`, `+0x18 SendPacketHandler`, `+0x20 DestroyTcpNodeHandler`,
`+0x30 DisconnectSessionHandler(A*,S*)`, `+0x40 GetServerName`, `+0x48 GetPacketParserHandler`,
`+0x50 GetPacketPool`.

- **`ServerTemplate<AccountServer,Session>::StartServiceW`** (rva `0xCD30`, L12152):
  `tcpNode = pool->CreateTcpServer(cfg.serverIp, cfg.port, cfg.rcvBuf, cfg.sndBuf, this)` (L12197,
  failure → error 0x47 and Beep(0x370,1000)); `tcpNode->CreateFreeTcpSession(cfg.maxSessions)`
  (L12225, error 0x4E); `new TimeoutManagerHandlerTemplate<Session>` stored at +0x78 and
  `Retain()` (L12271, failure 0x5D); log and return 0.
- **`ServerTemplate::Connect(int n)`** (rva `0xD0C0`, L12384):
  ```
  max = node->GetMaxTcpSessionCount(); avail = node->GetAvailableTcpSessionCount();
  current = node->GetCurrentTcpSessionCount(); log(max, avail, current)
  pending = avail - current;
  if (n > pending) node->ConnectTcpSession(n - pending, NULL, 0);  // post more AcceptEx
  ```
- **`ServerTemplate::KeepAlive`** (rva `0x6370`, L? folded with other instantiations):
  `timeoutHandler->CheckTimeout(m_timeoutPeriod, m_timeoutCount)`.
- **`ServerTemplate::StopService`** (rva `0xD020`, L12342): `tcpNode wrapper->Reset(NULL)`
  (calls TcpNode::Destroy → closes sockets/sessions), `timeoutHandler->Release()`, log, 0.
- **`TcpNodeHandlerServerTemplate<AccountServer,Session>::ConnectTcpSessionHandler`**
  (rva `0xC910`, L11886): ignore `result==0`; otherwise
  `s = SessionTemplate<Session>::AllocSession(ts, server->GetPacketPool(), server->GetPacketParserHandler())`;
  on failure `ts->Disconnect()`; on success `s->Retain()`, `ts->SetAppData(s)`,
  `server->timeoutHandler(+0x20)->AttachTimeout(s)` (L11934), log.
- **`DisconnectTcpSessionHandler`** (rva `0xCA40`, L11961): `s = ts->GetAppData()` (folded
  `std::deque<ChatTicketRequestMsg*>::size` ≡ `TcpSession::GetAppData`, `[rcx+0x20]`); if none,
  return; `ts->SetAppData(NULL)`; `timeoutHandler->DetachTimeout(s)`;
  `dynamic_cast<AccountServer*>(this)` → `DisconnectSessionHandler(account,s)` (vtable +0x30);
  `s->Release()`.
- **`ReceiveDataHandler`** (rva `0xCB20`, L12014): `s = ts->GetAppData()`; if none log;
  `timeoutHandler->UpdateTimeout(s)`; `if (s->ParseData(data,len) != 0) s->Disconnect()` —
  since `ParseData` returns 0 on success and -1 on malformed input/allocation failure, any
  non-zero result disconnects the session.
- **`SendPacketHandler`** (rva `0xCBE0`, L12064): scope `AutoReleaseWrapper<Packet>` around the
  `param`; logs the result if appData is absent; otherwise no action (the wrapper releases the
  Packet reference that `SendPacket` transferred).
- **`UpdateTimeout`** (rva `0xCCB0`, L12117): `s = ts->GetAppData(); timeoutHandler->UpdateTimeout(s)`.

### 4.12 SessionTemplate / PacketParserHandlerTemplate / SendPacket

- **`SessionTemplate<Session>::AllocSession(ts,pool,handler)`** (rva `0xD8C0`, L12880):
  `if (!ts || !pool || !handler) return NULL; p = PacketParser::Create(2, handler, pool);
  if (!p) return NULL; s = new Session(0x2D0); if (!s) { p->Destroy(); return NULL; }
  s->Session::Session(ts, p); p->SetAppData(s); return s;`.
- **`SessionTemplate<Session>` ctor/dtor** (rva `0x48C30`/`0x48CB0`, L73028/L73059): `Timeout`
  at +0, `ReferenceCount` at +0x28 (initial refcount 0 — caller must Retain), TcpSession at +0x38,
  `AutoDestroyWrapper<PacketParser>` at +0x40.
- **`SessionTemplate<Session>::ParseData(data,len)`** (rva `0x32390`, L50173):
  `return ((PacketParser*)((char*)this+0x40))->ParseData(data,len)`.
- **`SessionTemplate::Disconnect`** (rva `0x4F870`, L79936): `if (this->tcpSession) tcpSession->Disconnect()`.
  `Session::Disconnect()` (rva `0x103F50`, L294082) overrides this:
  `AccountServer::Send_S2C_KICK(this, 0x391)` (L294087) then delegates to `SessionTemplate::Disconnect`.
  `Session::Disconnect(int reason)` (rva `0x103EA0`, L294028) logs the uuid/reason and delegates.
- **`SessionMng::Add`** (rva `0x103B10`, L293773): retains the Session (L293818) and inserts it into
  the uuid hash. **`SessionMng::Remove`** (rva `0x103960`, L293656): `hash->Remove(uuid)` (L293700),
  then releases the session (L293725).  `Session::Session` (rva `0x103CA0`, L293902) increments
  the global session-object count via `SessionMng::GetInstance()->IncreaseSessionObjectCount()`
  (L293963-293965); `~Session` decrements.
- **`PacketParserHandlerTemplate<Session>` ctor** (rva `0x29270`, L40970): calls the base ctor,
  installs its vtable, and creates `PacketPool::Create(0, 1)` wrapped at +8 (`AutoDestroyWrapper<PacketPool>`).
  `GetPacketPool` (rva `0xA020`, L9273) returns `[this+8]` (folded `list::size`).
  `GetPacketLength` (rva `0x37F90`, L56035) = `(int16_t)buf[0]`, guarding NULL parser/data/appData.
  `PacketHandler(parser, packet)` (rva `0x327D0`, L50438):
  ```cpp
  AutoReleaseWrapper<Packet> guard(packet);               // releases at scope exit
  Session* s = (Session*)parser->GetAppData();
  if (!s) return;
  s->Retain();                                            // keep alive during dispatch
  s->ProcessPacket(packet->GetPacketBuffer(), packet->GetPacketLength()); // vtable +0x18
  s->Release();
  ```
- **`SendPacket<WritePacket_W>(TcpSession*, W&, PacketPool*)`** (e.g. rva `0x6A50`, L5843):
  ```cpp
  if (!session) return false;
  int len = packetObject.GetLength();
  Packet* p = pool->AllocPacket(len); if (!p) return false;
  packetObject.Write(p->GetPacketBuffer());
  p->SetPacketLength(len);
  if (session->SendPacket(p) != 0) { p->Release(); return false; }
  return true;                                            // ref handed to completion handler
  ```

### 4.13 Hash<...> family (session/channel/directory maps)

Template parameters: `<T, KEY, BUCKETS, LOCK_COUNT, LRU_FLAG, KEY2_FLAG, KEY2_TYPE>`;
instantiations use `BUCKETS = 1,666,727` (session/channel/room) or `4,369,061` (directory),
`LOCK_COUNT = 12,000`. Layout (0x68, e.g. udts L9857): `bucket @0`, `csBucket @8`, `bucket2 @0x10`,
`csBucket2 @0x18`, `lru[2] @0x20`, `csLru @0x30`, `size @0x60`.
- **ctor** (e.g. `Hash<Channel,...>` rva `0x3AEA0`, L59049): `bucket = malloc(BUCKETS*8)` zeroed;
  `csBucket = new CriticalSectionArray(12000)`; same for `bucket2/csBucket2`; LRU heads zeroed;
  `size = 0`.
- **bucket selection**: `bucket = GetHashFunc(key) % BUCKETS` (e.g. L59285-L59290: `% 0x196EA7`).
  Secondary key uses `Data(node)->GetKey2()` and the same mod.
- **LockBucket(b)** (rva `0x5120`, L4206): `csBucket->Enter(b % 12000)`. `UnlockBucket`
  (rva `0x5150`) uses `Leave`. `LockBucket2/UnlockBucket2` use `csBucket2`.
- **Find(key,b)** (rva `0xB3D0`, L10512): `prev = FindPrev(key,b)`; if found → `Hit(node)` (LRU
  touch) and return `Data(node)`; else NULL.
- **FindAndLock(key)** (e.g. rva `0xB490`/`0x43A0`, L59423/L3346): compute bucket, `LockBucket`,
  `Find`, and **return the object with the bucket lock held**; on miss `UnlockBucket` and NULL.
  `SessionMng::FindAndLock` (rva `0x7140`) wraps this. `Directory::FindAndLock` similarly.
- **Add(key,b,bool*)** (rva `0x3D5D0`, L61494): `FindPrev`; if found, `*created=false`, return the
  existing object; else `New()` (allocates the appropriate `HashNode*` variant — sizes 0x10/0x18/
  0x20/0x28/0x30/0x38/0x40/0x48/0x58/0x60/0x130/0x138/0x140/0x148 depending on LRU/key2 flags and
  payload size; see the extracted `HashNode` layouts), `SetKey`, link at the bucket head via
  `Next(node)`, optionally `AddLru`, `InterlockedIncrement(&size)`, `*created=true`, return `Data`.
- **Remove(key)** (rva `0x3B250`, L59279): compute both buckets, find in primary, also unlink from
  the secondary bucket (`FindPrev2`, `Next2`) under `LockBucket2`, unlink from the primary bucket,
  `DeleteLru`, `Delete(node)`, `InterlockedDecrement(&size)`, return true.
- **Reclaim/Hit/DeleteLru/AddLru** implement an LRU for evicting stale nodes when the table grows.
  `SessionWrapper` (0x8, udts L11695) is the node payload for the uuid-keyed maps;
  `ScopeSession` (0x8, udts L4830) is an RAII holder: ctor(rva `0x70F0`, L?)/`SetSession` (rva
  `0x3530`) retain, dtor(rva `0x3510`)/`Release` (rva `0x3580`) release.

### 4.14 Application manager wrappers (framework-relevant entry points)

`UserCache` (0x70, L10491), `SessionMng` (0x70, L11939), `ChannelMng` (0x198, L12705),
`Directory` (0x68, L11563), `LoginReqSessionMng` (0x68, L13147) are singletons wrapping a
`Hash<...>` plus a `CriticalSectionArray`. Their common pattern:
`FindAndLock(key)` → hash bucket lock held, `AddAndLock(key, ..., bool* created)` → insert-or-find
with lock held, `Unlock(key)`/`Remove(key)` → `hash->UnlockBucket(bucket)` / `hash->Remove`.
`GetLockCount()`/`GetHashLockCount()` expose the CS-array sizes for diagnostics. Full field
layouts are reproduced verbatim in section 3.
## 5. Exact wire / stream framing rules

### 5.1 Client facing TCP packets (PacketParser)

- Every packet begins with a **little-endian signed 16-bit total length** occupying the first 2
  bytes (`PacketParserHandlerTemplate::GetPacketLength`, rva `0x37F90`, L56055-L56056:
  `mov rax,[buf]; movsx eax,word ptr [rax]`). This value is the **total** length, header included
  (`PacketParser::Create(2, handler, pool)` in `SessionTemplate::AllocSession`, L12898).
- `WritePacket_*::Write(buf)` writes that same value into the first 2 bytes from its own 4-byte
  length field (`WritePacket_A2G_PROTOCOL_VERSION::Write`, L1770-L1773:
  `movzx ecx,word ptr [packet+0]; mov word ptr [buf],cx`). Example: `A2G_PROTOCOL_VERSION`
  object = `{int length=8 @0, uint16 version=7 @4, uint32 @8}`; serialized as
  `08 00 | 07 00 | <u32>` (8 bytes total; `GetLength`, L1746).
  `S2C_JOINED_CHANNEL` uses the same prefix followed by `u16 @2, u64 @4, u32 @12, u64 @16,
  u16 @24, [u16 len][UTF-16 chars] ...` (L34015).
- Reassembly: `PacketParser::ParseData` (L87254) accepts multiple packets and partial packets per
  WSARecv. It copies at most `total - offset` bytes into the pooled Packet, calls
  `PacketHandler` when the packet is complete, and returns 0 on success / -1 on error.
  A trailing fragment shorter than the 2-byte header is kept in `packetHeader_` with
  `packetOffset_`; a complete header with an incomplete body is kept in `packet_`.
  `total < 2` or `AllocPacket` failure ⇒ `-1` (the higher layer disconnects the session).
- Per-packet ownership: `ParseData` hands one Packet reference (refcount 1) to
  `PacketHandler`, which uses `AutoReleaseWrapper<Packet>` so it is always released after
  `Session::ProcessPacket`.

### 5.2 Webgate / NP stream (NpPacketParser)

This is **not** a length-prefixed protocol: it is a byte stream cut at message delimiters.

1. The parser prefers, at each scan position, in this order:
   - `\r\n\r\n` (CR LF CR LF) → header section; the four bytes are zeroed and excluded from the
     message; mode = `PARSE_HEADER`.
   - case-insensitive `</Reply>` (8 bytes) → mode = `PARSE_CONTENTS`; body pointer = tag + 9
     (skips one following byte, typically `\n`).
   - case-insensitive `</Message>` (10 bytes) → body pointer = tag + 11.
   - `}` (0x7D) → body pointer = byte + 1; the `}` **is** included in the emitted segment.
2. Exactly one segment is emitted per recognized delimiter: a Packet is allocated with the byte
   count `[begin, mark)`, copied, `SetPacketLength`, then dispatched:
   - `PARSE_HEADER` → `ParseHeader`: HTTP-like first line (`POST <uri>`, `GET`, `HTTP`, `STS`)
     plus `s:`, `t:`, `l:`, `Content-Length:` headers → `HeaderInfo` and parser fields at
     +0x20/+0x24/+0x28.
   - `PARSE_CONTENTS` → `ParseContents`: only if the segment starts with `{` or `<`; calls
     `HandleResponse(int,int,char*,int)` (state 2) or `HandleRequest(char*,uint,char*,int)`
     (state 1) on the handler.
3. If no delimiter appears before the end of the received chunk, the trailing bytes are stored in
   `m_prevPacket` (+0x30) and prepended to the next `ParseData` call. `Reset()` drops them.
4. The NP client (`NpClientTemplate<WebGateClient>`) uses its own `PacketPool::Create(0,1)`,
   a TCP client node bound to `0.0.0.0:<configured port>` and a `NpPacketParser` at +0x50.

## 6. Threading / concurrency model (summary)

| Thread(s) | Work | Synchronization |
|---|---|---|
| Main loop (1) | `PeriodicTimer::Wait(period)`, stop-flag/event checks, `Manager.Connect()`, `Manager.KeepAlive()`, virtual `KeepAlive()` | single-threaded; reads shared state under ConnectionManager lock |
| IOCP worker pool(s) (config `maxThreads`/`maxIocpThreads`) | `GetQueuedCompletionStatus`: key 1 = injected `io_task`, key 2 = socket IO (`ProcessNetwork`) | one IOCP per pool; at most `NumberOfConcurrentThreads` runnable GQCS consumers |
| Application/worker threads (e.g. webgate client pools) | requests posted as `io_task`s with completion key 1 | `io_task_queue` locks + `PostQueuedCompletionStatus` |

Locks/atomics used per object:
- `node.freeSendInfoLock` (CS) protects the `send_info` freelist.
- `session.sendInfoLock` (CS) protects the send queue during `SendDataTo`, `ProcessSendBuffer`,
  `DecreaseDisconnectReference2` and `ProcessNetwork` send completion.
- `TcpNode.tcpSessionLock_` (CS) protects the active/free TcpSession lists and count.
- `TimeoutManager.lock` (CS) protects the FIFO timeout list; handlers are called **under** this lock
  (so handler must not call back into the manager recursively without care).
- `Hash.csBucket/csBucket2` (12,000 CS each) protect 1,666,727/4,369,061 buckets;
  `FindAndLock` leaves the bucket locked for the caller until `Unlock`.
- `CriticalSection`/`ScopeLock`/`SimpleLock` are thin RAII wrappers around `_RTL_CRITICAL_SECTION`.
- All session/node counters (`referenceCount_`, `destroyCount`, `destroyReference`,
  `disconnectCount`, `disconnectReference1/2`, `maxSessionCount`, pool refcounts) are manipulated
  with `Interlocked*` and follow the -1 sentinel convention: a count is "released" when the
  decrement result is `-1` (i.e. it started at 0), while a count of 0 still means one live holder.
- `Session`/`ReferenceCount` uses a plain positive refcount (Retain/Release, delete at 0).

## 7. Fidelity checklist / gotchas for reimplementation

1. **Sign-extended length**: `movsx eax,word` means lengths >= 0x8000 are negative and rejected;
   do not treat the field as unsigned.
2. **PacketPool(0,1)** is the only instantiation here: every `AllocPacket(n)` allocates a new
   buffer of exactly `n`, every `FreePacket` deletes it. Pooled reuse of differently-sized
   packets in other configurations would be unsafe (buffer length is taken from the first
   allocation) — do not generalize without adding per-slot size checks.
3. **Server accept "free list"**: accepted `TcpSession`s remain in `TcpNode`'s free list for their
   whole lifetime (ConnectSessionHandler re-adds them with `result=1`); `freeTcpSessionCount_`
   therefore counts both idle and live sessions. `ServerTemplate::Connect(n)` tops up outstanding
   AcceptEx to `n` using `availableSessionCount - currentSessionCount`.
4. **Client connect bind**: `RequestTcpConnect` binds to `node_config.srcIp:srcPort` *before*
   `ConnectEx`; `srcPort` also participates in the `ConnectSession` guard
   `port != node->srcPort && availableSessionCount > 1 → 4`. A faithful client node needs
   `SO_REUSEADDR` on each outgoing socket.
5. **IOCP association**: only listen sockets and completed accepted sockets (and client sockets
   before ConnectEx) are associated with the port, with completion key **2**. Key **1** is for
   `io_task`s with a NULL overlapped; key **0** (NULL overlapped) is the thread shutdown signal.
6. **One outstanding recv per session**: `RequestReceive` is called once on connect and again
   after each successful receive completion; never post two.
7. **Send path refcount**: `SendPacket<T>` transfers one Packet ref into `TcpSession::SendPacket`
   → `SendDataTo`; `ProcessSendBuffer` calls `sendDataHandler(...,result=1)` (which releases the
   Packet via `AutoReleaseWrapper`), while `DecreaseDisconnectReference2` flushes queued sends with
   `result=0` (also releasing). Missing either path leaks packets; calling both double-frees.
8. **Reference-count sentinel -1**: engine session/node destruction triggers on decrement to `-1`,
   not 0; this is deliberate and must be preserved.
9. **Timeout handler under lock**: `CheckTimeout` invokes `TimeoutHandler` while holding the
   timeout list lock; it detaches the session first. Keep handler work short and non-reentrant.
10. **ICF folding**: many identical template instantiations share code (e.g. all
    `PacketParserHandlerTemplate<X>::GetPacketLength` share rva `0x37F90`; all
    `TcpNodeHandlerServerTemplate<X>::UpdateTimeout` share `0xCCB0`). Symbols in the disassembly
    therefore do not always identify which instantiation is executing; use the call site/vtable.

## Appendix A — Framework function/rva index (key entries)

```
rva      len   function                                              disasm line
0x55c00  0x3b  Packet::InitPacket                                     L86733
0x55c40  0x20  Packet::Release                                        L86753
0x55c60  0xf8  PacketPool::InitPacketPool                             L86764
0x55d60  0x106 PacketPool::DeinitPacketPool                           L86836
0x55e70  0x8c  PacketPool::Create                                     L86909
0x55f00  0x41  PacketPool::Destroy                                    L86955
0x55f50  0x125 PacketPool::AllocPacket                               L86978
0x56080  0xe4  PacketPool::FreePacket                                L87066
0x56170  0x44  PacketParser::InitPacketParser                        L87130
0x561c0  0xa3  PacketParser::Create                                  L87154
0x56270  0x54  PacketParser::Destroy                                 L87205
0x562d0  0x40  PacketParser::ResetParser                             L87232
0x56310  0x24f PacketParser::ParseData                              L87254
0x565e0  0x4a  TimeoutManager::Create                                L87476
0x56680  0x88  TimeoutManager::AttachTimeout                         L87522
0x56710  0x8e  TimeoutManager::DetachTimeout                         L87564
0x567a0  0xc5  TimeoutManager::UpdateTimeout                         L87608
0x56870  0x91  TimeoutManager::CheckTimeout                          L87667
0x56900  0x45  TcpNode::TcpNode                                      L87711
0x56950  0x146 TcpNode::Destroy                                      L87733
0x56aa0  0x384 TcpNode::CreateFreeTcpSession                         L87828
0x56e30  0x125 TcpNode::ConnectTcpSession(ip,port,appData)           L88086
0x56fe0  0xae  TcpNode::ConnectSessionHandler                        L88214
0x57090  0x9d  TcpNode::DisconnectSessionHandler                     L88265
0x57130  0x3d  TcpNode::ReceiveDataHandler                           L88310
0x57170  0x40  TcpNode::SendDataHandler                              L88331
0x571b0  0xf5  TcpNode::DestroySessionHandler                        L88351
0x572b0  0x3f  TcpNode::DestroyNodeHandler                           L88420
0x57350  0x3b  TcpSession::InitSession                               L88478
0x57390  0x6b  TcpSession::SetDstAddr                                L88498
0x57420  0x27  TcpSession::Disconnect                                L88543
0x57450  0x62  TcpSession::SendPacket                                L88558
0x574c0  0x6b  IoThreadPool::Create                                  L88592
0x57540  0x16e IoThreadPool::Destroy                                 L88631
0x576b0  0x10c IoThreadPool::CreateTcpServer                         L88732
0x57840  0x10c IoThreadPool::CreateTcpClient                         L88845
0x579d0  0x4a  Framework::Init                                       L88957
0x57a20  0x20  Framework::Deinit                                     L88980
0x57a40  0x68  PeriodicTimer::Create                                 L88987
0x57ae0  0x9b  PeriodicTimer::Start                                  L89036
0x57b80  0x2d  PeriodicTimer::Wait                                   L89083
0x57bb0  0xc4  ClearFreeSendInfo                                     L89100
0x57ce0  0x36  AllocSendInfo                                         L89179
0x57dd0  0xb9  AllocSession                                          L89246
0x57e90  0xcd  SetSocketOption                                       L89301
0x57f60  0x8a  CreateTcpSocket                                       L89360
0x57ff0  0x2a  DestroySocket                                         L89401
0x58030  0x13c RequestSend                                           L89422
0x58220  0x144 RequestReceive                                        L89567
0x58380  0x24d RequestTcpConnect                                     L89663
0x585e0  0x7c  RequestTcpAccept                                      L89829
0x58660  0xcc  RequestUdpBind                                        L89865
0x58760  0xa3  RequestTcpListen                                      L89934
0x58860  0x77  DecreaseMaxSessionCount                               L90005
0x588e0  0x48  DecreaseDestroyReference                              L90044
0x58930  0x2f6 DecreaseDisconnectReference2                          L90070
0x58b80  0x5d  DecreaseDisconnectReference1                          L90232
0x58be0  0x24f SendDataTo                                            L90265
0x58e30  0x11d ProcessSendBuffer                                     L90427
0x59010  0xac  ProcessReceiveBuffer                                  L90556
0x59120  0x2f6 ProcessNetwork                                        L90631
0x59550  0x19a CreateNode                                            L90921
0x596f0  0x6b  DestroySession                                         L91044
0x59760  0x16d ConnectSession                                        L91083
0x599d0  0x28  DisconnectSession                                      L91256
0x59a00  0x55  ProcessIoTask                                         L91271
0x59ad0  0x76  IoThreadProc                                          L91329
0x59b50  0x1d6 CreateIoThreadPool                                    L91366
0x59cf0  0x168 DestroyIoThreadPool                                   L91485
0x59e60  0x35  SelectSocket                                          L91589
0x1d10   0x72  NpPacketParser::NpPacketParser                        L815
0x1db0   0x47  NpPacketParser::HeaderInfo::HeaderInfo                L852
0x1e00   0x42  NpPacketParser::HeaderInfo::Clear                     L871
0xfef70  0x86  NpPacketParser::Create                                L288324
0xfef10  0x4e  NpPacketParser::Destroy                               L288286
0xff000  0x5ed NpPacketParser::ParseData                             L288366
0xfe9d0  0xd6  NpPacketParser::ParseContents                         L287949
0xfeab0  0x44f NpPacketParser::ParseHeader                           L288013
0xff600  0x5d  NpPacketParser::Reset                                 L288754
0x29270  0x49  PacketParserHandlerTemplate<Session>::ctor            L40970
0x37f90  0x53  ...::GetPacketLength                                   L56035
0x327d0  0xe1  ...::PacketHandler                                     L50438
0x48c30  0x7b  SessionTemplate<Session>::ctor                         L73028
0xd8c0   0x117 SessionTemplate<Session>::AllocSession                L12880
0x32390  0x3b  SessionTemplate<Session>::ParseData                   L50173
0xc910   0x12e TcpNodeHandlerServerTemplate<A,S>::ConnectHandler     L11886
0xca40   0xd1  ...::DisconnectSessionHandler                          L11961
0xcb20   0xbe  ...::ReceiveDataHandler                               L12014
0xcbe0   0xce  ...::SendPacketHandler                                L12064
0xccb0   0x7f  ...::UpdateTimeout                                     L12117
0xcd30   0x2ea ServerTemplate<A,S>::StartServiceW                    L12152
0xd020   0x96  ServerTemplate::StopService                           L12342
0xd0c0   0x109 ServerTemplate::Connect                               L12384
0xeda0   0xa4  TimeoutManagerHandlerTemplate<Session>::ctor           L14201
0xeea0   0xba  ...::TimeoutHandler                                    L14267
0xef60   0x57  ...::AttachTimeout                                     L14315
0x6810   0x57  ...::DetachTimeout                                     L5703
0x103280 0x155 ServerFramework::Init                                 L293169
0x102d90 0x117 ServerFramework::MainLoop                             L292778
0x102fa0 0xc6  ServerFramework::StartServer                          L292938
0x1030e0 0x18b ServerFramework::StopServer                           L293042
0x101ad0 0xc8  ConnectionManager::Connect                            L291419
0x101910 0x1ac ConnectionManager::KeepAlive                          L291296
0x3aea0  0x1a7 Hash<Channel,...>::Hash                               L59049
0xb3d0   0x6c  Hash<Channel,...>::Find                                L10512
0x3d5d0  0x20c Hash<Room,...>::Add                                   L61494
0x3b250  0x2a9 Hash<Room,...>::Remove                                L59279
0x3b490  0xdf  Hash<Room,...>::FindAndLock                           L59423
0x43a0   0xfa  Hash<SessionWrapper,...>::FindAndLock                 L3346
0x5120   0x30  Hash::LockBucket                                       L4206
0x103b10 0xf2  SessionMng::Add                                       L293773
0x103960 0x1a9 SessionMng::Remove                                    L293656
0x103ca0 0x1f7 Session::Session                                      L293902
0x103ea0 0xa7  Session::Disconnect(int)                              L294028
0x103f50 0x27  Session::Disconnect()                                 L294082
0xc9de0  0x12  ReferenceCount::Retain                                L227286
0xc9d70  0x68  ReferenceCount::Release                               L227250
```
