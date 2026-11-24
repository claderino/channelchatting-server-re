// ============================================================================
// voice/RoomMng.h - voice room roster, deferred START queue and async jobs.
//
// Layouts are the originals' (REPORT_voice.md §5 / REPORT_interserver.md §9.3):
//   Job        {jobId, msgIndex, reqUser, channelId, reqType, reqTime,
//                transportType, maxSpeaker, muteType}          (0x30 bytes)
//   MemberInfo {ncUuid userId, uint8_t* authKey, int32 mute}    (0x20 bytes)
//   ReqInfo    {int msgId, ncUuid userId, uint channelId}       (0x20 bytes)
// Job and MemberInfo are already declared in chat/Domain.h with the exact
// PDB field order, so they are reused here instead of being redefined.
// ============================================================================
#pragma once
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <mutex>
#include <vector>
#include "../chat/Domain.h"

// Queued START_VOICECHAT while a relay room is being re-created.
struct ReqInfo
{
    int32_t  msgId = 0;      // +0x00
    ncUuid   userId;         // +0x08
    uint32_t channelId = 0;  // +0x18
};

// One voice room.  m_members is keyed by the relay-provided srcId.
// m_countSpeaker counts unmuted members and must stay <= m_maxSpeaker.
struct Room
{
    uint32_t m_channelId = 0;
    uint32_t m_roomId = 0;
    int      m_transportType = 0;
    uint16_t m_maxSpeaker = 0;
    int      m_muteType = 0;
    uint32_t m_countSpeaker = 0;
    int      m_deleteReq = 0;
    int      m_isValid = 1;
    std::map<uint32_t, MemberInfo> m_members;

    // Deliberate fix for quirk §11.3: the original stores a pointer into the
    // relay callback's 16-byte stack buffer (dangling afterwards).  We keep
    // an owning copy but still expose the raw pointer, so WritePacket's
    // strlen() truncation at the first NUL remains observable.
    std::vector<std::vector<uint8_t>> m_authKeyStore;

    // rva 0x3A290 / 0x3A380 / 0x3A480
    int MuteUser(const ncUuid& target);
    int UnmuteUser(const ncUuid& target);
    void KickUser(uint32_t srcId);
    void AddMember(uint32_t srcId, const ncUuid& user, const uint8_t* authKey16, int mute);

    // Guarded by RoomMng::FindAndLock / Unlock.
    std::recursive_mutex m_lock;
};

// rva 0x3A6A0 / 0x3A660 / 0x3A680 / 0x3A710 / 0x3A750 / 0x3A7C0
class RoomMng
{
public:
    Room* AddAndLock(uint32_t channelId, uint32_t roomId, bool* added);
    Room* FindAndLock(uint32_t channelId);
    Room* FindAndLock2(uint32_t roomId);
    bool  Remove(uint32_t channelId);
    void  Unlock(uint32_t channelId);
    uint32_t CreateSrcId(const ncUuid& user);
    void  IncrementActived() { ++m_actived; }
    uint32_t GetActived() const { return m_actived; }
    uint32_t GetDeactived() const { return m_deactived; }

private:
    std::map<uint32_t, Room*> m_byChannel;
    std::map<uint32_t, Room*> m_byRoomId;
    std::mutex m_mapLock;
    uint32_t m_srcIdSeq = 0;
    uint32_t m_actived = 0;
    uint32_t m_deactived = 0;
};

// rva 0x3A920 / 0xC8B90 / 0xC8EE0.  Job::reqType:
// 1 CREATE, 2 DESTROY, 3 REGISTER, 4 KICK, 0 system/internal.
class JobMng
{
public:
    uint32_t GetJobId(const ncUuid& reqUser, int msgIndex, uint32_t channelId,
                      int reqType, int transportType, uint32_t maxSpeaker, int muteType);
    void Lock()   { m_lock.lock(); }
    void Unlock() { m_lock.unlock(); }
    bool Find(uint32_t jobId, Job& out);
    void Remove(uint32_t jobId);
    // Called with m_lock held by CheckTimeout/RemoveAll.
    std::vector<Job> TakeExpired(unsigned long now, int timeoutSeconds);
    std::vector<Job> TakeAll();

private:
    std::map<uint32_t, Job> m_jobMap;
    uint32_t m_jobIdSeq = 0;
    std::recursive_mutex m_lock;
};
