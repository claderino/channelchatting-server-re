// ============================================================================
// voice/VoiceHandlers.cpp - RelayClientAgent (real implementation), the seven
// C2S voice handlers and the relay callbacks that complete their Jobs.
//
// Behaviour is transcribed from analysis/REPORT_voice.md §3-§11.  The quirks
// called out in §11 are reproduced knowingly:
//   * START/DEACTIVATE check channel->flags == 0 (not voiceState) -> 0x33F;
//   * timeout/disconnect leave channel->voiceState == 1, so a retry ACTIVATE
//     returns 0x33E;
//   * f4/users of OnRelayAdmRoomCreateRes are ignored;
//   * START/STOP have no operator or channel-membership check;
//   * the second handler argument (int) is never used.
// ============================================================================
#include "../auxclients/AuxClients.h"
#include "RelayClient.h"
#include "RelayClientConfig.h"
#include "RoomMng.h"
#include "VoiceBridge.h"
#include "VoiceLifecycle.h"
#include "../protocol/Packets.h"
#include "../util/Log.h"
#include "../util/Config.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#include <windows.h>

namespace voice
{
// ---------------------------------------------------------------------------
// Agent internals
// ---------------------------------------------------------------------------
struct AgentImpl;

class AgentListener final : public RelayClientListener
{
public:
    explicit AgentListener(RelayClientAgent* a) : m_agent(a) {}
    void OnRelayAdmRoomCreateRes(uint32_t j, uint32_t r, uint32_t room, uint32_t f4,
                                 std::vector<SessionUserInfo>& users) override
    { m_agent->OnRelayAdmRoomCreateRes(j, r, room, f4, (void*)&users); }
    void OnRelayAdmRoomDestroyRes(uint32_t j, uint32_t r, uint32_t room) override
    { m_agent->OnRelayAdmRoomDestroyRes(j, r, room); }
    void OnRelayAdmRegisterUserRes(uint32_t j, uint32_t r, uint32_t room, uint32_t src,
                                   uint8_t* key) override
    { m_agent->OnRelayAdmRegisterUserRes(j, r, room, src, key); }
    void OnRelayAdmPeerKickRes(uint32_t j, uint32_t r, uint32_t room, uint32_t src) override
    { m_agent->OnRelayAdmPeerKickRes(j, r, room, src); }
    void OnRelayAdmRoomDestroyed(uint32_t room) override { m_agent->OnRelayAdmRoomDestroyed(room); }
    void OnSendRaw(const char*, uint32_t) override {}   // RelayClientImpl owns the socket
    void OnDisconnected() override { m_agent->OnDisconnected(); }
private:
    RelayClientAgent* m_agent;
};

struct AgentImpl
{
    explicit AgentImpl(RelayClientAgent* owner) : owner(owner), listener(new AgentListener(owner)) {}
    RelayClientAgent* owner;
    std::unique_ptr<AgentListener> listener;
    IRelayClient* client = nullptr;
    JobMng jobs;
    RoomMng rooms;
    bool connected = false;
    std::mutex reqLock;
    std::map<uint32_t, std::deque<ReqInfo>*> reqMap;
    RelayClientConfig config;

    void PushReq(uint32_t roomId, const ReqInfo& ri)
    {
        std::lock_guard<std::mutex> lk(reqLock);
        auto it = reqMap.find(roomId);
        if (it == reqMap.end())
        {
            auto* q = new std::deque<ReqInfo>();
            it = reqMap.emplace(roomId, q).first;
        }
        it->second->push_back(ri);
    }
    // replay=true re-issues StartVoicechat; false answers every queued START
    // with 0x33F (REPORT_voice.md §5).
    void PopReq(uint32_t roomId, bool replay)
    {
        std::deque<ReqInfo> pending;
        {
            std::lock_guard<std::mutex> lk(reqLock);
            auto it = reqMap.find(roomId);
            if (it == reqMap.end()) return;
            pending.swap(*it->second);
            delete it->second;
            reqMap.erase(it);
        }
        for (const ReqInfo& ri : pending)
        {
            if (replay)
                RelayClientAgent::START_VOICECHAT(ri.userId, ri.msgId, ri.channelId);
            else
                voicebridge::AccountSendStartResult(ri.userId, ri.msgId, ri.channelId,
                                                    0x33F, nullptr, 0, nullptr, 0,
                                                    nullptr, 0, 0, 0);
        }
    }
    void PopReqAll()
    {
        std::vector<ReqInfo> all;
        {
            std::lock_guard<std::mutex> lk(reqLock);
            for (auto& kv : reqMap)
            {
                while (!kv.second->empty()) { all.push_back(kv.second->front()); kv.second->pop_front(); }
                delete kv.second;
            }
            reqMap.clear();
        }
        for (const ReqInfo& ri : all)
            voicebridge::AccountSendStartResult(ri.userId, ri.msgId, ri.channelId,
                                                0x348, nullptr, 0, nullptr, 0,
                                                nullptr, 0, 0, 0);
    }
};

static std::mutex                  s_poolLock;
static std::vector<RelayClientAgent*> s_p2pAgents;
static std::vector<RelayClientAgent*> s_relayAgents;
static std::atomic<bool>           s_stop{false};
static std::atomic<bool>           s_enabled{false};
static std::thread                 s_timeoutThread;
static std::thread                 s_keepAliveThread;
static RelayClientGlobalConfig     s_globals;
// s_relayServerList[m_relayId] supplies rendezvous/relay endpoints in the
// START result (REPORT_voice.md §7).
static std::vector<RelayClientConfig> s_relayServerList;

bool IsEnabled() { return s_enabled.load(); }

static AgentImpl* implOf(RelayClientAgent* a) { return a ? (AgentImpl*)a->m_impl : nullptr; }

// ---------------------------------------------------------------------------
// Logging helper (the original calls LogC2SRecv(buf, uuid, L"label")).
// ---------------------------------------------------------------------------
static void LogVoiceC2S(const char* buf, const ncUuid& uuid, const wchar_t* label)
{
    if (!LogIsLoggable(LOG_LEVEL_DEBUG) || !buf) return;
    wchar_t hex[64] = L"";
    uuid.GetHexString(64, hex);
    uint16_t type = (uint16_t)(((const unsigned char*)buf)[2] | (((const unsigned char*)buf)[3] << 8));
    LogDebug(L"LogC2SRecv(%s) :type(%u),uuid(%s)", label, (unsigned)type, hex);
}

static void ResetChannel(uint32_t channelId)
{
    void* ch = voicebridge::ChannelMng_FindAndLock(channelId);
    if (ch)
    {
        voicebridge::Channel_SetVoiceState(ch, 0);
        voicebridge::Channel_SetFlags(ch, voicebridge::Channel_Flags(ch) & ~0x40u);
        voicebridge::ChannelMng_Unlock(channelId);
    }
}

// 0x2BC invalid channel, 0x342 empty/null pool, 0x348 disconnected.
static int PickAgent(uint32_t channelId, int forcedTransport,
                     RelayClientAgent*& out, int& relayId)
{
    int transport = forcedTransport;
    if (transport == 0)
    {
        void* ch = voicebridge::ChannelMng_FindAndLock(channelId);
        if (!ch) { LogWarning(L"Invalid channel :channelId(%u)", channelId); return 0x2BC; }
        transport = (voicebridge::Channel_Flags(ch) & 0x40) ? 2 : 1;
        voicebridge::ChannelMng_Unlock(channelId);
    }
    std::lock_guard<std::mutex> lk(s_poolLock);
    auto& pool = (transport == 2) ? s_relayAgents : s_p2pAgents;
    if (pool.empty())
    {
        LogError(L"RelayClientAgent's count is zero.");
        return 0x342;              // quirk §11.6: channel already unlocked above
    }
    relayId = (int)(channelId % (uint32_t)pool.size());
    RelayClientAgent* a = pool[relayId];
    if (!a) { LogError(L"relayAgent is null :s_agent[%d]", relayId); return 0x342; }
    AgentImpl* impl = implOf(a);
    if (!impl || !impl->connected)
    {
        LogError(L"RelayClientAgent's count is zero.");
        return 0x348;
    }
    out = a;
    return 0;
}

// ---------------------------------------------------------------------------
// Agent instance operations (REPORT_voice.md §3)
// ---------------------------------------------------------------------------
static int ActivateVoicechat(RelayClientAgent* self, int msgIndex, ncUuid user,
                             uint32_t channelId, int transportType,
                             uint32_t maxSpeaker, int muteType)
{
    AgentImpl* impl = implOf(self);
    void* ch = voicebridge::ChannelMng_FindAndLock(channelId);
    if (!ch) { LogWarning(L"Invalid channel :channelId(%u)", channelId); return 0x2BC; }
    if (voicebridge::Channel_OpId(ch) != user)
    {
        wchar_t hex[64] = L""; user.GetHexString(64, hex);
        LogWarning(L"Not operator of channel :channelId(%u),userId(%s)", channelId, hex);
        voicebridge::ChannelMng_Unlock(channelId); return 0x2C6;
    }
    if (voicebridge::Channel_VoiceState(ch) != 0)
    {
        LogWarning(L"Already activated channel :channelId(%u)", channelId);
        voicebridge::ChannelMng_Unlock(channelId); return 0x33E;
    }
    if (transportType == 2)
        voicebridge::Channel_SetFlags(ch, voicebridge::Channel_Flags(ch) | 0x40u);
    voicebridge::Channel_SetVoiceState(ch, 1);
    voicebridge::ChannelMng_Unlock(channelId);

    uint32_t jobId = impl->jobs.GetJobId(user, msgIndex, channelId, 1,
                                         transportType, maxSpeaker, muteType);
    if (jobId == 0) { ResetChannel(channelId); return 0xFFFF; }

    SessionRoomConf conf;
    conf.timeStamp = ::GetTickCount();
    conf.usercount = 0;
    void* ch2 = voicebridge::ChannelMng_FindAndLock(channelId);
    conf.maxUserCount = ch2 ? voicebridge::Channel_MaxMember(ch2)
                            : voicebridge::Account_GetChannelMaxUserLimit();
    if (ch2) voicebridge::ChannelMng_Unlock(channelId);

    if (impl->client && impl->client->CreateSessionRoom(jobId, conf))
    {
        LogDebug(L"CreateSessionRoom :jobId(%u),channelId(%u)", jobId, channelId);
        return 0;               // asynchronous: answer arrives in the callback
    }
    LogError(L"Request Fail :CreateSessionRoom,relayId(%d)", self->m_relayId);
    impl->jobs.Remove(jobId);
    ResetChannel(channelId);
    return 0x346;
}

static int DeactivateVoicechat(RelayClientAgent* self, int msgIndex, ncUuid user, uint32_t channelId)
{
    AgentImpl* impl = implOf(self);
    void* ch = voicebridge::ChannelMng_FindAndLock(channelId);
    if (!ch) { LogWarning(L"Invalid channel :channelId(%u)", channelId); return 0x2BC; }
    if (voicebridge::Channel_OpId(ch) != user)
    {
        voicebridge::ChannelMng_Unlock(channelId); return 0x2C6;
    }
    if (voicebridge::Channel_Flags(ch) == 0)   // quirk §11.1
    {
        LogWarning(L"This is deactivated channel :channelId(%u)", channelId);
        voicebridge::ChannelMng_Unlock(channelId); return 0x33F;
    }
    voicebridge::ChannelMng_Unlock(channelId);

    Room* room = impl->rooms.FindAndLock(channelId);
    if (!room) { LogWarning(L"Invalid room :channelId(%u)", channelId); return 0x340; }
    uint32_t roomId = room->m_roomId;
    room->m_deleteReq = 1;
    impl->rooms.Unlock(channelId);

    uint32_t jobId = impl->jobs.GetJobId(user, msgIndex, channelId, 2, 1, 0, 0);
    if (!jobId)
    {
        if (Room* r = impl->rooms.FindAndLock2(roomId))
        { r->m_deleteReq = 0; impl->rooms.Unlock(r->m_channelId); }
        return 0xFFFF;
    }
    if (impl->client && impl->client->DestroySessionRoom(jobId, roomId))
    {
        LogDebug(L"DestroySessionRoom :jobId(%u),roomId(%u)", jobId, roomId);
        return 0;
    }
    LogError(L"Request Fail :DestroySessionRoom,relayId(%d)", self->m_relayId);
    impl->jobs.Remove(jobId);
    if (Room* r = impl->rooms.FindAndLock2(roomId))
    { r->m_deleteReq = 0; impl->rooms.Unlock(r->m_channelId); }
    return 0x346;
}

static int StartVoicechat(RelayClientAgent* self, int msgIndex, ncUuid user, uint32_t channelId)
{
    AgentImpl* impl = implOf(self);
    void* ch = voicebridge::ChannelMng_FindAndLock(channelId);
    if (!ch) { LogWarning(L"Invalid channel :channelId(%u)", channelId); return 0x2BC; }
    if (voicebridge::Channel_Flags(ch) == 0)   // quirk §11.1
    {
        LogWarning(L"This is deactivated channel :channelId(%u)", channelId);
        voicebridge::ChannelMng_Unlock(channelId); return 0x33F;
    }
    voicebridge::ChannelMng_Unlock(channelId);

    Room* room = impl->rooms.FindAndLock(channelId);
    if (!room) { LogWarning(L"Invalid room :channelId(%u)", channelId); return 0x340; }
    if (!room->m_isValid)
    {
        uint32_t invalidRoomId = room->m_roomId;
        impl->rooms.Unlock(channelId);
        ReqInfo ri; ri.msgId = msgIndex; ri.userId = user; ri.channelId = channelId;
        impl->PushReq(invalidRoomId, ri);
        return 0;
    }
    uint32_t roomId = room->m_roomId;
    uint32_t srcId = impl->rooms.CreateSrcId(user);
    impl->rooms.Unlock(channelId);

    uint32_t jobId = impl->jobs.GetJobId(user, msgIndex, channelId, 3, 1, 0, 0);
    if (!jobId) return 0xFFFF;
    if (impl->client && impl->client->RegisterUserInfoToSessionRoom(jobId, roomId, srcId))
    {
        LogDebug(L"RegisterUserInfoToSessionRoom :jobid(%u),roomid(%u),srcid(%u)",
                 jobId, roomId, srcId);
        return 0;
    }
    LogError(L"Request Fail :RegisterUserInfoToSessionRoom,relayId(%d)", self->m_relayId);
    impl->jobs.Remove(jobId);
    return 0x346;
}

static int StopVoicechat(RelayClientAgent* self, int msgIndex, ncUuid user, uint32_t channelId)
{
    AgentImpl* impl = implOf(self);
    void* ch = voicebridge::ChannelMng_FindAndLock(channelId);
    if (!ch) { LogWarning(L"Invalid channel :channelId(%u)", channelId); return 0x2BC; }
    voicebridge::ChannelMng_Unlock(channelId);

    Room* room = impl->rooms.FindAndLock(channelId);
    if (!room) { LogWarning(L"Invalid room :channelId(%u)", channelId); return 0x340; }
    uint32_t roomId = room->m_roomId, srcId = 0;
    bool found = false;
    for (const auto& kv : room->m_members)
    {
        if (kv.second.userId == user) { srcId = kv.first; found = true; break; }
    }
    if (!found)
    {
        wchar_t hex[64] = L""; user.GetHexString(64, hex);
        LogWarning(L"Not member of voicechat :userId(%s)", hex);
        impl->rooms.Unlock(channelId); return 0x341;
    }
    impl->rooms.Unlock(channelId);

    uint32_t jobId = impl->jobs.GetJobId(user, msgIndex, channelId, 4, 1, 0, 0);
    if (!jobId) return 0xFFFF;
    if (impl->client && impl->client->KickUser(jobId, roomId, srcId))
    {
        LogDebug(L"KickUser :jobid(%u),roomid(%u),srcid(%u)", jobId, roomId, srcId);
        return 0;
    }
    LogError(L"Request Fail :KickUser,relayId(%d)", self->m_relayId);
    impl->jobs.Remove(jobId);
    return 0x346;
}

static int MuteUser(RelayClientAgent* self, int msgIndex, ncUuid user,
                    uint32_t channelId, ncUuid target)
{
    AgentImpl* impl = implOf(self);
    void* ch = voicebridge::ChannelMng_FindAndLock(channelId);
    if (!ch) return 0x2BC;
    if (voicebridge::Channel_OpId(ch) != user)
    { voicebridge::ChannelMng_Unlock(channelId); return 0x2C6; }
    voicebridge::ChannelMng_Unlock(channelId);

    Room* room = impl->rooms.FindAndLock(channelId);
    if (!room) return 0x340;
    int err = room->MuteUser(target);
    if (err != 0)
    {
        wchar_t hex[64] = L""; target.GetHexString(64, hex);
        LogError(L"Failed to MuteUser :channelId(%u), roomId(%u), userId(%s), errCode(%d)",
                 channelId, room->m_roomId, hex, err);
        impl->rooms.Unlock(channelId); return err;
    }
    impl->rooms.Unlock(channelId);
    if (voicebridge::AccountSendMuteResult(user, msgIndex, channelId, target, 0) != 0)
    {
        if (Room* r = impl->rooms.FindAndLock(channelId)) { r->UnmuteUser(target); impl->rooms.Unlock(channelId); }
        return 0;
    }
    voicebridge::BroadcastUserMuted(channelId, user, target);
    return 0;
}

static int UnmuteUser(RelayClientAgent* self, int msgIndex, ncUuid user,
                      uint32_t channelId, ncUuid target)
{
    AgentImpl* impl = implOf(self);
    void* ch = voicebridge::ChannelMng_FindAndLock(channelId);
    if (!ch) return 0x2BC;
    if (voicebridge::Channel_OpId(ch) != user)
    { voicebridge::ChannelMng_Unlock(channelId); return 0x2C6; }
    voicebridge::ChannelMng_Unlock(channelId);

    Room* room = impl->rooms.FindAndLock(channelId);
    if (!room) return 0x340;
    int err = room->UnmuteUser(target);
    if (err != 0)
    {
        wchar_t hex[64] = L""; target.GetHexString(64, hex);
        LogError(L"Failed to UnmuteUser :channelId(%u), roomId(%u), userId(%s), errCode(%d)",
                 channelId, room->m_roomId, hex, err);
        impl->rooms.Unlock(channelId); return err;
    }
    impl->rooms.Unlock(channelId);
    if (voicebridge::AccountSendUnmuteResult(user, msgIndex, channelId, target, 0) != 0)
    {
        if (Room* r = impl->rooms.FindAndLock(channelId)) { r->MuteUser(target); impl->rooms.Unlock(channelId); }
        return 0;
    }
    voicebridge::BroadcastUserUnmuted(channelId, user, target);
    return 0;
}

static int ChangeProperty(RelayClientAgent* self, int msgIndex, ncUuid user,
                          uint32_t channelId, uint32_t maxSpeaker, int muteType, int propertyFlag)
{
    AgentImpl* impl = implOf(self);
    void* ch = voicebridge::ChannelMng_FindAndLock(channelId);
    if (!ch) return 0x2BC;
    if (voicebridge::Channel_OpId(ch) != user)
    { voicebridge::ChannelMng_Unlock(channelId); return 0x2C6; }
    if ((propertyFlag & 1) && !(voicebridge::Channel_Flags(ch) & 0x40) && maxSpeaker > 9)
    {
        wchar_t hex[64] = L""; user.GetHexString(64, hex);
        LogWarning(L"Exceed p2p max speakers(10) :channelId(%u),userId(%s)", channelId, hex);
        voicebridge::ChannelMng_Unlock(channelId); return 0x347;
    }
    voicebridge::ChannelMng_Unlock(channelId);

    Room* room = impl->rooms.FindAndLock(channelId);
    if (!room) return 0x340;
    uint16_t oldMax = room->m_maxSpeaker;
    int oldMute = room->m_muteType;
    if (propertyFlag & 1)
    {
        if (room->m_countSpeaker > maxSpeaker)
        {
            LogError(L"Invalid maxSpeaker :channelId(%u),reqMaxSpeaker(%d),preMaxSpeaker(%d),countSpeaker(%d)",
                     channelId, (int)maxSpeaker, (int)oldMax, (int)room->m_countSpeaker);
            impl->rooms.Unlock(channelId); return 0x347;
        }
        room->m_maxSpeaker = (uint16_t)maxSpeaker;
    }
    if (propertyFlag & 2) room->m_muteType = muteType;
    impl->rooms.Unlock(channelId);

    if (voicebridge::AccountSendChangePropertyResult(user, msgIndex, 0) != 0)
    {
        if (Room* r = impl->rooms.FindAndLock(channelId))
        { r->m_maxSpeaker = oldMax; r->m_muteType = oldMute; impl->rooms.Unlock(channelId); }
        return 0;
    }
    voicebridge::BroadcastPropertyChanged(channelId, user, maxSpeaker, muteType, propertyFlag);
    return 0;
}

// Issues the system CREATE job used when the relay reports a vanished room.
static void SystemCreateRoom(AgentImpl* impl, uint32_t channelId, uint32_t oldRoomId, ncUuid reqUser)
{
    SessionRoomConf conf;
    conf.timeStamp = ::GetTickCount();
    conf.usercount = 0;
    conf.maxUserCount = voicebridge::Account_GetChannelMaxUserLimit();
    void* ch = voicebridge::ChannelMng_FindAndLock(channelId);
    if (ch)
    {
        conf.maxUserCount = voicebridge::Channel_MaxMember(ch);
        voicebridge::ChannelMng_Unlock(channelId);
    }
    uint32_t jobId = impl->jobs.GetJobId(reqUser, 0, channelId, 0, 1, 0, 0);
    if (!jobId) return;
    if (!impl->client || !impl->client->CreateSessionRoom(jobId, conf)) impl->jobs.Remove(jobId);
    (void)oldRoomId;  // caller pushes the real ReqInfo for replay
}

} // namespace voice

// ===========================================================================
// RelayClientAgent statics and callbacks
// ===========================================================================
int RelayClientAgent::ACTIVATE_VOICECHAT(ncUuid reqUser, int msgIndex, uint32_t channelId,
                                         int transportType, uint32_t maxSpeaker, int muteType)
{
    if (transportType != 1 && transportType != 2)
    {
        LogWarning(L"Invalid transport type(1:p2p 2:relay) %d", transportType);
        return 0x34A;
    }
    RelayClientAgent* agent = nullptr; int relayId = 0;
    int rc = voice::PickAgent(channelId, transportType, agent, relayId);
    if (rc) return rc;
    return voice::ActivateVoicechat(agent, msgIndex, reqUser, channelId,
                                    transportType, maxSpeaker, muteType);
}
int RelayClientAgent::DEACTIVATE_VOICECHAT(ncUuid reqUser, int msgIndex, uint32_t channelId)
{
    RelayClientAgent* a = nullptr; int id = 0;
    if (int rc = voice::PickAgent(channelId, 0, a, id)) return rc;
    return voice::DeactivateVoicechat(a, msgIndex, reqUser, channelId);
}
int RelayClientAgent::START_VOICECHAT(ncUuid reqUser, int msgIndex, uint32_t channelId)
{
    RelayClientAgent* a = nullptr; int id = 0;
    if (int rc = voice::PickAgent(channelId, 0, a, id)) return rc;
    return voice::StartVoicechat(a, msgIndex, reqUser, channelId);
}
int RelayClientAgent::STOP_VOICECHAT(ncUuid reqUser, int msgIndex, uint32_t channelId)
{
    RelayClientAgent* a = nullptr; int id = 0;
    if (int rc = voice::PickAgent(channelId, 0, a, id)) return rc;
    return voice::StopVoicechat(a, msgIndex, reqUser, channelId);
}
int RelayClientAgent::MUTE_USER(ncUuid reqUser, int msgIndex, uint32_t channelId, ncUuid target)
{
    RelayClientAgent* a = nullptr; int id = 0;
    if (int rc = voice::PickAgent(channelId, 0, a, id)) return rc;
    return voice::MuteUser(a, msgIndex, reqUser, channelId, target);
}
int RelayClientAgent::UNMUTE_USER(ncUuid reqUser, int msgIndex, uint32_t channelId, ncUuid target)
{
    RelayClientAgent* a = nullptr; int id = 0;
    if (int rc = voice::PickAgent(channelId, 0, a, id)) return rc;
    return voice::UnmuteUser(a, msgIndex, reqUser, channelId, target);
}
int RelayClientAgent::CHANGE_PROPERTY(ncUuid reqUser, int msgIndex, uint32_t channelId,
                                      uint32_t maxSpeaker, int muteType, int propertyFlag)
{
    RelayClientAgent* a = nullptr; int id = 0;
    if (int rc = voice::PickAgent(channelId, 0, a, id)) return rc;
    return voice::ChangeProperty(a, msgIndex, reqUser, channelId, maxSpeaker, muteType, propertyFlag);
}

// ---- completion callbacks -------------------------------------------------
void RelayClientAgent::OnRelayAdmRoomCreateRes(uint32_t jobId, uint32_t result,
                                               uint32_t roomId, uint32_t /*f4*/, void* /*users*/)
{
    // §11.4: f4 and users are ignored by the original agent.
    LogDebug(L"OnCreateRes :jobId(%u),result(%u),roomid(%u)", jobId, result, roomId);
    voice::AgentImpl* impl = voice::implOf(this);
    if (!impl) return;
    Job job{};
    impl->jobs.Lock();
    bool found = impl->jobs.Find(jobId, job);
    if (found) impl->jobs.Remove(jobId);
    impl->jobs.Unlock();
    if (!found) { LogError(L"Invalid job :jobId(%u)", jobId); return; }

    if (job.m_msgIndex != 0)   // user ACTIVATE
    {
        if (result != 0)
        {
            voice::ResetChannel(job.m_channelId);
            voicebridge::AccountSendActivateResult(job.m_reqUser, job.m_msgIndex, job.m_channelId,
                                                   0x384u + result, job.m_transportType, 0, 0);
            return;
        }
        bool added = false;
        Room* room = impl->rooms.AddAndLock(job.m_channelId, roomId, &added);
        if (!room)
        {
            // Secondary-key collision: drop the stale room and retry once.
            if (Room* old = impl->rooms.FindAndLock2(roomId))
            {
                uint32_t oldChannel = old->m_channelId;
                impl->rooms.Unlock(oldChannel);
                impl->rooms.Remove(oldChannel);
                impl->PopReq(roomId, false);
                voicebridge::BroadcastDeactivated(oldChannel, ncUuid(0, 0), 0xFFFF);
            }
            room = impl->rooms.AddAndLock(job.m_channelId, roomId, &added);
        }
        uint32_t finalResult = added ? 0 : 0xFFFF;
        if (room)
        {
            room->m_channelId = job.m_channelId;
            room->m_roomId = roomId;
            room->m_transportType = job.m_transportType;
            room->m_maxSpeaker = (uint16_t)job.m_maxSpeaker;
            room->m_muteType = job.m_muteType;
            impl->rooms.Unlock(job.m_channelId);
            void* ch = voicebridge::ChannelMng_FindAndLock(job.m_channelId);
            if (ch) voicebridge::Channel_SetVoiceState(ch, 2);
            if (ch) voicebridge::ChannelMng_Unlock(job.m_channelId);
            else { impl->rooms.Remove(job.m_channelId); finalResult = 0x2BC; }
        }
        LogNotice(L"Voicechat Activated :channelId(%u),relayId(%d),roomId(%u)",
                  job.m_channelId, m_relayId, roomId);
        int sendRc = voicebridge::AccountSendActivateResult(job.m_reqUser, job.m_msgIndex,
                     job.m_channelId, finalResult, job.m_transportType,
                     job.m_maxSpeaker, job.m_muteType);
        if (sendRc != 0)
        {
            voice::ResetChannel(job.m_channelId);
            impl->rooms.Remove(job.m_channelId);
            return;
        }
        if (finalResult == 0)
            voicebridge::BroadcastActivated(job.m_channelId, job.m_reqUser,
                                            job.m_transportType, job.m_maxSpeaker, job.m_muteType);
        return;
    }

    // System re-create (job.msgIndex == 0): carry the roster over.
    if (result != 0)
    {
        voice::ResetChannel(job.m_channelId);
        impl->rooms.Remove(job.m_channelId);
        impl->PopReq(roomId, false);
        voicebridge::BroadcastDeactivated(job.m_channelId, job.m_reqUser, 0x384u + result);
        return;
    }
    Room* old = impl->rooms.FindAndLock(job.m_channelId);
    if (!old)
    {
        voicebridge::BroadcastDeactivated(job.m_channelId, ncUuid(0, 0), 0xFFFF);
        return;
    }
    uint32_t oldRoomId = old->m_roomId;
    bool drop = old->m_deleteReq != 0;
    impl->rooms.Unlock(job.m_channelId);
    impl->rooms.Remove(job.m_channelId);
    if (!drop)
    {
        bool added = false;
        if (Room* fresh = impl->rooms.AddAndLock(job.m_channelId, roomId, &added))
        {
            fresh->m_transportType = job.m_transportType;
            fresh->m_maxSpeaker = (uint16_t)job.m_maxSpeaker;
            fresh->m_muteType = job.m_muteType;
            fresh->m_isValid = 1;
            impl->rooms.Unlock(job.m_channelId);
        }
    }
    void* ch = voicebridge::ChannelMng_FindAndLock(job.m_channelId);
    if (ch) voicebridge::Channel_SetVoiceState(ch, 2);
    if (ch) voicebridge::ChannelMng_Unlock(job.m_channelId);
    impl->PopReq(oldRoomId, true);
}

void RelayClientAgent::OnRelayAdmRoomDestroyRes(uint32_t jobId, uint32_t result, uint32_t roomId)
{
    LogDebug(L"OnDestroyRes :jobId(%u),result(%u),roomid(%u)", jobId, result, roomId);
    voice::AgentImpl* impl = voice::implOf(this);
    if (!impl) return;
    Job job{};
    impl->jobs.Lock();
    bool found = impl->jobs.Find(jobId, job);
    if (found) impl->jobs.Remove(jobId);
    impl->jobs.Unlock();
    if (!found) { LogError(L"Invalid job :jobId(%u)", jobId); return; }

    if (result != 0 && result != 2)
    {
        if (Room* r = impl->rooms.FindAndLock2(roomId))
        { r->m_deleteReq = 0; impl->rooms.Unlock(r->m_channelId); }
        LogError(L"DestroySessionRoom Fail :channelId(%u),roomId(%u),errCode(%d)",
                 job.m_channelId, roomId, (int)result);
        if (job.m_msgIndex != 0)
            voicebridge::AccountSendDeactivateResult(job.m_reqUser, job.m_msgIndex,
                                                     job.m_channelId, 0x384u + result);
        return;
    }
    if (Room* r = impl->rooms.FindAndLock2(roomId))
    {
        uint32_t channelId = r->m_channelId;
        impl->rooms.Unlock(channelId);
        impl->rooms.Remove(channelId);
        impl->PopReq(roomId, false);
    }
    voice::ResetChannel(job.m_channelId);
    LogNotice(L"Voicechat Deactivated :channelId(%u),relayId(%d),roomId(%u)",
              job.m_channelId, m_relayId, roomId);
    if (job.m_msgIndex != 0)
    {
        voicebridge::AccountSendDeactivateResult(job.m_reqUser, job.m_msgIndex, job.m_channelId, 0);
        voicebridge::BroadcastDeactivated(job.m_channelId, job.m_reqUser, 0);
    }
}

void RelayClientAgent::OnRelayAdmRegisterUserRes(uint32_t jobId, uint32_t result,
                                                 uint32_t roomId, uint32_t srcId, uint8_t* authKey)
{
    wchar_t keyHex[33] = L"";
    if (authKey) for (int i = 0; i < 16; ++i) swprintf(keyHex + i * 2, 3, L"%02x", authKey[i]);
    LogDebug(L"OnRegisterUserRes :jobId(%u),result(%u),roomid(%u),srcid(%u),authKey:%s",
             jobId, result, roomId, srcId, keyHex);
    voice::AgentImpl* impl = voice::implOf(this);
    if (!impl) return;
    Job job{};
    impl->jobs.Lock();
    bool found = impl->jobs.Find(jobId, job);
    if (found) impl->jobs.Remove(jobId);
    impl->jobs.Unlock();
    if (!found) { LogError(L"Invalid job :jobId(%u)", jobId); return; }

    auto sendStart = [&](uint32_t rc, int mute) {
        voicebridge::AccountSendStartResult(job.m_reqUser, job.m_msgIndex, job.m_channelId, rc,
                                            nullptr, 0, nullptr, 0, nullptr, 0, 0, mute);
    };
    auto systemKick = [&]() {
        uint32_t kj = impl->jobs.GetJobId(ncUuid(0, 0), 0, job.m_channelId, 0, 1, 0, 0);
        if (kj && impl->client) impl->client->KickUser(kj, roomId, srcId);
    };

    if (result == 0 || result == 3)
    {
        Room* room = impl->rooms.FindAndLock2(roomId);
        if (!room)
        {
            LogWarning(L"Invalid room :channelId(%u),relayId(%d),roomId(%u)",
                       job.m_channelId, m_relayId, roomId);
            sendStart(0x340, 0);
            return;
        }
        int mute = (room->m_countSpeaker >= room->m_maxSpeaker) || (room->m_muteType != 0);
        if (room->m_members.count(srcId))
        {
            impl->rooms.Unlock(room->m_channelId);
            systemKick();      // duplicate srcId -> by-system kick
            sendStart(0xFFFF, mute);
            return;
        }
        room->AddMember(srcId, job.m_reqUser, authKey, mute);
        impl->rooms.Unlock(room->m_channelId);

        RelayClientConfig cfg{};
        {
            std::lock_guard<std::mutex> lk(voice::s_poolLock);
            if (m_relayId >= 0 && m_relayId < (int)voice::s_relayServerList.size())
                cfg = voice::s_relayServerList[m_relayId];
        }
        wchar_t startedUser[64] = L"";
        job.m_reqUser.GetHexString(64, startedUser);
        LogNotice(L"Voicechat Started :channelId(%u),roomId(%u),userId(%s),srcId(%u)",
                  job.m_channelId, roomId, startedUser, srcId);
        int sendRc = voicebridge::AccountSendStartResult(job.m_reqUser, job.m_msgIndex,
                     job.m_channelId, 0, cfg.rendezvousServerAddr, (uint16_t)cfg.rendezvousServerPort,
                     cfg.relayServerAddr, (uint16_t)cfg.relayServerPort,
                     authKey, roomId, srcId, mute);
        if (sendRc != 0) { systemKick(); return; }
        voicebridge::BroadcastStarted(job.m_channelId, job.m_reqUser, srcId, mute);
        return;
    }
    if (result == 2 || result == 6)
    {
        if (Room* room = impl->rooms.FindAndLock2(roomId))
        {
            if (room->m_isValid)
            {
                uint32_t channelId = room->m_channelId;
                room->m_isValid = 0;
                impl->rooms.Unlock(channelId);
                ReqInfo ri; ri.msgId = job.m_msgIndex; ri.userId = job.m_reqUser;
                ri.channelId = channelId;
                voice::SystemCreateRoom(impl, channelId, roomId, job.m_reqUser);
                impl->PushReq(roomId, ri);
                return;
            }
            impl->rooms.Unlock(room->m_channelId);
        }
        sendStart(0x33F, 0);
        voicebridge::BroadcastDeactivated(job.m_channelId, ncUuid(0, 0), 0x384u + result);
        return;
    }
    sendStart(0x384u + result, 0);
}

void RelayClientAgent::OnRelayAdmPeerKickRes(uint32_t jobId, uint32_t result,
                                             uint32_t roomId, uint32_t srcId)
{
    LogDebug(L"OnKickUserRes :jobid(%u),result(%u),roomid(%u),srcid(%u)", jobId, result, roomId, srcId);
    voice::AgentImpl* impl = voice::implOf(this);
    if (!impl) return;
    Job job{};
    impl->jobs.Lock();
    bool found = impl->jobs.Find(jobId, job);
    if (found) impl->jobs.Remove(jobId);
    impl->jobs.Unlock();
    if (!found) { LogError(L"Invalid job :jobId(%u)", jobId); return; }

    if (result == 0 || result == 5)
    {
        if (Room* room = impl->rooms.FindAndLock2(roomId))
        {
            uint32_t channelId = room->m_channelId;
            room->KickUser(srcId);
            impl->rooms.Unlock(channelId);
            wchar_t stoppedUser[64] = L"";
            job.m_reqUser.GetHexString(64, stoppedUser);
            LogNotice(L"Voicechat Stopped :channelId(%u),roomId(%u),userId(%s),srcId(%u)",
                      channelId, roomId, stoppedUser, srcId);
            if (job.m_msgIndex != 0)
            {
                voicebridge::AccountSendStopResult(job.m_reqUser, job.m_msgIndex, channelId, 0);
                voicebridge::BroadcastStopped(channelId, job.m_reqUser);
            }
        }
        else
            voicebridge::AccountSendStopResult(job.m_reqUser, job.m_msgIndex, job.m_channelId, 0x340);
        return;
    }
    if (result == 2)
    {
        if (Room* room = impl->rooms.FindAndLock2(roomId))
        {
            uint32_t channelId = room->m_channelId;
            impl->rooms.Unlock(channelId);
            impl->rooms.Remove(channelId);
        }
        impl->PopReq(roomId, false);
        voice::ResetChannel(job.m_channelId);
        voicebridge::BroadcastDeactivated(job.m_channelId, ncUuid(0, 0), 0x384u + 2);
        if (job.m_msgIndex != 0)
            voicebridge::AccountSendStopResult(job.m_reqUser, job.m_msgIndex, job.m_channelId, 0x384u + result);
        return;
    }
    wchar_t hex[64] = L""; job.m_reqUser.GetHexString(64, hex);
    LogError(L"KickUser Fail :channelId(%u),userId(%s),errCode(%d)", job.m_channelId, hex, (int)result);
    if (job.m_msgIndex != 0)
        voicebridge::AccountSendStopResult(job.m_reqUser, job.m_msgIndex, job.m_channelId, 0x384u + result);
}

void RelayClientAgent::OnRelayAdmRoomDestroyed(uint32_t roomId)
{
    LogWarning(L"Room Destroyed :roomId(%u)", roomId);
    voice::AgentImpl* impl = voice::implOf(this);
    if (!impl) return;
    Room* room = impl->rooms.FindAndLock2(roomId);
    if (!room) return;
    room->m_isValid = 0;
    uint32_t channelId = room->m_channelId;
    bool reCreate = room->m_deleteReq == 0;
    impl->rooms.Unlock(channelId);
    if (reCreate)
    {
        uint32_t jobId = impl->jobs.GetJobId(ncUuid(0, 0), 0, channelId, 0, 1, 0, 0);
        SessionRoomConf conf;
        conf.timeStamp = ::GetTickCount();
        conf.usercount = 0;
        conf.maxUserCount = voicebridge::Account_GetChannelMaxUserLimit();
        if (jobId && impl->client) impl->client->CreateSessionRoom(jobId, conf);
        else impl->jobs.Remove(jobId);
    }
}

void RelayClientAgent::OnDisconnected()
{
    voice::AgentImpl* impl = voice::implOf(this);
    if (!impl) return;
    impl->connected = false;
    LogError(L"JobMng::RemoveAll");
    for (const Job& j : impl->jobs.TakeAll())
    {
        if (j.m_reqType >= 1 && j.m_reqType <= 4)
        {
            switch (j.m_reqType)
            {
            case 1: voicebridge::AccountSendActivateResult(j.m_reqUser, j.m_msgIndex, j.m_channelId,
                        0x348, j.m_transportType, 0, 0); break;
            case 2: voicebridge::AccountSendDeactivateResult(j.m_reqUser, j.m_msgIndex, j.m_channelId, 0x348); break;
            case 3: voicebridge::AccountSendStartResult(j.m_reqUser, j.m_msgIndex, j.m_channelId, 0x348,
                        nullptr, 0, nullptr, 0, nullptr, 0, 0, 0); break;
            case 4: voicebridge::AccountSendStopResult(j.m_reqUser, j.m_msgIndex, j.m_channelId, 0x348); break;
            }
        }
    }
    impl->PopReqAll();
}

// ===========================================================================
// The seven C2S handlers
// ===========================================================================
namespace voice
{
static uint32_t ClampMaxSpeaker(uint32_t requested, uint32_t channelId, const wchar_t* handlerName)
{
    uint32_t limit = 0;
    void* ch = voicebridge::ChannelMng_FindAndLock(channelId);
    if (ch) limit = voicebridge::Channel_MaxMember(ch);
    voicebridge::ChannelMng_Unlock(channelId);
    LogDebug(L"Recv_%s :channelMaxMemberCount(%d)", handlerName, (int)limit);
    uint32_t cap = voicebridge::Account_GetChannelMaxSpeakerLimit();
    if (requested > limit)
    {
        LogInfo(L"Recv_%s :input maxSpeaker(%d) / channelMaxMemberCount(%d)",
                handlerName, (int)requested, (int)limit);
        requested = limit;
    }
    if (requested > cap)
    {
        LogInfo(L"Recv_%s :input maxSpeaker(%d) / config maxSpeaker(%d)",
                handlerName, (int)requested, (int)cap);
        requested = cap;
    }
    return requested;
}

// VOICE_CHAT ENABLE="false" (shipped config): CreateRelayClients is never
// called, s_enabled stays false, and the handler returns 1 without answering
// or touching a relay - exactly the inert behaviour of the stock build.
int Handler_Activate(Session* s, int /*ignored*/, char* buf)
{
    if (!IsEnabled()) return 1;
    ReadPacket_C2S_ACTIVATE_VOICECHAT p;
    if (!p.Read((const unsigned char*)buf))
    { LogError(L"Failed to read packet(type:%d)", p._type); return 1; }
    LogVoiceC2S(buf, s->uuid, L"Activate Voice Chat");
    p.maxSpeaker = ClampMaxSpeaker(p.maxSpeaker, p.channelId, L"C2S_ACTIVATE_VOICECHAT");
    wchar_t hex[64] = L""; s->uuid.GetHexString(64, hex);
    LogDebug(L"Recv_C2S_ACTIVATE_VOICECHAT :uuid(%s),msgIndex(%u),channelId(%u),"
             L"transportType(%d),maxSpeaker(%d),muteType(%d)",
             hex, p.msgIndex, p.channelId, (int)p.transportType, (int)p.maxSpeaker, (int)p.muteType);
    int ret = RelayClientAgent::ACTIVATE_VOICECHAT(s->uuid, (int)p.msgIndex, p.channelId,
                                                   p.transportType, p.maxSpeaker, p.muteType);
    if (ret != 0)
        voicebridge::SendActivateResult(s, (int)p.msgIndex, p.channelId, (uint32_t)ret,
                                        p.transportType, p.maxSpeaker, p.muteType);
    return 0;
}

int Handler_Deactivate(Session* s, int /*ignored*/, char* buf)
{
    if (!IsEnabled()) return 1;
    ReadPacket_C2S_DEACTIVATE_VOICECHAT p;
    if (!p.Read((const unsigned char*)buf))
    { LogError(L"Failed to read packet(type:%d)", p._type); return 1; }
    LogVoiceC2S(buf, s->uuid, L"Deactivate Voice Chat");
    wchar_t hex[64] = L""; s->uuid.GetHexString(64, hex);
    LogDebug(L"Recv_C2S_DEACTIVATE_VOICECHAT :uuid(%s),msgIndex(%u),channelId(%u)",
             hex, p.msgIndex, p.channelId);
    int ret = RelayClientAgent::DEACTIVATE_VOICECHAT(s->uuid, (int)p.msgIndex, p.channelId);
    if (ret != 0) voicebridge::SendDeactivateResult(s, (int)p.msgIndex, p.channelId, (uint32_t)ret);
    return 0;
}

int Handler_Start(Session* s, int /*ignored*/, char* buf)
{
    if (!IsEnabled()) return 1;
    ReadPacket_C2S_START_VOICECHAT p;
    if (!p.Read((const unsigned char*)buf))
    { LogError(L"Failed to read packet(type:%d)", p._type); return 1; }
    LogVoiceC2S(buf, s->uuid, L"Start Voice Chat");
    wchar_t hex[64] = L""; s->uuid.GetHexString(64, hex);
    LogDebug(L"Recv_C2S_START_VOICECHAT :uuid(%s),msgIndex(%u),channelId(%u)",
             hex, p.msgIndex, p.channelId);
    int ret = RelayClientAgent::START_VOICECHAT(s->uuid, (int)p.msgIndex, p.channelId);
    if (ret != 0)
        voicebridge::SendStartResult(s, (int)p.msgIndex, p.channelId, (uint32_t)ret,
                                     nullptr, 0, nullptr, 0, nullptr, 0, 0, 0);
    return 0;
}

int Handler_Stop(Session* s, int /*ignored*/, char* buf)
{
    if (!IsEnabled()) return 1;
    ReadPacket_C2S_STOP_VOICECHAT p;
    if (!p.Read((const unsigned char*)buf))
    { LogError(L"Failed to read packet(type:%d)", p._type); return 1; }
    LogVoiceC2S(buf, s->uuid, L"Stop Voice Chat");
    wchar_t hex[64] = L""; s->uuid.GetHexString(64, hex);
    LogDebug(L"Recv_C2S_STOP_VOICECHAT :uuid(%s),msgIndex(%u),channelId(%u)",
             hex, p.msgIndex, p.channelId);
    int ret = RelayClientAgent::STOP_VOICECHAT(s->uuid, (int)p.msgIndex, p.channelId);
    if (ret != 0) voicebridge::SendStopResult(s, (int)p.msgIndex, p.channelId, (uint32_t)ret);
    return 0;
}

int Handler_Mute(Session* s, int /*ignored*/, char* buf)
{
    if (!IsEnabled()) return 1;
    ReadPacket_C2S_MUTE_USER p;
    if (!p.Read((const unsigned char*)buf))
    { LogError(L"Failed to read packet(type:%d)", p._type); return 1; }
    LogVoiceC2S(buf, s->uuid, L"Mute User");
    ncUuid target(s->uuid.GetServerId(), p.gameUserId);
    wchar_t hex[64] = L""; s->uuid.GetHexString(64, hex);
    LogDebug(L"Recv_C2S_MUTE_USER :uuid(%s),msgIndex(%u),channelId(%u),targetId(%I64u)",
             hex, p.msgIndex, p.channelId, (unsigned long long)p.gameUserId);
    int ret = RelayClientAgent::MUTE_USER(s->uuid, (int)p.msgIndex, p.channelId, target);
    if (ret != 0) voicebridge::SendMuteResult(s, (int)p.msgIndex, p.channelId, target, (uint32_t)ret);
    return 0;
}

int Handler_Unmute(Session* s, int /*ignored*/, char* buf)
{
    if (!IsEnabled()) return 1;
    ReadPacket_C2S_UNMUTE_USER p;
    if (!p.Read((const unsigned char*)buf))
    { LogError(L"Failed to read packet(type:%d)", p._type); return 1; }
    LogVoiceC2S(buf, s->uuid, L"Unmute User");
    ncUuid target(s->uuid.GetServerId(), p.gameUserId);
    wchar_t hex[64] = L""; s->uuid.GetHexString(64, hex);
    LogDebug(L"Recv_C2S_UNMUTE_USER :uuid(%s),msgIndex(%u),channelId(%u),targetId(%I64u)",
             hex, p.msgIndex, p.channelId, (unsigned long long)p.gameUserId);
    int ret = RelayClientAgent::UNMUTE_USER(s->uuid, (int)p.msgIndex, p.channelId, target);
    if (ret != 0) voicebridge::SendUnmuteResult(s, (int)p.msgIndex, p.channelId, target, (uint32_t)ret);
    return 0;
}

int Handler_ChangeProperty(Session* s, int /*ignored*/, char* buf)
{
    if (!IsEnabled()) return 1;
    ReadPacket_C2S_CHANGE_VOICECHAT_PROPERTY p;
    if (!p.Read((const unsigned char*)buf))
    { LogError(L"Failed to read packet(type:%d)", p._type); return 1; }
    LogVoiceC2S(buf, s->uuid, L"Change VoiceChat Property");
    wchar_t hex[64] = L""; s->uuid.GetHexString(64, hex);
    LogInfo(L"Recv_C2S_CHANGE_VOICECHAT_PROPERTY :uuid(%s),msgIndex(%u),channelId(%u),"
            L"maxSpeaker(%d),muteType(%d),propertyFlag(%d)",
            hex, p.msgIndex, p.channelId, (int)p.maxSpeaker, (int)p.muteType, (int)p.propertyFlag);
    p.maxSpeaker = ClampMaxSpeaker(p.maxSpeaker, p.channelId, L"C2S_CHANGE_VOICECHAT_PROPERTY");
    int ret = RelayClientAgent::CHANGE_PROPERTY(s->uuid, (int)p.msgIndex, p.channelId,
                                                p.maxSpeaker, p.muteType, p.propertyFlag);
    if (ret != 0) voicebridge::SendChangePropertyResult(s, (int)p.msgIndex, (uint32_t)ret);
    return 0;
}

// ---------------------------------------------------------------------------
// Lifecycle: create/connect agents, watchdog threads
// ---------------------------------------------------------------------------
int CreateRelayAgents(IoThreadPool* /*pool*/, int /*count*/)
{
    std::vector<RelayClientConfig> configs;
    std::string configPath;
    if (!LoadRelayClientConfigAuto(configs, voice::s_globals, &configPath) || configs.empty())
    {
        // No relay definitions: leave IsEnabled() false so even a dispatcher
        // that was wired to the voice handlers stays completely inert.
        voice::s_enabled = false;
        LogNoticeA("Voice chatting [ENABLED] but no RelayClient.xml - subsystem inert.");
        return 0;
    }
    LogNoticeA("Voice chatting relay config loaded from %s", configPath.c_str());
    voice::s_stop = false;
    voice::s_relayServerList = configs;
    for (size_t i = 0; i < configs.size(); ++i)
    {
        RelayClientAgent* agent = new RelayClientAgent();
        agent->m_relayId = (int)i;
        agent->m_impl = new voice::AgentImpl(agent);
        voice::AgentImpl* impl = voice::implOf(agent);
        impl->config = configs[i];
        impl->client = IRelayClient::Alloc(impl->listener.get());
        if (impl->client &&
            impl->client->Connect(configs[i].adminServerAddr, (uint16_t)configs[i].adminServerPort))
        {
            impl->connected = true;
            LogNotice(L"RelayServer[%d] connected.", (int)i);
        }
        else
        {
            impl->connected = false;
            LogWarning(L"RelayServer[%d] connect fail.", (int)i);
        }
        std::lock_guard<std::mutex> lk(voice::s_poolLock);
        if (configs[i].transportType == 2) voice::s_relayAgents.push_back(agent);
        else voice::s_p2pAgents.push_back(agent);
    }
    voice::s_enabled = true;
    voice::s_timeoutThread = std::thread([] {
        while (!voice::s_stop.load())
        {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            if (voice::s_globals.responseTimeout <= 0) continue;
            unsigned long now = ::GetTickCount();
            std::vector<RelayClientAgent*> all;
            {
                std::lock_guard<std::mutex> lk(voice::s_poolLock);
                all = voice::s_p2pAgents;
                all.insert(all.end(), voice::s_relayAgents.begin(), voice::s_relayAgents.end());
            }
            for (RelayClientAgent* a : all)
            {
                voice::AgentImpl* impl = voice::implOf(a);
                if (!impl) continue;
                impl->jobs.Lock();
                auto expired = impl->jobs.TakeExpired(now, voice::s_globals.responseTimeout);
                impl->jobs.Unlock();
                for (const Job& j : expired)
                {
                    if (j.m_reqType < 1 || j.m_reqType > 4) continue;  // reqType 0 is silent
                    wchar_t hex[64] = L""; j.m_reqUser.GetHexString(64, hex);
                    LogError(L"Job Timeout :jobId(%u),reqType(%d),reqUser(%s),msgId(%d),channelId(%u)",
                             j.m_jobId, j.m_reqType, hex, j.m_msgIndex, j.m_channelId);
                    switch (j.m_reqType)
                    {
                    case 1: voicebridge::AccountSendActivateResult(j.m_reqUser, j.m_msgIndex,
                                j.m_channelId, 0x349, j.m_transportType, 0, 0); break;
                    case 2: voicebridge::AccountSendDeactivateResult(j.m_reqUser, j.m_msgIndex,
                                j.m_channelId, 0x349); break;
                    case 3: voicebridge::AccountSendStartResult(j.m_reqUser, j.m_msgIndex,
                                j.m_channelId, 0x349, nullptr, 0, nullptr, 0, nullptr, 0, 0, 0); break;
                    case 4: voicebridge::AccountSendStopResult(j.m_reqUser, j.m_msgIndex,
                                j.m_channelId, 0x349); break;
                    }
                    // quirk §11.2: channel->voiceState is deliberately not reset.
                }
            }
        }
    });
    voice::s_keepAliveThread = std::thread([] {
        // The original's KeepAlive period is s_connectTimeout * 1000 ms and is
        // 0 when the XML omits CONNECT_TIMEOUT (BSS default, REPORT_voice.md §5).
        // A zero period would busy-spin, so clamp to one second.
        int period = voice::s_globals.connectTimeout > 0 ? voice::s_globals.connectTimeout : 1;
        while (!voice::s_stop.load())
        {
            std::this_thread::sleep_for(std::chrono::seconds(period));
            std::vector<RelayClientAgent*> all;
            {
                std::lock_guard<std::mutex> lk(voice::s_poolLock);
                all = voice::s_p2pAgents;
                all.insert(all.end(), voice::s_relayAgents.begin(), voice::s_relayAgents.end());
            }
            for (RelayClientAgent* a : all)
            {
                voice::AgentImpl* impl = voice::implOf(a);
                if (!impl || (impl->client && impl->client->IsConnected())) continue;
                // ConnectTcpSessionHandler in the original releases the old
                // IRelayClient and allocs a fresh one on every (re)connect.
                // Do the same: RelayClientImpl owns a receive thread, so
                // reconnecting the same object would overwrite the thread
                // handle while the old recv loop is still running.
                if (impl->client) IRelayClient::Release(impl->client);
                impl->client = IRelayClient::Alloc(impl->listener.get());
                impl->connected = false;
                if (impl->client &&
                    impl->client->Connect(impl->config.adminServerAddr,
                                          (uint16_t)impl->config.adminServerPort))
                {
                    impl->connected = true;
                    LogNotice(L"RelayServer[%d] reconnect.", a->m_relayId);
                }
                else
                    LogWarning(L"RelayServer[%d] reconnect fail.", a->m_relayId);
            }
        }
    });
    return 1;
}

int StopRelayAgents()
{
    voice::s_enabled = false;   // handlers become inert again immediately
    voice::s_stop = true;
    if (voice::s_timeoutThread.joinable()) voice::s_timeoutThread.join();
    if (voice::s_keepAliveThread.joinable()) voice::s_keepAliveThread.join();
    std::lock_guard<std::mutex> lk(voice::s_poolLock);
    auto stopAll = [](std::vector<RelayClientAgent*>& pool) {
        for (RelayClientAgent* a : pool)
        {
            voice::AgentImpl* impl = voice::implOf(a);
            if (impl && impl->client) { impl->client->Disconnect(); IRelayClient::Release(impl->client); }
            delete impl;
            delete a;
        }
        pool.clear();
    };
    stopAll(voice::s_p2pAgents);
    stopAll(voice::s_relayAgents);
    LogNoticeA("Voice chatting [STOPPED]");
    return 0;
}
} // namespace voice
