// ============================================================================
// voice/RoomMng.cpp - local room / job bookkeeping.
// ============================================================================
#include "RoomMng.h"
#include <windows.h>

// Room::MuteUser rva 0x3A290: 0x343 already muted, 0x341 not a member.
int Room::MuteUser(const ncUuid& target)
{
    for (auto& kv : m_members)
    {
        if (kv.second.userId == target)
        {
            if (kv.second.mute) return 0x343;
            kv.second.mute = 1;
            if (m_countSpeaker > 0) --m_countSpeaker;
            return 0;
        }
    }
    return 0x341;
}

// Room::UnmuteUser rva 0x3A380: 0x344 already unmuted, 0x345 room full.
int Room::UnmuteUser(const ncUuid& target)
{
    for (auto& kv : m_members)
    {
        if (kv.second.userId == target)
        {
            if (!kv.second.mute) return 0x344;
            if (m_countSpeaker >= m_maxSpeaker) return 0x345;
            kv.second.mute = 0;
            ++m_countSpeaker;
            return 0;
        }
    }
    return 0x341;
}

void Room::KickUser(uint32_t srcId)
{
    auto it = m_members.find(srcId);
    if (it == m_members.end()) return;
    if (!it->second.mute && m_countSpeaker > 0) --m_countSpeaker;
    m_members.erase(it);
}

void Room::AddMember(uint32_t srcId, const ncUuid& user, const uint8_t* authKey16, int mute)
{
    MemberInfo mi;
    mi.userId = user;
    mi.mute = mute;
    mi.authKey = nullptr;
    if (authKey16)
    {
        m_authKeyStore.push_back(std::vector<uint8_t>(authKey16, authKey16 + 16));
        mi.authKey = m_authKeyStore.back().data();
    }
    m_members[srcId] = mi;
    if (!mute) ++m_countSpeaker;
}

// ---------------------------------------------------------------------------
// RoomMng
// ---------------------------------------------------------------------------
Room* RoomMng::AddAndLock(uint32_t channelId, uint32_t roomId, bool* added)
{
    if (added) *added = false;
    std::lock_guard<std::mutex> lk(m_mapLock);
    if (m_byChannel.count(channelId) || m_byRoomId.count(roomId)) return nullptr;
    Room* r = new Room();
    r->m_channelId = channelId;
    r->m_roomId = roomId;
    m_byChannel[channelId] = r;
    m_byRoomId[roomId] = r;
    if (added) *added = true;
    ++m_actived;
    r->m_lock.lock();
    return r;
}

Room* RoomMng::FindAndLock(uint32_t channelId)
{
    std::lock_guard<std::mutex> lk(m_mapLock);
    auto it = m_byChannel.find(channelId);
    if (it == m_byChannel.end()) return nullptr;
    it->second->m_lock.lock();
    return it->second;
}

Room* RoomMng::FindAndLock2(uint32_t roomId)
{
    std::lock_guard<std::mutex> lk(m_mapLock);
    auto it = m_byRoomId.find(roomId);
    if (it == m_byRoomId.end()) return nullptr;
    it->second->m_lock.lock();
    return it->second;
}

bool RoomMng::Remove(uint32_t channelId)
{
    std::lock_guard<std::mutex> lk(m_mapLock);
    auto it = m_byChannel.find(channelId);
    if (it == m_byChannel.end()) return false;
    m_byRoomId.erase(it->second->m_roomId);
    delete it->second;
    m_byChannel.erase(it);
    if (m_actived > 0) --m_actived;
    ++m_deactived;
    return true;
}

void RoomMng::Unlock(uint32_t channelId)
{
    std::lock_guard<std::mutex> lk(m_mapLock);
    auto it = m_byChannel.find(channelId);
    if (it != m_byChannel.end()) it->second->m_lock.unlock();
}

uint32_t RoomMng::CreateSrcId(const ncUuid&)
{
    // (InterlockedIncrement(m_srcIdSeq)) | 0x80000000
    return (++m_srcIdSeq) | 0x80000000u;
}

// ---------------------------------------------------------------------------
// JobMng
// ---------------------------------------------------------------------------
uint32_t JobMng::GetJobId(const ncUuid& reqUser, int msgIndex, uint32_t channelId,
                          int reqType, int transportType, uint32_t maxSpeaker, int muteType)
{
    std::lock_guard<std::recursive_mutex> lk(m_lock);
    uint32_t jobId = (++m_jobIdSeq) | 0x80000000u;
    Job j{};
    j.m_jobId = jobId;
    j.m_msgIndex = msgIndex;
    j.m_reqUser = reqUser;
    j.m_channelId = channelId;
    j.m_reqType = reqType;
    j.m_reqTime = ::GetTickCount();
    j.m_transportType = transportType;
    j.m_maxSpeaker = maxSpeaker;
    j.m_muteType = muteType;
    if (!m_jobMap.emplace(jobId, j).second) return 0;
    return jobId;
}

bool JobMng::Find(uint32_t jobId, Job& out)
{
    std::lock_guard<std::recursive_mutex> lk(m_lock);
    auto it = m_jobMap.find(jobId);
    if (it == m_jobMap.end()) return false;
    out = it->second;
    return true;
}

void JobMng::Remove(uint32_t jobId)
{
    std::lock_guard<std::recursive_mutex> lk(m_lock);
    m_jobMap.erase(jobId);
}

std::vector<Job> JobMng::TakeExpired(unsigned long now, int timeoutSeconds)
{
    std::lock_guard<std::recursive_mutex> lk(m_lock);
    std::vector<Job> out;
    unsigned long threshold = (unsigned long)timeoutSeconds * 1000UL;
    for (auto it = m_jobMap.begin(); it != m_jobMap.end();)
    {
        if (now - it->second.m_reqTime > threshold)
        {
            out.push_back(it->second);
            it = m_jobMap.erase(it);
        }
        else ++it;
    }
    return out;
}

std::vector<Job> JobMng::TakeAll()
{
    std::lock_guard<std::recursive_mutex> lk(m_lock);
    std::vector<Job> out;
    for (auto& kv : m_jobMap) out.push_back(kv.second);
    m_jobMap.clear();
    return out;
}
