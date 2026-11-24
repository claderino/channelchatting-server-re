// ============================================================================
// ChatDomainBridge.cpp — the extern "C++" surface consumed by the protocol
// layer (src/protocol/ChattingPacketParserHandler.cpp, namespace ChatDomain).
// Only the registry / channel-domain entry points are implemented here;
// authentication, broadcast and voice entry points belong to other agents.
// ============================================================================
#include "Registries.h"
#include "../util/Log.h"
#include "ChannelOps.h"
#include "Papering.h"
#include <vector>
#include <string>
#include <utility>

namespace ChatDomain
{
    User* UserCache_FindAndLock(ncUuid uuid)
    {
        return UserCache::GetInstance().FindAndLock(uuid);
    }
    User* UserCache_FindAndLockName(const wchar_t* name)
    {
        return UserCache::GetInstance().FindAndLock(name);
    }
    User* UserCache_AddAndLock(ncUuid uuid, const wchar_t* name, bool* added)
    {
        return UserCache::GetInstance().AddAndLock(uuid, name, added);
    }
    void UserCache_Unlock(ncUuid uuid)
    {
        UserCache::GetInstance().Unlock(uuid);
    }
    ncUuid UserCache_GetUserId(const wchar_t* name)
    {
        return UserCache::GetInstance().GetUserId(name);
    }
    User* UserCache_GetUser(ncUuid uuid)
    {
        return UserCache::GetInstance().GetUser(uuid);
    }

    Session* SessionMng_FindAndLock(ncUuid uuid)
    {
        return SessionMng::GetInstance().FindAndLock(uuid);
    }
    bool SessionMng_Add(Session* session)
    {
        return SessionMng::GetInstance().Add(session);
    }
    void SessionMng_Unlock(ncUuid uuid)
    {
        SessionMng::GetInstance().Unlock(uuid);
    }
    Session* LoginReq_FindAndLock(ncUuid uuid)
    {
        return LoginReqSessionMng::GetInstance().FindAndLock(uuid);
    }
    bool LoginReq_AddAndLock(ncUuid uuid, Session* session, bool* added)
    {
        return LoginReqSessionMng::GetInstance().AddAndLock(uuid, session, added);
    }
    bool LoginReq_Remove(ncUuid uuid, int code)
    {
        return LoginReqSessionMng::GetInstance().Remove(uuid, code);
    }
    void LoginReq_Unlock(ncUuid uuid)
    {
        LoginReqSessionMng::GetInstance().Unlock(uuid);
    }

    Channel* ChannelMng_FindAndLock(const wchar_t* name)
    {
        return ChannelMng::GetInstance().FindAndLock(name);
    }
    Channel* ChannelMng_FindAndLock(uint32_t channelId)
    {
        return ChannelMng::GetInstance().FindAndLock(channelId);
    }
    void ChannelMng_Unlock(uint32_t channelId)
    {
        ChannelMng::GetInstance().Unlock(channelId);
    }
    bool ChannelMng_Remove(uint32_t channelId)
    {
        return ChannelMng::GetInstance().Remove(channelId);
    }
    void ChannelMng_IncrementChatting()
    {
        ChannelMng::GetInstance().IncrementChatting();
    }
    void ChannelMng_IncrementChannelDestroyed()
    {
        ChannelMng::GetInstance().IncrementChannelDestroyed();
    }
    bool ChannelMng_Search(const wchar_t* pattern, std::vector<uint32_t>* out)
    {
        if (!out) return false;
        out->clear();
        Array<unsigned int, unsigned int, 1, 0> ids;
        if (!ChannelMng::GetInstance().Search(pattern, ids)) return false;
        *out = ids.Keys();
        return true;
    }
    void ChannelMng_SetChannelPublic(uint32_t channelId, const wchar_t* name, int isPublic)
    {
        ChannelMng::GetInstance().SetChannelPublic(channelId, name, isPublic);
    }

    int JoinChannel(Channel* channel, ncUuid uuid, uint32_t race, const wchar_t* password)
    {
        return ::JoinChannel(channel, uuid, race, password);
    }
    int JoinOpenChannel(ncUuid uuid, const wchar_t* name, uint32_t race, uint32_t* outChannelId)
    {
        if (outChannelId) *outChannelId = 0;
        if (!name) return chatdomain::CH_NOT_FOUND;
        ChannelMng& mgr = ChannelMng::GetInstance();

        Channel* channel = mgr.FindAndLock(name);
        bool added = false;
        if (!channel)
        {
            channel = mgr.AddAndLock2(name, &added);
            if (!channel)
            {
                // Name was taken between the two lookups.
                channel = mgr.FindAndLock(name);
                if (!channel) return chatdomain::CH_NOT_FOUND;
            }
            else if (added)
            {
                channel->race = race;
                channel->opId = uuid;
            }
        }
        const uint32_t id = channel->channelId;

        const int rc = ::JoinChannel(channel, uuid, race, nullptr);
        mgr.Unlock(id);
        if (outChannelId) *outChannelId = id;
        return rc;
    }

    bool RequestCreateChannel(ncUuid requester, const wchar_t* name,
                              bool isPublic, bool isVoice, const wchar_t* password,
                              uint32_t, uint64_t, uint64_t, uint32_t race,
                              uint16_t, uint32_t* outChannelId)
    {
        if (outChannelId) *outChannelId = 0;
        if (!name) return false;
        ChannelMng& mgr = ChannelMng::GetInstance();
        if (Channel* existing = mgr.FindAndLock(name))
        {
            const uint32_t id = existing->channelId;
            mgr.Unlock(id);
            if (outChannelId) *outChannelId = id;
            return false;
        }
        bool added = false;
        Channel* channel = mgr.AddAndLock(name, (unsigned char)(isPublic ? 1 : 0), &added);
        if (!channel || !added)
        {
            if (channel) mgr.Unlock(channel->channelId);
            return false;
        }
        channel->race = race;
        channel->opId = requester;
        channel->member.Add(requester);   // creator joins their own channel (op + member)
        if (isVoice) channel->voiceState = 1;
        if (password)
            CopyString(channel->password, password);
        if (outChannelId) *outChannelId = channel->channelId;
        mgr.Unlock(channel->channelId);
        return true;
    }

    int LeaveChannel(Channel* channel, ncUuid uuid, bool* empty, bool* opChanged)
    {
        return ::LeaveChannel(channel, uuid, empty, opChanged);
    }
    int BanFromChannel(Channel* channel, ncUuid op, ncUuid banned)
    {
        return ::BanFromChannel(channel, op, banned);
    }
    int UnbanFromChannel(Channel* channel, ncUuid op, ncUuid banned)
    {
        return ::UnbanFromChannel(channel, op, banned);
    }
    int ChangeChannelProperty(Channel* channel, ncUuid op, uint8_t isPublic,
                              const wchar_t* password, uint16_t maxMember, uint8_t flag)
    {
        return ::ChangeChannelProperty(channel, op, (int)isPublic, password,
                                       (int)maxMember, (int)flag);
    }
    int ChangeChannelOperator(Channel* channel, ncUuid op, ncUuid newOp)
    {
        return ::ChangeChannelOperator(channel, op, newOp);
    }
    ChannelMember* Channel_FindMember(Channel* channel, ncUuid uuid)
    {
        return channel ? channel->member.Find(uuid) : nullptr;
    }
    void Channel_GetMembers(Channel* channel, std::vector<ncUuid>* out)
    {
        if (channel) channel->GetMembers(out);
        else if (out) out->clear();
    }
    void Channel_GetBanned(Channel* channel, std::vector<std::pair<ncUuid, std::wstring> >* out)
    {
        if (!out) return;
        out->clear();
        if (!channel) return;
        for (int i = 0; i < channel->banned.GetSize(); ++i)
        {
            const UserInfo& info = channel->banned[i];
            out->push_back(std::make_pair(info.m_uuid, std::wstring(info.m_chatName)));
        }
    }
}
