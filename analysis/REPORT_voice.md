# ChannelChattingServer — Voice-chat request handlers (`REPORT_voice.md`)

Scope: the **7 C2S voice handlers** in `ChattingPacketParserHandler` and the `RelayClientAgent` / `JobMng` / `Room` code they reach. Everything else (login, channels, chat, GM) is covered in `REPORT_chatlogic.md` and is deliberately not repeated here.

Sources: `disasm_readable.txt` (symbolized, line numbers below are `Lnnn`), `pdb_dump/functions.txt` (signatures/RVAs), `pdb_dump/udts.txt` (layouts with real PDB offsets), `strings_with_rva.txt` (log text). Write-only deliverable: this file.

**Symbolization warning.** The disassembly was produced with ICF-folded public symbols, so several calls are *mislabeled*: `ReadPacket_C2S_GET_SIGNATURE_KEY_RANGE::Read` is really `ReadPacket_C2S_STOP_VOICECHAT::Read` (rva `0x27110`), `WritePacket_S2C_GM_LOGIN_RESULT::~...` is the trivial dtor of any voice `WritePacket`, `std::list<…>::size` at rva `0x2CA0` is `ncUuid::GetUserId()`, `std::_Mynode` at rva `0x48780` is `ncUuid::GetServerId()`, `ConnectionManager::Unlock`/`JobMng::Lock` are `LeaveCriticalSection`/`EnterCriticalSection`, `SessionMng::IncreaseSessionObjectCount` is `RoomMng::IncrementActived`. Every such name below was checked against the RVA in `functions.txt`. The `udts.txt` offsets come from `Sym::get_offset(LocIsThisRel)` and are authoritative.

**Second warning.** The four `OnRelayAdm*` callbacks are entered with `this` = the `RelayClientListener` *base subobject* (`RelayClientAgent* + 8`); member accesses use `(PDB offset − 8)` and the real agent pointer is produced with `sub rax,8` (e.g. `L224141`, `L222806`). This is why `[this+0x50]` in a callback is `m_jobMng` while `[this+0x40]` is `m_relayClient`.

---

## 1. Architecture in one page

```
C2S handler (AccountServer IO thread)
  ReadPacket_C2S_*::Read(buf)             exact-length validation
  -> RelayClientAgent::<STATIC>(reqUser=session->uuid, msgIndex, channelId, …)
       -> GetRelayAgent(channelId, count&, agent&)   agent = s_p2pAgent|s_relayAgent[channelId % count]
       -> if (agent->m_connected == 0) return 0x348
       -> agent-><instance method>                   validating under ChannelMng/RoomMng locks
            -> JobMng::GetJobId(…)                   Job{jobId, msgIndex, reqUser, channelId, reqType, reqTime, …}
            -> m_relayClient->IRelayClient::*        sends admin request to the relay DLL, returns bool ("queued")
            -> return 0                            **no client answer yet**
  -> if ret != 0: Send_S2C_*_RESULT(session, …, ret)

Relay TCP thread: ReceiveDataHandler -> IRelayClient::OnReceive -> RelayClientImpl::_HandleRA*
  -> RelayClientListener::OnRelayAdm* (callbacks below)
       -> JobMng::Find(jobId) / Remove(jobId)
       -> mutate Channel/Job/Room/MemberInfo
       -> AccountServer::Send_S2C_*_RESULT (to requester) and/or AccountServer::Broadcast* (to other channel members)

CheckJobTimeout thread (1 s tick): JobMng::CheckTimeout() -> pending jobs older than
  s_responseTimeout*1000 ms are erased and answered with 0x349 (reqType 1..4 only).
On relay disconnect: JobMng::RemoveAll() -> 0x348 for pending jobs; PopReqAll() -> 0x348 for queued STARTs.
```

`IRelayClient` is a statically linked implementation (`RelayClientImpl`, `IRelayClient::Alloc` rva `0x52A60`, `L83132-83175`; `Release` rva `0x52B00`, `L83177-83185`); `JobMng` (80 bytes) holds `std::map<uint32,Job> m_jobMap +0x00`, `uint32 m_jobIdSeq +0x20`, `CRITICAL_SECTION m_jobLock +0x28`. `RoomMng` holds `Hash<Room>` with *two* keys: `Room::m_channelId` (primary) and `Room::m_roomId` (secondary, relay-assigned).

---

## 2. Common handler skeleton (all 7)

`int ChattingPacketParserHandler::Recv_C2S_X(Session* s, int unusedMsgIndex, char* buf)`

1. Copies `s->uuid` (Session `+0x58`) to a local and calls `LogC2SRecv(buf, uuid, L"<label>")` (`L240820-240834` etc.).
2. Constructs the packet object (ctor only sets `_type` / zeroes fields) and calls `pkt.Read(buf)` (`L240843`, `L246550`, `L250079`, `L239632`, `L375`, `L250375`, `L250573`).
3. `Read` reads `u16 _length, u16 _type, u16 _seq`, then the body fields, then returns **`cursor == buf + _length`** (`L37931-37945`). `false` also if `buf == NULL`. There is no bounds check *before* reading. On false: `LOG(4, L"Failed to read packet(type:%d)", *(u16*)(buf+2))` and **`return 1` — no S2C answer**.
4. `ncUuid::GetHexString(0x40, hex)` and a level-9 request log (strings in §9).
5. Calls one `RelayClientAgent` static. If the return is non-zero, sends `Send_S2C_*_RESULT` carrying that code. **`return 0`** on all parse-success paths (including error results).

Packet wire layouts from `udts.txt` (all little-endian; `_length` counts the 6-byte header `{u16 length,u16 type,u16 seq}`; `_seq` is read into the packet object but never used):

| C2S | rva / Read rva | body fields (offset in packet object) | total `_length` |
|---|---|---|---|
| `0x4901 ACTIVATE_VOICECHAT` | `0xD5A70` / `0x26230` | `u32 msgIndex +0xC; u32 channelId +0x10; u8 transportType +0x14; u32 maxSpeaker +0x18; u8 muteType +0x1C` | `0x14` |
| `0x4904 DEACTIVATE_VOICECHAT` | `0xDA9E0` / `0x27110` | `u32 msgIndex +0xC; u32 channelId +0x10` | `0x0E` |
| `0x4907 START_VOICECHAT` | `0xD5090` / `0x27110` | same as DEACTIVATE | `0x0E` |
| `0x4910 STOP_VOICECHAT` | `0xD49F0` / `0x27110` | same as DEACTIVATE | `0x0E` |
| `0x4913 MUTE_USER` | `0xDE290` / `0x27470` | `u32 msgIndex +0xC; u32 channelId +0x10; u64 gameUserId +0x18` | `0x16` |
| `0x4916 UNMUTE_USER` | `0xDDFD0` / `0x27470` | same as MUTE | `0x16` |
| `0x4919 CHANGE_VOICECHAT_PROPERTY` | `0xDDBB0` / `0x27750` | `u32 msgIndex +0xC; u32 channelId +0x10; u32 maxSpeaker +0x14; u8 muteType +0x18; u8 propertyFlag +0x19` | `0x14` |

`MUTE_USER`/`UNMUTE_USER` share `ReadPacket_C2S_UNMUTE_USER::Read` (same body layout, different `_type` set by the ctor). Note the 2nd handler argument (`int`) is stored on the stack but **never used** in any of the 7 handlers: `msgIndex` always comes from the packet body.

---

## 3. Per-handler analysis

### 3.1 `Recv_C2S_ACTIVATE_VOICECHAT` (type `0x4901`, rva `0x000D5A70`, disasm `L240804–241070`)

Packet fields: `{msgIndex +0xC, channelId +0x10, transportType(u8) +0x14, maxSpeaker +0x18, muteType(u8) +0x1C}` (20 bytes).
Labels/logs: `L240828` `W "Activate Voice Chat"`; `L240856` `W "Failed to read packet(type:%d)"`; clamp logs `L240918`, `L240967`, `L240998`; final request log `L240998-241001`.

```c++
int Recv_C2S_ACTIVATE_VOICECHAT(Session* s, int /*ignored*/, char* buf)
{
    ReadPacket_C2S_ACTIVATE_VOICECHAT p;                       // L240835-240843
    if (!p.Read(buf)) { LOG(4, L"Failed to read packet(type:%d)", p._type); return 1; }

    uint32 limit = 0;                                          // L240878
    if (ChannelMng* c = ChannelMng::GetInstance()) {            // L240880-240894
        Channel* ch = c->FindAndLock(p.channelId);
        if (ch) limit = ch->maxMember;                          // u16 @Channel+0x8C
        c->Unlock(p.channelId);
    }
    LOG(9, L"Recv_C2S_ACTIVATE_VOICECHAT :channelMaxMemberCount(%d)", limit);  // L240910
    uint32 cap = AccountServer::GetChannelMaxSpeakerLimit();    // default 24, L240925
    if (p.maxSpeaker > limit) {                                // unsigned jbe, L240930
        LOG(8, L"Recv_C2S_ACTIVATE_VOICECHAT :input maxSpeaker(%d) / channelMaxMemberCount(%d)", p.maxSpeaker, limit);
        p.maxSpeaker = limit;                                   // L240951
    }
    if (p.maxSpeaker > cap) {                                  // L240955
        LOG(8, L"Recv_C2S_ACTIVATE_VOICECHAT :input maxSpeaker(%d) / config maxSpeaker(%d)", p.maxSpeaker, cap);
        p.maxSpeaker = cap;                                     // L240976
    }
    LOG(8, L"Recv_C2S_ACTIVATE_VOICECHAT :uuid(%s),msgIndex(%u),channelId(%u),transportType(%d),maxSpeaker(%d),muteType(%d)",
        hex(s->uuid), p.msgIndex, p.channelId, p.transportType, p.maxSpeaker, p.muteType); // L240978-241001

    int ret = RelayClientAgent::ACTIVATE_VOICECHAT(s->uuid, p.msgIndex, p.channelId,
                                                   p.transportType, p.maxSpeaker, p.muteType); // L241028
    if (ret != 0)
        Send_S2C_ACTIVATE_VOICECHAT_RESULT(s, p.msgIndex, p.channelId, ret,
                                           p.transportType, p.maxSpeaker, p.muteType);        // L241054
    return 0;
}
```

`Send_S2C_ACTIVATE_VOICECHAT_RESULT` overload used: `ChattingPacketParserHandler::Send_S2C_ACTIVATE_VOICECHAT_RESULT(Session*, int msgIndex, uint channelId, uint result, int transportType, uint maxSpeaker, int muteType)` (rva `0xD5850`, `L240649`). Its field stores at `L240667-240685` confirm that order. Result packet `WritePacket_S2C_ACTIVATE_VOICECHAT_RESULT` = `{u32 msgIndex, u32 channelId, u32 result, u8 transportType, u32 maxSpeaker, u8 muteType}` (`udts.txt:11631`, type `0x4902`).

**Relay path.** `RelayClientAgent::ACTIVATE_VOICECHAT` (rva `0xC2FB0`, `L219494-219644`) picks the pool by `transportType`: `1` → `s_p2pAgent`, `2` → `s_relayAgent`, other → `0x34A` ("Invalid transport type(1:p2p 2:relay) %d", rva `0x123060`). Agent index = `channelId % count` (`L219531`, `L219566`); pool empty → `0x342`; `agent == NULL` → `0x342` ("relayAgent is null", `0x1230C0`); `agent->m_connected == 0` → `0x348` ("RelayClientAgent's count is zero.", `0x122FC0`/`0x123010`). Else calls the private instance method.

`RelayClientAgent::ActivateVoicechat(int msgIndex, ncUuid user, uint channelId, int transportType, uint maxSpeaker, int muteType)` (rva `0xC2AF0`, `L219181-219485`):

```c++
Channel* ch = ChannelMng::FindAndLock(channelId);
if (!ch) { LOG(6,L"Invalid channel :channelId(%u)",channelId); return 0x2BC; }        // L219204-219221
if (ch->opId != user) { LOG(6,L"Not operator of channel :channelId(%u),userId(%s)",...); Unlock(); return 0x2C6; } // L219227-219258
if (ch->voiceState != 0) { LOG(6,L"Already activated channel :channelId(%u)",...); Unlock(); return 0x33E; }        // L219260-282
if (transportType == 2) ch->flags |= 0x40;     // relay-transport marker, L219283-290
ch->voiceState = 1;                            // "activation pending", L219292
Unlock();
uint jobId = m_jobMng->GetJobId(user, msgIndex, channelId, 1 /*CREATE*/,
                                transportType, maxSpeaker, muteType);                // L219325
if (jobId == 0) {                              // job-map insert failed
    ch = FindAndLock(channelId); if (ch) { ch->voiceState=0; ch->flags &= ~0x40; } Unlock();
    return 0xFFFF;
}
SessionRoomConf conf;                           // {usercount=0, userids={}, maxUserCount, timeStamp}
conf.timeStamp = GetTickCount();
ch = FindAndLock(channelId);
conf.maxUserCount = ch ? ch->maxMember : AccountServer::GetChannelMaxUserLimit();     // L219363-370
Unlock();
conf.usercount = 0;
if (m_relayClient && m_relayClient->CreateSessionRoom(jobId, &conf)) {               // vtable slot 0, L219393
    LOG(9, L"CreateSessionRoom :jobId(%u),channelId(%u)", jobId, channelId); return 0; // async
}
LOG(4, L"Request Fail :CreateSessionRoom,relayId(%d)", m_relayId);                    // L219427
JobMng::Lock(); JobMng::Remove(jobId); JobMng::Unlock();
ch = FindAndLock(channelId); if (ch) { ch->voiceState=0; ch->flags &= ~0x40; } Unlock();
return 0x346;                                  // L219467
```

`CreateSessionRoom` is `IRelayClient::CreateSessionRoom(uint roomId, const SessionRoomConf&)`, which calls `RelayClientImpl::SendARCreateRoomReq(roomId=jobId, conf.maxUserCount, conf.timeStamp, conf.usercount, conf.userids)` and unconditionally returns `true` (`L84426-84436`). Therefore the request is always asynchronous; the real answer arrives in `OnRelayAdmRoomCreateRes`.

**Completion:** `OnRelayAdmRoomCreateRes(uint jobId, uint result, uint roomId, uint f4, vector<SessionUserInfo>& users)` (rva `0xC6F10`, `L223986-224883`):

* `LOG(9, L"OnCreateRes :jobId(%u),result(%u),roomid(%u)", jobId, result, roomId)`.
* `JobMng::Find(jobId)`; not found → `LOG(4, L"Invalid job :jobId(%u)")` and return. Otherwise copy the `Job`, `Remove(jobId)`, unlock.
* Split on **`Job::m_msgIndex != 0`** (`L224073`): non-zero = user ACTIVATE; zero = system re-create.

User ACTIVATE path (`L224400+`):
* `result != 0`: reset `ch->voiceState=0`, `flags &= ~0x40`; `Send_S2C_ACTIVATE_VOICECHAT_RESULT(reqUser, msgIndex, channelId, 0x384+result, job.transportType, 0, 0)`; no broadcast. (`L224447-224461`)
* `result == 0`: `RoomMng::AddAndLock(channelId, roomId, &added)` (`L224467`). On failure due to a colliding secondary key, it removes the old room (found with `FindAndLock2(roomId)`), `PopReq(oldRoomId,false)`, deactivates the old channel with `BroadcastVoicechatDeactivated(oldChannelId, ncUuid(0,0), 0xFFFF)`, then retries; log strings `0x1242C0` / `0x124310`. On final failure the result is `0xFFFF`.
* The new `Room` gets `m_channelId=channelId`, `m_transportType=job.transportType`, `m_maxSpeaker=(u16)job.maxSpeaker`, `m_muteType=job.muteType` (`L224560-224575`, `L224675-224690`). Log `0x124370`/`0x1244B0` `W "Voicechat Activated :channelId(%u),relayId(%d),roomId(%u)"`.
* `ch->voiceState = 2` when the channel still exists (`L224748`); if the channel vanished, the room is removed and result becomes `0x2BC`.
* Final result: `Send_S2C_ACTIVATE_VOICECHAT_RESULT(reqUser, msgIndex, channelId, result, job.transportType, job.maxSpeaker, job.muteType)` (`L224797`/`L224818`). If that send fails (session gone, `ret != 0`), roll back `voiceState=0`, `flags &= ~0x40` and remove the room. On success broadcast: `AccountServer::BroadcastVoicechatActivated(channelId, reqUser, job.transportType, job.maxSpeaker, job.muteType)` (`L224878`) → all other members get `S2C_VOICECHAT_ACTIVATED {channelId; transportType; maxSpeaker; muteType}` (`0x0903`).

System re-create path (`L224400-224655`, `job.msgIndex == 0`): on relay error → reset channel, remove room, `PopReq(roomId,false)`, `BroadcastVoicechatDeactivated(channelId, reqUser, 0x384+result)`. On success → copy the old `Room` (fields + `m_members` map), check `room->m_deleteReq` (if set, drop), `AddAndLock(channelId, newRoomId, &added)`, set `ch->voiceState=2`, `PopReq(oldRoomId, true)` (replay queued STARTs). Missing room → `BroadcastVoicechatDeactivated(channelId, reqUser, 0xFFFF)`.

### 3.2 `Recv_C2S_DEACTIVATE_VOICECHAT` (type `0x4904`, rva `0x000DA9E0`, disasm `L246511–246650`)

Packet `{msgIndex +0xC, channelId +0x10}`; label `W "Deactivate Voice Chat"` (`0x12D2F8`); request log `0x12D4C0`.

```c++
int Recv_C2S_DEACTIVATE_VOICECHAT(Session* s, int, char* buf) {
    ReadPacket_C2S_DEACTIVATE_VOICECHAT p;                    // L246542-246550
    if (!p.Read(buf)) { LOG(4, L"Failed to read packet(type:%d)", p._type); return 1; }
    LOG(9, L"Recv_C2S_DEACTIVATE_VOICECHAT :uuid(%s),msgIndex(%u),channelId(%u)",
        hex(s->uuid), p.msgIndex, p.channelId);                // L246591
    int ret = RelayClientAgent::DEACTIVATE_VOICECHAT(s->uuid, p.msgIndex, p.channelId); // L246617
    if (ret != 0)
        Send_S2C_DEACTIVATE_VOICECHAT_RESULT(s, p.msgIndex, p.channelId, ret);          // L246634
    return 0;
}
```

Payload: `WritePacket_S2C_DEACTIVATE_VOICECHAT_RESULT {u32 msgIndex, u32 channelId, u32 result}` (`udts.txt:13625`), S2C type `0x4905`.

Relay: static `DEACTIVATE_VOICECHAT` (rva `0xC5120`, `L221922`) → `GetRelayAgent` (pool chosen by `channel->flags & 0x40`) → `m_connected` → private `DeactivateVoicechat(int,ncUuid,uint)` (rva `0xC4CE0`, `L221626-221908`):

```c++
Channel* ch = FindAndLock(channelId); if (!ch) return 0x2BC;                       // L221640-221663
if (ch->opId != user) { Unlock(); return 0x2C6; }                                   // L221665-221698
if (ch->flags == 0) { LOG(6,L"This is deactivated channel :channelId(%u)",...); Unlock(); return 0x33F; } // L221700-723
Unlock();
Room* room = m_roomMng->FindAndLock(channelId); if (!room) return 0x340;            // L221728-752
roomId = room->m_roomId; room->m_deleteReq = 1; Unlock();                            // L221753-764
jobId = GetJobId(user, msgIndex, channelId, 2 /*DESTROY*/, 1, 0, 0);                  // L221789
if (!jobId) { Room* r=FindAndLock2(roomId); if (r){r->m_deleteReq=0; Unlock(r->m_channelId);} return 0xFFFF; }
if (m_relayClient && m_relayClient->DestroySessionRoom(jobId, roomId)) {             // vtable slot 1, L221829
    LOG(9, L"DestroySessionRoom :jobId(%u),roomId(%u)", jobId, roomId); return 0;
}
LOG(4, L"Request Fail :DestroySessionRoom,relayId(%d)", m_relayId);
JobMng::Lock(); Remove(jobId); Unlock();
Room* r=FindAndLock2(roomId); if (r){r->m_deleteReq=0; Unlock(r->m_channelId);}
return 0x346;                                                                        // L221899
```

Completion `OnRelayAdmRoomDestroyRes(uint jobId, uint result, uint roomId)` (rva `0xC6A70`, `L223668-223972`): `LOG(9, L"OnDestroyRes :jobId(%u),result(%u),roomid(%u)")`. `result == 0 || result == 2` (`L223769-774`) = success: `FindAndLock2(roomId)` → `RoomMng::Remove(channelId)`, `PopReq(oldRoomId,false)`; `ch->voiceState=0`, `flags &= ~0x40`; `LOG(7, L"Voicechat Deactivated :channelId(%u),relayId(%d),roomId(%u)")`; if `job.msgIndex != 0` → `Send_S2C_DEACTIVATE_VOICECHAT_RESULT(reqUser,msgIndex,channelId,0)` and `BroadcastVoicechatDeactivated(channelId, reqUser, 0)`. Missing channel → result `0x2BC`. Other result → clear `room->m_deleteReq`, log `0x124690 W "DestroySessionRoom Fail :channelId(%u),roomId(%u),errCode(%d)"`, result `0x384+result` (`L223967`). Unknown job → `LOG(4,L"Invalid job :jobId(%u)")`, clear a stale `m_deleteReq` and return (`L223709-745`). No broadcast on failure.

### 3.3 `Recv_C2S_START_VOICECHAT` (type `0x4907`, rva `0x000D5090`, disasm `L240081–240238`)

Packet `{msgIndex +0xC, channelId +0x10}`; label `W "Start Voice Chat"` (`0x12B708`); request log `0x12D860`.

```c++
int Recv_C2S_START_VOICECHAT(Session* s, int, char* buf) {
    ReadPacket_C2S_START_VOICECHAT p;                                  // L240112-240120
    if (!p.Read(buf)) { LOG(4, L"Failed to read packet(type:%d)", p._type); return 1; }
    LOG(9, L"Recv_C2S_START_VOICECHAT :uuid(%s),msgIndex(%u),channelId(%u)",
        hex(s->uuid), p.msgIndex, p.channelId);                         // L240155-240171
    int ret = RelayClientAgent::START_VOICECHAT(s->uuid, p.msgIndex, p.channelId);  // L240189
    if (ret != 0)
        Send_S2C_START_VOICECHAT_RESULT(s, p.msgIndex, p.channelId, ret,
            NULL,0, NULL,0, NULL, 0,0,0);                                // L240222 (11 zero/NULL args)
    return 0;
}
```

The 4th argument is `result`; the three string pointers and all trailing numbers are zero on the failure path. Payload: `WritePacket_S2C_START_VOICECHAT_RESULT {u32 msgIndex; u32 channelId; u32 result; _P_StringA rendezvousServerAddr; u16 rendezvousServerPort; _P_StringA relayServerAddr; u16 relayServerPort; _P_StringA authKey; u32 roomId; u32 srcId; u8 mute}` (`udts.txt:11809`), S2C type `0x4908`.

Relay: static `START_VOICECHAT` (rva `0xC3E20`, `L220564`) → private `StartVoicechat(int,ncUuid,uint)` (rva `0xC37C0`, `L220085-220343`):

```c++
Channel* ch = FindAndLock(channelId); if (!ch) return 0x2BC;                      // L220094-117
if (ch->flags == 0) { LOG(6,L"This is deactivated channel :channelId(%u)",...); Unlock(); return 0x33F; } // L220120-142
Unlock();
Room* room = m_roomMng->FindAndLock(channelId); if (!room) return 0x340;          // L220147-171
if (room->m_isValid == 0) {              // relay room destroyed; defer until re-created
    Unlock(); PushReq(room->m_roomId, ReqInfo{msgIndex,user,channelId}); return 0; // L220180-219
}
roomId = room->m_roomId;
srcId  = m_roomMng->CreateSrcId(user);   // (InterlockedIncrement(m_srcIdSeq)) | 0x80000000, L220235
Unlock();
jobId = GetJobId(user, msgIndex, channelId, 3 /*REGISTER*/, 1, 0, 0);               // L220267
if (!jobId) return 0xFFFF;
if (m_relayClient && m_relayClient->RegisterUserInfoToSessionRoom(jobId, roomId, srcId)) { // slot 2, L220287
    LOG(9, L"RegisterUserInfoToSessionRoom :jobid(%u),roomid(%u),srcid(%u)", jobId, roomId, srcId);
    return 0;                                                                       // async
}
LOG(4, L"Request Fail :RegisterUserInfoToSessionRoom,relayId(%d)", m_relayId);
JobMng::Lock(); Remove(jobId); JobMng::Unlock(); return 0x346;                       // L220338
```

Completion `OnRelayAdmRegisterUserRes(uint jobId, uint result, uint roomId, uint srcId, uchar* authKey16)` (rva `0xC5E30`, `L222844-223652`):

* `LOG(9, L"OnRegisterUserRes :jobId(%u),result(%u),roomid(%u),srcid(%u),authKey:%s)")` (`0x124710`).
* `Find(jobId)`; missing → `LOG(4,L"Invalid job :jobId(%u)")` and return. Copy/remove job.
* `result == 0 || result == 3` = success (`L222945-950`): `FindAndLock2(roomId)`; missing → `LOG(6,L"Invalid room :channelId(%u),relayId(%d),roomId(%u)")` + START result `0x340`.
  * `MemberInfo mi{userId = job.reqUser, authKey = authKeyPtr, mute = (room->m_countSpeaker >= room->m_maxSpeaker) || (room->m_muteType != 0)}` (`L223014-223042`).
  * `room->m_members.insert({srcId, mi})` (`L223059`); key is the **relay-returned srcId**.
  * Duplicate key → unlock, issue a **system KICK** `GetJobId(ncUuid(0,0),0,channelId,0,1,0,0)` + `KickUser(jobId2, roomId, srcId)` (`L223106-223122`, log `0x1248C0 W "KickUser :jobId(%u),roomId(%u),srcId(%u) by system"`), then START result `0xFFFF` (`L223171`).
  * Success: if `mi.mute == 0` increment `m_countSpeaker`; unlock; copy `s_relayServerList[m_relayId]` into a local `RelayClientConfig`; `LOG(7, L"Voicechat Started :channelId(%u),roomId(%u),userId(%s),srcId(%u)")`; `Send_S2C_START_VOICECHAT_RESULT(reqUser,msgIndex,channelId, 0, cfg.rendezvousServerAddr, (u16)cfg.rendezvousServerPort, cfg.relayServerAddr, (u16)cfg.relayServerPort, authKey, roomId, srcId, mi.mute)` (`L223270`). If that send fails (session gone), issue the same "by system" KICK and return. Otherwise `BroadcastVoicechatStarted(channelId, reqUser, srcId, mi.mute)` (`L223356`) → `S2C_VOICECHAT_STARTED {channelId; gameUserId; srcId; mute}` (`0x0909`) to the other members.
* `result == 2 || result == 6` = "room does not exist on relay" (`L222945-946`, `L223377-382`): if room exists and `m_isValid != 0`, set `m_isValid = 0`, unlock, create a system CREATE job (`msgIndex=0, reqType=0`) + `CreateSessionRoom(jobId3, conf{timeStamp=GetTickCount(), maxUserCount=GetChannelMaxUserLimit(), usercount=0})` (`L223496-223549`), then `PushReq(roomId, ri)` so the START is replayed after re-creation. If no room: START result `0x33F` + `BroadcastVoicechatDeactivated(channelId, ncUuid(0,0), 0x384+result)`.
* Any other result → `LOG(4, L"RegisterUserInfoToSessionRoom Fail :channelId(%u),userId(%s),errCode(%d)")` + START result `0x384+result` (`L223643`).

### 3.4 `Recv_C2S_STOP_VOICECHAT` (type `0x4910`, rva `0x000D49F0`, disasm `L239593–239732`)

Packet `{msgIndex +0xC, channelId +0x10}`; label `W "Stop Voice Chat"` (`0x12B898`); request log `W "Recv_C2S_STOP_VOICECHAT :uuid(%s),msgIndex(%u),channelId(%u)"` (`0x12DC10`).

```c++
int Recv_C2S_STOP_VOICECHAT(Session* s, int, char* buf) {
    ReadPacket_C2S_STOP_VOICECHAT p;                                  // L239624-239632
    if (!p.Read(buf)) { LOG(4, L"Failed to read packet(type:%d)", p._type); return 1; }
    LOG(9, L"Recv_C2S_STOP_VOICECHAT :uuid(%s),msgIndex(%u),channelId(%u)", ...); // L239660
    int ret = RelayClientAgent::STOP_VOICECHAT(s->uuid, p.msgIndex, p.channelId);  // L239699
    if (ret != 0) Send_S2C_STOP_VOICECHAT_RESULT(s, p.msgIndex, p.channelId, ret); // L239716
    return 0;
}
```

Relay: static `STOP_VOICECHAT` (rva `0xC3D80`, `L220507`) → `GetRelayAgent` → `m_connected` → private `StopVoicechat` (rva `0xC33D0`, `L219804-220066`):

```c++
Channel* ch = FindAndLock(channelId); if (!ch) return 0x2BC; Unlock();        // L219818-846
Room* room = m_roomMng->FindAndLock(channelId); if (!room) return 0x340;       // L219847-870
roomId = room->m_roomId;
uint srcId = 0; bool found = false;
for (auto it : room->m_members)                                               // L219876-916
    if (it.second.userId == user) { srcId = it.first; found = true; break; }
if (!found) { LOG(6,L"Not member of voicechat :userId(%s)",hex(user)); Unlock(); return 0x341; } // L219935-955
Unlock();
jobId = GetJobId(user, msgIndex, channelId, 4 /*KICK*/, 1, 0, 0);              // L219986
if (!jobId) return 0xFFFF;
if (m_relayClient && m_relayClient->KickUser(jobId, roomId, srcId)) {           // slot 3, L220006
    LOG(9, L"KickUser :jobid(%u),roomid(%u),srcid(%u)", jobId, roomId, srcId); return 0;
}
LOG(4, L"Request Fail :KickUser,relayId(%d)", m_relayId);
Lock(); Remove(jobId); Unlock(); return 0x346;                                 // L220338
```

Completion `OnRelayAdmPeerKickRes(uint jobId, uint result, uint roomId, uint srcId)` (rva `0xC5940`, `L222510-222837`): `LOG(9, L"OnKickUserRes :jobid(%u),result(%u),roomid(%u),srcid(%u)")`. `Find(jobId)`; missing → `LOG(4,L"Invalid job :jobId(%u)")`. `result == 0 || result == 5` (`L222605-610`): `FindAndLock2(roomId)`, missing → **STOP** result `0x340`; else `Room::KickUser(srcId)` (`L222657`) which erases `m_members[srcId]` and decrements `m_countSpeaker` if that member was unmuted; unlock; `LOG(7, L"Voicechat Stopped :channelId(%u),roomId(%u),userId(%s),srcId(%u)")`; if `job.msgIndex != 0` → `Send_S2C_STOP_VOICECHAT_RESULT(reqUser,msgIndex,channelId,0)` + `BroadcastVoicechatStopped(channelId, reqUser)` (`L222699`, L222710). Other results → `LOG(4,L"KickUser Fail :channelId(%u),userId(%s),errCode(%d)")` and STOP result `0x384+result`; if `result == 2` additionally remove the room, `PopReq`, reset `voiceState=0`/`flags&=~0x40`, and `BroadcastVoicechatDeactivated(channelId, ncUuid(0,0), 0x384+2)` (`L222747-222828`). System kicks (`msgIndex==0`) perform only the member removal, no S2C result.

### 3.5 `Recv_C2S_MUTE_USER` (type `0x4913`, rva `0x000DE290`, disasm `L250534–250715`)

Packet `{msgIndex +0xC, channelId +0x10, gameUserId(u64) +0x18}`; label `W "Mute User"` (`0x12B8B8`); request log `L250613` `W "Recv_C2S_MUTE_USER :uuid(%s),msgIndex(%u),channelId(%u),targetId(%I64u)"` (`0x12DEE0`).

```c++
int Recv_C2S_MUTE_USER(Session* s, int, char* buf) {
    ReadPacket_C2S_MUTE_USER p;                                       // L250565-250573
    if (!p.Read(buf)) { LOG(4, L"Failed to read packet(type:%d)", p._type); return 1; }
    LOG(9, ..., hex(s->uuid), p.msgIndex, p.channelId, p.gameUserId);
    ncUuid target = ncUuid(s->uuid.GetServerId(), p.gameUserId);      // L250629-645
    int ret = RelayClientAgent::MUTE_USER(s->uuid, p.msgIndex, p.channelId, target); // L250662
    if (ret != 0)
        Send_S2C_MUTE_USER_RESULT(s, p.msgIndex, p.channelId, &target, ret);         // L250699
    return 0;
}
```

`ncUuid::GetServerId()` (rva `0x48780`, `L58605+` area) reads `Session+0x58 -> +0x00` (serverId half); `GetUserId()` (rva `0x2CA0`) reads `+0x08`. The target's `gameUserId` half is the packet's `u64`.

Relay: static `MUTE_USER` (rva `0xC8AC0`, `L225890`) → `GetRelayAgent` → `m_connected` → private `MuteUser(int,ncUuid,uint,ncUuid)` (rva `0xC8510`, `L225468-225739`) — **fully synchronous, no Job, no relay DLL call**:

```c++
Channel* ch = FindAndLock(channelId); if (!ch) return 0x2BC;                        // L225482-509
if (ch->opId != user) { Unlock(); return 0x2C6; }                                    // L225516-546
Unlock();
Room* room = m_roomMng->FindAndLock(channelId); if (!room) return 0x340;             // L225553-576
int err = room->MuteUser(target);                                                     // L225588
if (err != 0) {
  LOG(4, L"Failed to MuteUser :channelId(%u), roomId(%u), userId(%s), errCode(%d)", ...); // 0x123A70
  Unlock(); return err;                                                               // 0x343/0x341
}
LOG(7, L"User Muted :channelId(%u), roomId(%u), userId(%s), maxSpeaker(%d), countSpeaker(%d)", ...); // 0x123B00
Unlock();
if (AccountServer::Send_S2C_MUTE_USER_RESULT(user, msgIndex, channelId, target, 0) != 0) {
    Room* r = FindAndLock(channelId); if (r) { r->UnmuteUser(target); Unlock(); }     // rollback, L225684-700
    return 0;
}
AccountServer::BroadcastUserMuted(channelId, user, target);                           // L225728
return 0;
```

`Room::MuteUser(ncUuid)` (rva `0x3A290`, `L58258-58319`) linearly scans `m_members`, compares `it->second.userId`, returns `0x343` if already `mute==1`, else sets `mute=1` and decrements `m_countSpeaker` (if >0). Not found → `0x341`. `Room::UnmuteUser` (rva `0x3A380`, `L58321-58387`) returns `0x344` when already unmuted, `0x345` when `m_countSpeaker >= m_maxSpeaker`, else sets `mute=0` and increments the counter.

Result packet `WritePacket_S2C_MUTE_USER_RESULT {u32 msgIndex, u32 channelId, u64 gameUserId, u32 result}` (`udts.txt:13368`), S2C `0x4914`; the wire `gameUserId` is `target.GetUserId()` (`L239220`, folded with `std::list::size`). Broadcast packet `S2C_USER_MUTED 0x0915 {u32 channelId; u64 gameUserId}` (`udts.txt:8735`), delivered to every channel member except the requesting operator (`AccountServer::BroadcastUserMuted` rva `0xF2A80`, `L273995-274146`).

### 3.6 `Recv_C2S_UNMUTE_USER` (type `0x4916`, rva `0x000DDFD0`, disasm `L250336–250517`)

Mirror image of MUTE. Packet identical; label `W "Unmute User"` (`0x12BAA8`); log `W "Recv_C2S_UNMUTE_USER :uuid(%s),msgIndex(%u),channelId(%u),targetId(%I64u)"` (`0x12E130`). `RelayClientAgent::UNMUTE_USER` (rva `0xC89F0`, `L225822`) → `UnmuteUser` (rva `0xC8100`, `L225183-225454`): same operator check and room lookup, `room->UnmuteUser(target)` (returns `0x341/0x344/0x345`), `Send_S2C_UNMUTE_USER_RESULT(user,msgIndex,channelId,target,0)` (`L225391`), rollback via `Room::MuteUser` if the send fails (`L225415`), then `BroadcastUserUnmuted(channelId,user,target)` (`L225443`, rva `0xF2870`, `L273843-273994`). Result packet `S2C_UNMUTE_USER_RESULT 0x4917` same layout (`udts.txt:12916`); broadcast `S2C_USER_UNMUTED 0x0918` (`udts.txt:12205`). All success/error log strings are the UNMUTE analogues: `0x123CA0 W "Failed to UnmuteUser :channelId(%u), roomId(%u), userId(%s), errCode(%d)"` (`L225323`) and `0x123D80 W "User Unmuted :channelId(%u), roomId(%u), userId(%s), maxSpeaker(%d), countSpeaker(%d)"` (`L225348`). `[rsp+20h]=target` flows to the result helper exactly as in MUTE.

### 3.7 `Recv_C2S_CHANGE_VOICECHAT_PROPERTY` (type `0x4919`, rva `0x000DDBB0`, disasm `L250040–250320`)

Packet `{msgIndex +0xC, channelId +0x10, maxSpeaker +0x14, muteType(u8) +0x18, propertyFlag(u8) +0x19}`; label `W "Change VoiceChat Property"` (`0x12BB08`); logs `0x12E4A0` (request), `0x12E590` (channel limit), `0x12E610`/`0x12E6C0` (clamps), `0x12E7A0` (final).

```c++
int Recv_C2S_CHANGE_VOICECHAT_PROPERTY(Session* s, int, char* buf) {
    ReadPacket_C2S_CHANGE_VOICECHAT_PROPERTY p;                      // L250071-250079
    if (!p.Read(buf)) { LOG(4, L"Failed to read packet(type:%d)", p._type); return 1; }
    LOG(8, L"Recv_C2S_CHANGE_VOICECHAT_PROPERTY :uuid(%s),msgIndex(%u),channelId(%u),maxSpeaker(%d),muteType(%d),propertyFlag(%d)", ...); // L250114
    uint32 limit = 0;
    if (ChannelMng* c = ChannelMng::GetInstance()) {
        Channel* ch = c->FindAndLock(p.channelId); if (ch) limit = ch->maxMember;
        c->Unlock(p.channelId);
    }
    LOG(9, L"Recv_C2S_CHANGE_VOICECHAT_PROPERTY :channelMaxMemberCount(%d)", limit); // L250184
    uint32 cap = AccountServer::GetChannelMaxSpeakerLimit();
    if (p.maxSpeaker > limit) { LOG(8, L"…input maxSpeaker(%d) / channelMaxMemberCount(%d)", ...); p.maxSpeaker = limit; }
    if (p.maxSpeaker > cap)   { LOG(8, L"…input maxSpeaker(%d) / config maxSpeaker(%d)", ...); p.maxSpeaker = cap; }
    LOG(8, L"Recv_C2S_CHANGE_VOICECHAT_PROPERTY :uuid(%s),msgIndex(%u),channelId(%u),maxSpeaker(%d),muteType(%d),propertyFlag(%d)", ...); // L250261
    int ret = RelayClientAgent::CHANGE_PROPERTY(s->uuid, p.msgIndex, p.channelId,
                                                p.maxSpeaker, p.muteType, p.propertyFlag); // L250290
    if (ret != 0) Send_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT(s, p.msgIndex, ret);             // L250304
    return 0;
}
```

Result packet `WritePacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT {u32 msgIndex; u16 result}` (`udts.txt:11520`), S2C `0x4920`.

Relay: static `CHANGE_PROPERTY` (rva `0xC8920`, `L225753`) → `GetRelayAgent` → `m_connected` → `ChangeProperty(int,ncUuid,uint,uint,int,int)` (rva `0xC7CF0`, `L224897-225173`) — **synchronous, no relay call, no Job**:

```c++
Channel* ch = FindAndLock(channelId); if (!ch) return 0x2BC;                     // L224911-939
if (ch->opId != user) { Unlock(); return 0x2C6; }                                 // L224944-976
if ((propertyFlag & 1) && !(ch->flags & 0x40) && maxSpeaker > 9) {               // L224977-990
    LOG(6, L"Exceed p2p max speakers(10) :channelId(%u),userId(%s)", ...);        // 0x123EF0
    Unlock(); return 0x347;
}
Unlock();
Room* room = m_roomMng->FindAndLock(channelId); if (!room) return 0x340;          // L225003-041
uint16 oldMax = room->m_maxSpeaker; int oldMute = room->m_muteType;              // saved for rollback
if (propertyFlag & 1) {
    if (room->m_countSpeaker > maxSpeaker) {                                      // L225046-049
        LOG(4, L"Invalid maxSpeaker :channelId(%u),reqMaxSpeaker(%d),preMaxSpeaker(%d),countSpeaker(%d)", ...); // 0x123F60
        Unlock(); return 0x347;
    }
    room->m_maxSpeaker = (uint16)maxSpeaker;                                      // L225092
}
if (propertyFlag & 2) room->m_muteType = muteType;                                // L225093-101
Unlock();
if (AccountServer::Send_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT(user, msgIndex, 0) != 0) { // L225120
    room = FindAndLock(channelId);                                                // rollback
    if (room) { room->m_maxSpeaker = oldMax; room->m_muteType = oldMute; Unlock(); }
    return 0;
}
AccountServer::BroadcastVoicechatPropertyChanged(channelId, user, maxSpeaker, muteType, propertyFlag); // L225163
return 0;
```

Broadcast packet `S2C_VOICECHAT_PROPERTY_CHANGED 0x0921 {u32 channelId; u32 maxSpeaker; u8 muteType; u8 propertyFlag}` (`udts.txt:9275`), to all other channel members; `AccountServer::BroadcastVoicechatPropertyChanged` rva `0xF2660`, `L273697-273842` (returns 3 if the channel is gone).

---

## 4. Relay interface tables

### 4.1 `RelayClientAgent` methods used by the 7 handlers (full signatures from `functions.txt`)

| Method (signature) | rva / disasm | Role; args in order; return semantics |
|---|---|---|
| `static int ACTIVATE_VOICECHAT(ncUuid,int,uint,int,uint,int)` | `0xC2FB0` / `L219494` | `(reqUser, msgIndex, channelId, transportType, maxSpeaker, muteType)`; selects agent by `transportType`, checks `m_connected`, forwards. `0x34A/0x342/0x348` or instance result. |
| `private int ActivateVoicechat(int,ncUuid,uint,int,uint,int)` | `0xC2AF0` / `L219181` | `(msgIndex, reqUser, channelId, transportType, maxSpeaker, muteType)`; operator/state checks, Job type 1, `CreateSessionRoom`. |
| `static int DEACTIVATE_VOICECHAT(ncUuid,int,uint)` | `0xC5120` / `L221922` | `(reqUser, msgIndex, channelId)`; `GetRelayAgent`, `m_connected`, forwards. |
| `private int DeactivateVoicechat(int,ncUuid,uint)` | `0xC4CE0` / `L221626` | Job type 2, `DestroySessionRoom`. |
| `static int START_VOICECHAT(ncUuid,int,uint)` | `0xC3E20` / `L220564` | `(reqUser, msgIndex, channelId)`. |
| `private int StartVoicechat(int,ncUuid,uint)` | `0xC37C0` / `L220085` | Job type 3, `RegisterUserInfoToSessionRoom`; may queue in `m_reqMap`. |
| `static int STOP_VOICECHAT(ncUuid,int,uint)` | `0xC3D80` / `L220507` | `(reqUser, msgIndex, channelId)`. |
| `private int StopVoicechat(int,ncUuid,uint)` | `0xC33D0` / `L219804` | Job type 4, `KickUser`; finds srcId from `Room::m_members`. |
| `static int MUTE_USER(ncUuid,int,uint,ncUuid)` | `0xC8AC0` / `L225890` | `(reqUser, msgIndex, channelId, target)`; synchronous. |
| `private int MuteUser(int,ncUuid,uint,ncUuid)` | `0xC8510` / `L225468` | `Room::MuteUser`, RESULT, rollback, broadcast. |
| `static int UNMUTE_USER(ncUuid,int,uint,ncUuid)` | `0xC89F0` / `L225822` | mirror. |
| `private int UnmuteUser(int,ncUuid,uint,ncUuid)` | `0xC8100` / `L225183` | `Room::UnmuteUser`, RESULT, rollback, broadcast. |
| `static int CHANGE_PROPERTY(ncUuid,int,uint,uint,int,int)` | `0xC8920` / `L225753` | `(reqUser,msgIndex,channelId,maxSpeaker,muteType,propertyFlag)`; synchronous. |
| `private int ChangeProperty(int,ncUuid,uint,uint,int,int)` | `0xC7CF0` / `L224897` | local `Room` property update + broadcast. |
| `private static int GetRelayAgent(uint,int&,RelayClientAgent*&)` | `0xC2870` / `L218992` | `(channelId, count&, agent&)`; picks by `Channel::flags & 0x40`; `0x2BC/0x342/0x348`. |
| `private void PushReq(uint,ReqInfo)` | `0xC2550` / `L218762` | `(roomId, {msgId,userId,channelId})`; locked `m_reqMap[roomId]->push`. |
| `private void PopReq(uint,bool)` | `0xC5600` / `L222293` | `(roomId, replay)`; `replay=true` re-calls `StartVoicechat`, `false` answers `0x33F`. |
| `private void PopReqAll()` | `0xC5380` / `L222115` | disconnect: every queued START gets `0x348`. |
| `static uint CheckJobTimeout(void*)` | `0xC9370` / `L226513` | thread: every 1 s calls `JobMng::CheckTimeout()` on both agent pools. |
| `static uint KeepAlive(void*)` | `0xC51C0` / `L221979` | thread: reconnect agents whose `m_connected == 0`, period `s_connectTimeout*1000`. |
| `JobMng::GetJobId(ncUuid,int,uint,int,int,uint,int)` | `0x3A920` / `L58693` | `(reqUser,msgIndex,channelId,reqType,transportType,maxSpeaker,muteType)` → `jobId` or 0. `CreateJobId()` = `(InterlockedIncrement(&m_jobIdSeq)) | 0x80000000` (`L58799-58808`). |
| `JobMng::CheckTimeout()` | `0xC8B90` / `L225958` | erases jobs older than `s_responseTimeout*1000`; answers reqTypes 1..4 with `0x349`. |
| `JobMng::RemoveAll()` | `0xC8EE0` / `L226182` | disconnect: answers pending jobs with `0x348`. |
| `Room::MuteUser(ncUuid)` / `UnmuteUser(ncUuid)` / `KickUser(uint)` | `0x3A290` / `0x3A380` / `0x3A480`, `L58258/58321/58389` | local `m_members`/`m_countSpeaker` mutations, codes `0x341/0x343/0x344/0x345`. |
| `RoomMng::AddAndLock(uint,uint,bool*)` / `FindAndLock(uint)` / `FindAndLock2(uint)` / `Remove(uint)` / `Unlock(uint)` / `CreateSrcId(ncUuid)` | `0x3A6A0`/`0x3A660`/`0x3A680`/`0x3A710`/`0x3A750`/`0x3A7C0`, `L58533/58518/58524/58559/58576/58605` | primary key = channelId, secondary key = relay roomId; `CreateSrcId = (InterlockedIncrement(m_srcIdSeq))|0x80000000`. |

`GET_ROOM_INFO` (`0xC3BA0`, `L220358`), `GET_MEMBERS` (`0xC3CA0`, `L220436`) and `GET_ROOM_INDEX` (`0xC1F20`, `L218344`) are **not** called by the 7 handlers; their only callers are `ProcessJoin`'s voice resync (`L249258`, `L249287`) and `L294394`, already described in `REPORT_chatlogic.md`.

### 4.2 `IRelayClient` vtable (from `udts.txt:15841` + `RelayClientImpl`, `L84426-84455`)

| Slot | Method | Args actually passed by `RelayClientAgent` | Return test |
|---|---|---|---|
| `+0x00` (slot 0) | `virtual bool CreateSessionRoom(uint roomId, const SessionRoomConf&)` | `(jobId, &conf)`; `conf = {usercount=0, userids={}, maxUserCount=channel.maxMember or GetChannelMaxUserLimit(), timeStamp=GetTickCount()}` (`L219351-393`, `L223494-549`). `RelayClientImpl` forwards to `SendARCreateRoomReq(jobId, conf.maxUserCount, conf.timeStamp, conf.usercount, conf.userids)`. | `movzx eax,al; test eax,eax; je <fail>` (`L219394-396`, `L223549`). Always `true` in this build. |
| `+0x08` (slot 1) | `virtual bool DestroySessionRoom(uint,uint)` | `(jobId, roomId)` (`L221829`). | same (`L221830-832`). |
| `+0x10` (slot 2) | `virtual bool RegisterUserInfoToSessionRoom(uint,uint,uint)` | `(jobId, roomId, srcId)` (`L220287`). | same (`L220288-290`). |
| `+0x18` (slot 3) | `virtual bool KickUser(uint,uint,uint)` | `(jobId, roomId, srcId)` (`L220006`, `L223122`, `L223320`, `L223549`). | same (`L220007-009`). |
| `+0x20` (slot 4) | `virtual uint OnReceive(const char*,uint)` | called from `ReceiveDataHandler` (`L218320`) with the raw TCP bytes/len. | ignored |
| `+0x28` (slot 5) | scalar deleting destructor | `IRelayClient::Release` passes `edx=1` (`L83183`). | — |

Slot 0 is not a destructor because `IRelayClient`'s virtual destructor is declared *after* the five interface methods; `Release` confirms the last slot is the deleting dtor. `IRelayClient::Alloc` news a `RelayClientImpl`, stores the listener pointer at `+0x10`, a 0x2000-byte receive buffer at `+0x18` (`L83151-83164`), and `ConnectTcpSessionHandler` (`L218900-218991`) Releases/re-Allocs it and sets `m_connected = 1` on success.

### 4.3 `RelayClientListener` callbacks (what completes each Job)

| Listener vtable slot | Callback signature (from `functions.txt`) | Parameter source | What it does |
|---|---|---|---|
| `+0x10` | `OnRelayAdmRoomCreateRes(uint jobId, uint result, uint roomId, uint f4, std::vector<SessionUserInfo>&)` | relay `RA_CREATE_ROOM_RES`, parsed by `_HandleRACreateRoomRes` rva `0x52CA0` `L83300-83479`; `HandleRACreateRoomRes` `L84270-84423` calls the listener with the 4 u32s in wire order. | Completes CREATE jobs; §3.1. `f4` and `users` are **unused** by `RelayClientAgent` (`L223986-224883`). |
| `+0x18` | `OnRelayAdmRoomDestroyRes(uint jobId, uint result, uint roomId)` | `_HandleRADestroyRoomRes` rva `0x52F10`, `L83481-83548` (3 u32s). | Completes DESTROY jobs; §3.2. |
| `+0x20` | `OnRelayAdmRegisterUserRes(uint jobId, uint result, uint roomId, uint srcId, uchar* authKey)` | `_HandleRARegisterUserRes` rva `0x53000`, `L83550-83667`: 4 u32s + **16 raw bytes** copied to a stack buffer at `[rsp+4C]` and passed by pointer (`L83641-83660`). | Completes REGISTER jobs; inserts `MemberInfo`; sends START result; §3.3. |
| `+0x28` | `OnRelayAdmPeerKickRes(uint jobId, uint result, uint roomId, uint srcId)` | `_HandleRAKickUserRes` rva `0x533C0`, `L83826-83912`: 4 u32s. | Completes KICK jobs; removes member; §3.4. |
| `+0x30` | `OnRelayAdmRoomDestroyed(uint roomId)` | `_HandleRARoomIsDestroyed` rva `0x53500`, `L83914-83946`. | Marks `Room::m_isValid = 0`; if `m_deleteReq == 0` re-creates it with a system CREATE job (`L221494-221619`). |
| `+0x38`, `+0x40`, `+0x48`, `+0x50` | `OnRelayAdmPing()`, `OnRelayAdmPeerEnterRoom(uint,uint)`, `OnRelayAdmPeerLeaveRoom(uint,uint)`, `OnRelayAdmPeerEnterTimeout(uint,uint)` | `L218244-218278` | **empty stubs** (`ret`). |

---

## 5. Job lifecycle (`struct Job`, 48 bytes, `udts.txt:14986`)

`{u32 jobId +0; i32 msgIndex +4; ncUuid reqUser +8; u32 channelId +0x18; i32 reqType +0x1C; ulong reqTime +0x20; i32 transportType +0x24; u32 maxSpeaker +0x28; i32 muteType +0x2C}`. Stored in `JobMng::m_jobMap` keyed by `jobId`, guarded by `m_jobLock`. `jobId` is also the first u32 of every admin request to the relay, and the relay echoes it in the response's first field — that is how `OnRelayAdm*` finds the job. `Job::reqType` values: **1=CREATE, 2=DESTROY, 3=REGISTER, 4=KICK, 0=internal/system** (kicks caused by duplicate registration/failed result send, and room re-creations).

| reqType | Created by | Relay call | Completion (success) | Completion (failure) | Timeout / disconnect |
|---|---|---|---|---|---|
| 1 CREATE | `ActivateVoicechat` `L219325` | `CreateSessionRoom(jobId, conf)` | `OnRelayAdmRoomCreateRes` with `job.msgIndex != 0`, `result==0`: `voiceState=2`, room inserted, `ACTIVATE_RESULT 0`, `BroadcastVoicechatActivated` | same callback `result!=0` → `ACTIVATE_RESULT 0x384+result`; state reset | `CheckTimeout` → `0x349`; disconnect `RemoveAll` → `0x348` |
| 0 CREATE (system) | `OnRelayAdmRoomDestroyed` `L221576`; `OnRelayAdmRegisterUserRes` (result 2/6) `L223531` | `CreateSessionRoom(jobId, conf)` | `OnRelayAdmRoomCreateRes` with `msgIndex==0`: re-add Room (members copied), `voiceState=2`, `PopReq(oldRoomId,true)` | reset channel, `PopReq(oldRoomId,false)`, `BroadcastVoicechatDeactivated(0x384+res or 0xFFFF)` | silently erased (reqType 0 is skipped by CheckTimeout/RemoveAll) |
| 2 DESTROY | `DeactivateVoicechat` `L221789` | `DestroySessionRoom(jobId, roomId)` | `OnRelayAdmRoomDestroyRes` result 0/2: remove Room, `voiceState=0`, `m_deleteReq=0`, `DEACTIVATE_RESULT 0`, broadcast cause 0 | other → `0x384+result`, clear `m_deleteReq` | `0x349` / `0x348` |
| 3 REGISTER | `StartVoicechat` `L220267` or replayed from `m_reqMap` by `PopReq(id,true)` `L222418` | `RegisterUserInfoToSessionRoom(jobId, roomId, srcId)` | `OnRelayAdmRegisterUserRes` result 0/3: `MemberInfo` inserted into `Room::m_members`, `START_RESULT(…, 0, …)`, `BroadcastVoicechatStarted` | result 2/6 → mark room invalid, system re-create, `PushReq` for replay; other → `0x384+result` | `0x349` / `0x348` |
| 4 KICK | `StopVoicechat` `L219986` | `KickUser(jobId, roomId, srcId)` | `OnRelayAdmPeerKickRes` result 0/5: `Room::KickUser(srcId)`, `STOP_RESULT 0`, `BroadcastVoicechatStopped` | result 2 → room gone: remove room, `PopReq`, reset channel, `BroadcastVoicechatDeactivated`; other → `0x384+result` | `0x349` / `0x348` |
| 0 KICK (system) | `OnRelayAdmRegisterUserRes`: duplicate srcId `L223106` or failed START result send `L223304` | `KickUser(jobId2, roomId, srcId)` | `OnRelayAdmPeerKickRes` with `msgIndex==0`: only `Room::KickUser`, no S2C result (`L222685`, `L222798`) | — | silently erased |

Queued START requests live in `RelayClientAgent::m_reqMap` (`std::map<uint roomId, std::queue<ReqInfo>*>`, `+0x68`) under `m_reqLock` (`+0x88`); `ReqInfo = {int msgId +0; ncUuid userId +8; uint channelId +0x18}` (32 bytes, `udts.txt:21090`). `PushReq` allocates the queue if absent (`0x124528 W "Failed to new ReqList."`); `PopReq(roomId,false)` answers each queued START with `0x33F` (`L222482`); `PopReqAll()` on disconnect answers each with `0x348` (`L222202`).

`JobMng::CheckTimeout` logic (`L225971-226139`): `if (GetTickCount() - job.reqTime > s_responseTimeout * 1000) { LOG(4, L"Job Timeout :jobId(%u),reqType(%d),reqUser(%s),msgId(%u),channelId(%u)", …); erase(job); switch(reqType){1..4: Send_S2C_*_RESULT(..., reqType-specific overload, 0x349);} }`. `RemoveAll` (`L226182-226393`) logs `L"JobMng::RemoveAll"`, `L"%s START"`, `L"%d job removed(because disconnect)."` and uses code `0x348`.

`s_connectTimeout` / `s_responseTimeout` are set only from the config XML `RELAY_SERVER` attributes `CONNECT_TIMEOUT` / `RESPONSE_TIMEOUT` (`LoadConfig` rva `0xC2110`, `L218713-218724`, values interpreted as **seconds** and multiplied by 1000). They live past the raw `.data` section (zero-initialised BSS): if the XML omits them they are `0`.

---

## 6. State model

**`channel->voiceState` (u32, `Channel+0x11C`)**
* `1` = activation pending: set in `ActivateVoicechat` *before* the relay call (`L219292`), rolled back to `0` on synchronous failures (`GetJobId==0` / `CreateSessionRoom` refused).
* `2` = voice room active: set in `OnRelayAdmRoomCreateRes` when the channel still exists (`L224748`, `L224352`, `L223748`). Read by `ProcessJoin` to resync a joining member (existing report §6.3).
* Cleared to `0` (almost always with `flags &= ~0x40`) on: CREATE callback error, `OnRelayAdmRegisterUserRes` result 2/6 with no room, DESTROY success, KICK result 2, and rollback paths.
* **Not** cleared by `JobMng::CheckTimeout` or `JobMng::RemoveAll`; a timed-out CREATE leaves it at `1`, so a retry gets `0x33E "Already activated channel"` (§11).

**`channel->flags` (`Channel+0x90`)** — bit `0x40` (`RELAY`) is set only when `ACTIVATE_VOICECHAT` is requested with `transportType == 2`, cleared on deactivate/create-failure. It selects the agent pool in `GetRelayAgent` (`L219021-219024`): `flags & 0x40` → `s_relayAgent`, else `s_p2pAgent`. In `StartVoicechat`/`DeactivateVoicechat` the code checks `flags == 0` and answers `0x33F "This is deactivated channel"` — this is a *flags* check, not a `voiceState` check (§11).

**`Channel::member` (`+0xE0`)** is only read by `Channel::GetMembers` when the `AccountServer::Broadcast*` helpers fan out. The per-room voice roster is `Room::m_members` (`std::map<uint srcId, MemberInfo>`, `Room+0x20`), with `MemberInfo {ncUuid userId +0; uchar* authKey +0x10; i32 mute +0x18}`:
* inserted in `OnRelayAdmRegisterUserRes` (`L223059`), keyed by the relay's `srcId`;
* removed by `Room::KickUser(srcId)` (`L222657`) on STOP and system kicks;
* copied wholesale on system room re-creation (`L224302`);
* `mute = 1` means *not speaking*. `Room::m_countSpeaker` counts unmuted members and must stay `<= m_maxSpeaker` (uint16). Unmute is rejected with `0x345` when full; new speakers are auto-muted when full or when `Room::m_muteType != 0` (`L223027-223042`).

**Operator check**: every privileged operation compares `Channel::opId` (`+0xC0`) with the requester `session->uuid` (`Session+0x58`) using `ncUuid::operator!=` (rva `0x6E80`): ACTIVATE `L219227`, DEACTIVATE `L221670`, MUTE `L225522`, UNMUTE `L225237`, CHANGE_PROPERTY `L224951`. START/STOP have **no operator and no channel-membership check** in these handlers (only the existence of a `Room` and, for STOP, membership in `Room::m_members`).

**maxSpeaker clamping** (both ACTIVATE and CHANGE_PROPERTY handlers): `limit = channel->maxMember` (u16) or `0` if ChannelMng/channel lookup fails; `maxSpeaker = min(maxSpeaker, limit)` then `maxSpeaker = min(maxSpeaker, AccountServer::GetChannelMaxSpeakerLimit())` (default 24). Additionally `ChangeProperty` rejects `maxSpeaker > 9` for P2P rooms (flag `0x40` clear) with `0x347`, and rejects lowering below `m_countSpeaker` with `0x347`. `maxSpeaker = 0` is accepted (no lower bound check).

---

## 7. `S2C_START_VOICECHAT_RESULT` (`0x4908`) payload and provenance

Built by `ChattingPacketParserHandler::Send_S2C_START_VOICECHAT_RESULT(Session*, int msgIndex, uint channelId, uint result, char* rendezvousServerAddr, ushort rendezvousServerPort, char* relayServerAddr, ushort relayServerPort, uchar* authKey, uint roomId, uint srcId, int mute)` (rva `0xD4E10`, `L239901-240064`). It copies the three strings with `_P_StringA::copy(const char*)` rva `0x20320` (`strlen`-based) only when all three pointers are non-NULL (`L239919-239942`), stores fields at `L239943-239973`, logs at `L239981-239999`, then `SendPacket<WritePacket_S2C_START_VOICECHAT_RESULT>` (`L240017`); returns `5` on send failure, `0` on success. On error paths the caller supplies all-NULL/0 strings.

`WritePacket_S2C_START_VOICECHAT_RESULT::Write` (`L38478-38695`) serializes, in order: `u16 _length`, `u16 _type (0x4908)`, `u32 msgIndex`, `u32 channelId`, `u32 result`, `[u16 strlen + bytes] rendezvousServerAddr`, `u16 rendezvousServerPort`, `[u16 strlen + bytes] relayServerAddr`, `u16 relayServerPort`, `[u16 strlen + bytes] authKey`, `u32 roomId`, `u32 srcId`, `u8 mute`. `GetLength` (`L38365-38476`) computes `4 + 4+4+4 + 2+len(rz) + 2 + 2+len(relay) + 2 + 2+len(key) + 4+4+1 = 39 + len(rz)+len(relay)+len(key)`. `_P_StringA` = `{char* buf +0; int32 len +8; bool allocated +0xC}` (`copy` uses `strlen`, `malloc(len+1)`, `memmove`).

Where the values come from (success path `L223140-223356`):
* `rendezvousServerAddr` / `relayServerAddr` and their ports: `cfg = s_relayServerList[m_relayId]` (0x4C-byte `RelayClientConfig` copied from the XML `<RELAY_SERVER_INFO>` entry whose index was passed to `StartServiceW`); fields `char[17] rendezvousServerAddr +0x00`, `int rendezvousServerPort +0x14`, `char[17] relayServerAddr +0x18`, `int relayServerPort +0x2C`, `char[17] adminServerAddr +0x30`, `int adminServerPort +0x44`, `int transportType +0x48` (`udts.txt:16838`; `LoadConfig` `L218622-218665`). Ports are truncated to `u16` (`L223254`, `L223258`).
* `authKey`: the `uchar*` supplied by the relay in `OnRelayAdmRegisterUserRes` — 16 raw bytes copied from the `RA_REGISTER_USER_RES` packet body into a stack buffer by `RelayClientImpl::_HandleRARegisterUserRes` (`L83624-83660`) and passed to the listener. It is also stored (by pointer) in `MemberInfo::authKey`. Because serialisation uses `strlen`, the effective length stops at the first NUL byte (§11).
* `roomId`, `srcId`: from the same relay response (the `roomId` and `srcId` arguments, equal to the values `StartVoicechat` sent after any relay-side assignment). `mute`: `mi.mute` computed at registration time.

`AccountServer::Send_S2C_START_VOICECHAT_RESULT(ncUuid,int,uint,uint,char*,ushort,char*,ushort,uchar*,uint,uint,int)` (rva `0xF3AA0`, `L275156-275271`) resolves the requester via `SessionMng::FindFromUuid` and forwards all 12 arguments unchanged to the handler method; returns `4` (`W "Invalid session :userId(%s)"`, rva `0x136B88`) if the session is gone.

---

## 8. Other S2C voice payloads (from `udts.txt`)

| S2C type | WritePacket layout (body after `u16 length,u16 type`) |
|---|---|
| `0x0903 VOICECHAT_ACTIVATED` | `u32 channelId; u8 transportType; u32 maxSpeaker; u8 muteType` (`udts.txt:9680`) |
| `0x0906 VOICECHAT_DEACTIVATED` | `u32 channelId; u16 cause` (`udts.txt:9163`) |
| `0x0909 VOICECHAT_STARTED` | `u32 channelId; u64 gameUserId; u32 srcId; u8 mute` (`udts.txt:9097`) |
| `0x0912 VOICECHAT_STOPPED` | `u32 channelId; u64 gameUserId` (`udts.txt:9953`) |
| `0x0915 USER_MUTED` / `0x0918 USER_UNMUTED` | `u32 channelId; u64 gameUserId` (`udts.txt:8735` / `12205`) |
| `0x0921 VOICECHAT_PROPERTY_CHANGED` | `u32 channelId; u32 maxSpeaker; u8 muteType; u8 propertyFlag` (`udts.txt:9275`) |
| `0x4902 / 0x4905 / 0x4908 / 0x4911 / 0x4914 / 0x4917 / 0x4920` RESULT | as listed in §3 (all include `u32 msgIndex` first, except `0x4920` which has `u32 msgIndex; u16 result`) |

All broadcasts use the same fan-out template (`AccountServer::Broadcast*` rvas `0xF2660`, `0xF2870`, `0xF2A80`, `0xF2C90`, `0xF2E90`, `0xF30C0`, `0xF32A0`): `ChannelMng::FindAndLock(channelId)` → `Channel::GetMembers(vector<ncUuid>*)` → `Unlock` → for each member != requester, `SessionMng::FindFromUuid` + `ChattingPacketParserHandler::Send_S2C_*`; return `3` with log `W "cannot find channel :channelId(%u)"` if the channel is missing.

---

## 9. Result-code table (voice operations)

| Code (dec) | Meaning / origin | Where it reaches the client |
|---|---|---|
| `0x000` (0) | success | all `*_RESULT` packets; no broadcast on handler-time failures |
| `0x2BC` (700) | `W "Invalid channel :channelId(%u)"` — `ChannelMng::FindAndLock` failed / `GetRelayAgent` invalid channel / channel vanished in callback | ACTIVATE, DEACTIVATE, START, STOP and DEACTIVATE-callback |
| `0x2C6` (710) | `W "Not operator of channel :channelId(%u),userId(%s)"` — `channel->opId != requester` | ACTIVATE, DEACTIVATE, MUTE, UNMUTE, CHANGE_PROPERTY |
| `0x33E` (830) | `W "Already activated channel :channelId(%u)"` — `voiceState != 0` | ACTIVATE only |
| `0x33F` (831) | `W "This is deactivated channel :channelId(%u)"` — `flags == 0` in START/DEACTIVATE; also the code sent for queued STARTs dropped by `PopReq(id,false)` and for result 2/6 with no room | START, DEACTIVATE, `PopReq` |
| `0x340` (832) | `W "Invalid room :channelId(%u)"` — no `Room` for the channel, or no `Room` for the relay `roomId` | START, STOP, MUTE, UNMUTE, CHANGE_PROPERTY, START-callback |
| `0x341` (833) | `W "Not member of voicechat :userId(%s)"` — STOP's user absent from `Room::m_members`; also `Room::MuteUser`/`UnmuteUser` target absent | STOP, MUTE/UNMUTE (via `Room`) |
| `0x342` (834) | `W "RelayClientAgent's count is zero."` / `W "relayAgent is null :s_agent[%d]"` | all static entry points |
| `0x343` (835) | `Room::MuteUser`: target already muted | MUTE |
| `0x344` (836) | `Room::UnmuteUser`: target already unmuted | UNMUTE |
| `0x345` (837) | `Room::UnmuteUser`: `m_countSpeaker >= m_maxSpeaker` | UNMUTE |
| `0x346` (838) | `W "Request Fail :CreateSessionRoom,DestroySessionRoom,KickUser,RegisterUserInfoToSessionRoom,relayId(%d)"` — relay DLL refused/returned false; Job removed | ACTIVATE, DEACTIVATE, START, STOP |
| `0x347` (839) | `W "Exceed p2p max speakers(10) :channelId(%u),userId(%s)"` or `W "Invalid maxSpeaker :channelId(%u),reqMaxSpeaker(%d),preMaxSpeaker(%d),countSpeaker(%d)"` | CHANGE_PROPERTY |
| `0x348` (840) | relay agent not connected (`m_connected == 0`); also all pending Jobs + queued STARTs on relay disconnect | all static entry points; `JobMng::RemoveAll`, `PopReqAll` |
| `0x349` (841) | `W "Job Timeout :jobId(%u),reqType(%d),reqUser(%s),msgId(%u),channelId(%u)"` — `JobMng::CheckTimeout` | all four async operations (reqTypes 1–4) |
| `0x34A` (842) | `W "Invalid transport type(1:p2p 2:relay) %d"` | ACTIVATE only |
| `0x384 + relayError` (900+n) | relay response error converted for the client; used by all `OnRelayAdm*` callbacks and by `BroadcastVoicechatDeactivated cause` | all four async operations, plus `VOICECHAT_DEACTIVATED` broadcast |
| `0xFFFF` (65535) | internal failure: Job-map insert failed, room `AddAndLock` failed, or duplicate relay `srcId` on REGISTER | ACTIVATE, START |

Internal (not client) return codes: `AccountServer::Send_S2C_*` returns `4` when the requester session cannot be found; `ChattingPacketParserHandler::Send_S2C_*` returns `5` if `SendPacket` fails; `AccountServer::Broadcast*` returns `3` if the channel is missing. The C2S handler itself returns `1` on a packet-read failure, `0` otherwise.

---

## 10. Log-string index (resolved RVAs)

Handler-side (`strings_with_rva.txt`, type `W`):

| RVA | Text | Used by |
|---|---|---|
| `0x12B3F8` / `0x12D2F8` / `0x12B708` / `0x12B898` / `0x12B8B8` / `0x12BAA8` / `0x12BB08` | `"Activate Voice Chat"` / `"Deactivate Voice Chat"` / `"Start Voice Chat"` / `"Stop Voice Chat"` / `"Mute User"` / `"Unmute User"` / `"Change VoiceChat Property"` | `LogC2SRecv` labels |
| `0x12CEB0`,`0x12D718`,`0x12D328`,`0x12D098`,`0x12DD88`,`0x12DB48`,`0x12D7E8` | `"Failed to read packet(type:%d)"` | Read-failure path of each handler |
| `0x12CEF0`,`0x12CF60`,`0x12D000`,`0x12D110` | ACTIVATE channel limit / two clamps / final request | `Recv_C2S_ACTIVATE_VOICECHAT` |
| `0x12D860`,`0x12D4C0`,`0x12DC10`,`0x12DEE0`,`0x12E130`,`0x12E4A0`,`0x12E590`,`0x12E610`,`0x12E6C0`,`0x12E7A0` | the `Recv_C2S_* :uuid(%s),msgIndex(%u),channelId(%u)…` request logs and CHANGE_PROPERTY clamps | handlers |
| `0x12D8E0`,`0x12DA00`,`0x12DF70`,`0x12E060`,`0x12DE00`,`0x12DE90`,`0x12DC90`,`0x12DD30`,`0x12DA90`,`0x12DBC0` | `Send_S2C_*_RESULT[:uuid…]` / `Send_S2C_*_RESULT Fail,%d,%d` | per-packet `Send_S2C_*` helpers |

Relay-side (`W`): `0x1247A8` invalid channel; `0x123140`/`0x1233A0`/`0x123990`/`0x123E30` not operator; `0x1231B0` already activated; `0x1235D0`/`0x123410` deactivated channel; `0x123100`/`0x123208`/`0x1234F8`/`0x123368`/`0x123468`/`0x123628` invalid room/channel; `0x123280`,`0x1234A0`,`0x123810`,`0x123660` request logs; `0x123310`,`0x123570`,`0x1238E0`,`0x1236E0` request-fail logs; `0x123790` not member of voicechat; `0x123A70`/`0x123B00` mute fail/success; `0x123EF0`/`0x123F60` maxSpeaker errors; `0x124010`,`0x124580`,`0x124710`,`0x124C80` callback entry logs; `0x124820`,`0x124D60`,`0x1237D8` invalid room in callbacks; `0x1248C0`/`0x124A80` system KickUser; `0x124960`/`0x124DB0` Voicechat Started/Stopped; `0x124B20`/`0x124E80`/`0x124690`/`0x124200` relay failures; `0x124140`,`0x1241A0`,`0x1242C0`,`0x124310`,`0x124450` room add logs; `0x124370`/`0x1244B0`/`0x1245E0` Voicechat Activated/Deactivated; `0x124C10`/`0x124F20` system CreateSessionRoom; `0x124528` Failed to new ReqList; `0x124F90` queued START removed on disconnect; `0x121B10` Job Timeout; `0x121A50`…`0x121B00` JobMng::RemoveAll; `0x1238A8` Room Destroyed; `0x122C80`/`0x122CE0`/`0x122CF8`/`0x122D40`/`0x122E80`/`0x122DD8` disconnect handler.

---

## 11. Quirks / likely original bugs — reproduce knowingly

1. **`flags == 0` checked instead of `voiceState == 0`** in `StartVoicechat` (`L220120`) and `DeactivateVoicechat` (`L221700`), with the log text `"This is deactivated channel"`. Relay-transport activation sets `flags |= 0x40` so it passes; P2P activation (`transportType==1`) does not set any flag, so on a plain public channel (`flags==0`) START and DEACTIVATE both fail with `0x33F`. This looks like an original coding bug, but the binary behaves this way.
2. **Job timeout / relay disconnect do not clear `channel->voiceState`**, which stays `1` (pending) forever; later ACTIVATE returns `0x33E`. `OnRelayAdm*` handlers for unknown jobs also only log `"Invalid job"` without state repair.
3. **`MemberInfo::authKey` stores a pointer, not a copy** (`L223018`): it aliases a 16-byte stack buffer in `RelayClientImpl::_HandleRARegisterUserRes` (dangling after the callback). `WritePacket::Write` uses `strlen()` on it, so the key is truncated at the first NUL and may over-read if no NUL appears in those 16 bytes. Faithful reconstruction should keep this observable behaviour (or deliberately document a fix).
4. **`OnRelayAdmRoomCreateRes` ignores its `f4` and `users` parameters**, so relay-provided existing member info is not imported on room re-creation.
5. Agent selection differs by operation: ACTIVATE selects the pool from `pkt.transportType`; every other operation selects from `channel->flags & 0x40`. If the two disagree, requests can be sent to a different relay agent than the one that owns the room.
6. `GetRelayAgent` returns `0x348` when the agent *vector* is empty **without** calling `ChannelMng::Unlock` (`L219065-219066`), a lock leak on that path.
7. System room re-creation calls `RoomMng::Unlock(channelId)` twice (`L224307`, `L224312`) to balance `FindAndLock` + `AddAndLock`; whether `Hash::Remove` already released the first lock cannot be determined from these functions alone.
8. `Read()` has no bounds check before reading the body; validation is only `cursor == buf + _length` **after** the fields are consumed.
9. The 2nd handler argument (`int msgIndex`) is unused by all 7 handlers; `msgIndex` always comes from the packet body.
10. No membership/operator validation at all for START and STOP in the C2S handlers; the relay is the effective gate.
11. The four `OnRelayAdmPeer*` callbacks are empty stubs.
12. ICF folding makes the disassembly's symbolic names unreliable; all conclusions above use RVA-verified identities.

---

## 12. Not determined / out of scope

* Relay admin protocol byte layout (`RelayClientImpl::SendAR*Req` / `_HandleRA*` / `HandleRACreateRoomRes`) — a separate component; only the listener argument order (derived from those functions) is documented here.
* Numeric meanings/names of the relay result codes; only the tested values `0/2/3` (REGISTER), `0/5` (KICK), `0/2` (DESTROY), `0` (CREATE) are known.
* Meaning of `OnRelayAdmRoomCreateRes`'s 4th argument and its `vector<SessionUserInfo>&` (both unused by `RelayClientAgent`).
* Config default values of `CONNECT_TIMEOUT` / `RESPONSE_TIMEOUT` (zero in BSS, set only by `RelayClient.xml`).
* How `HandleMessage`/`ProcessPacket` treats a handler return of `1` (parse failure) beyond "no S2C answer".
* Whether `Hash::Remove` on a locked node releases its lock (relevant to quirk 7).
