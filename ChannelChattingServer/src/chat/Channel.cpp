// ============================================================================
// Channel.cpp — free channel operations with the original result codes.
// disasm:L292401 JoinChannel, L292266 LeaveChannel, L292640 BanFromChannel,
// L292212 UnbanFromChannel, L292546 ChangeChannelProperty,
// L292143 ChangeChannelOperator.
// ============================================================================
#include "ChannelOps.h"
#include "Registries.h"

using namespace chatdomain;

int JoinChannel(Channel* channel, ncUuid uuid, uint32_t race, const wchar_t* password)
{
    if (!channel) return CH_NOT_FOUND;

    if (channel->member.Find(uuid))            return CH_ALREADY_MEMBER;   // 0x2C2
    if (channel->banned.Find(uuid))            return CH_BANNED;           // 0x2C3
    if (channel->member.GetSize() >= (int)channel->maxMember)
                                               return CH_FULL;             // 0x2C7
    if ((channel->flags & 0x2) && password &&
        wcscmp(channel->password, password) != 0)
                                               return CH_WRONG_PASSWORD;   // 0x2BF
    if (race != 0xFFFF && channel->race != race)
                                               return CH_RACE_MISMATCH;    // 0x2BD

    (void)channel->member.Add(uuid);
    return CH_OK;
}

int LeaveChannel(Channel* channel, ncUuid uuid, bool* outEmpty, bool* outOpChanged)
{
    if (outEmpty)     *outEmpty = false;
    if (outOpChanged) *outOpChanged = false;
    if (!channel) return CH_NOT_FOUND;

    const bool removed = channel->member.Remove(uuid);
    const bool empty   = channel->member.GetSize() == 0;
    if (outEmpty) *outEmpty = empty;

    if (!removed) return CH_NOT_MEMBER;                                    // 0x2C4

    if (!empty && channel->opId == uuid)
    {
        channel->opId = channel->member[0].uuid;   // first remaining member
        if (outOpChanged) *outOpChanged = true;
    }
    return CH_OK;
}

int BanFromChannel(Channel* channel, ncUuid op, ncUuid target)
{
    if (!channel) return CH_NOT_FOUND;
    if (op != channel->opId)                       return CH_NOT_OPERATOR; // 0x2C6
    if (!channel->member.Find(target))             return CH_NOT_MEMBER;   // 0x2C4
    if (channel->banned.Find(target))              return CH_BANNED;       // 0x2C3

    UserInfo info{};
    info.m_uuid = target;
    UserCache& cache = UserCache::GetInstance();
    if (User* user = cache.FindAndLock(target))
    {
        CopyString(info.m_chatName, user->chatName);
        cache.Unlock(target);
    }
    else
    {
        // Original writes an empty placeholder uuid + a fixed string when the
        // banned user is already offline (disasm:L292741, string 0x140120AD4).
        CopyString(info.m_chatName, L"");
    }

    (void)channel->banned.AddValue(target, info);
    (void)channel->member.Remove(target);

    // The operator hand-off is also done by the caller in the original; doing
    // it here is idempotent and keeps the channel consistent.
    if (channel->opId == target && channel->member.GetSize() > 0)
        channel->opId = channel->member[0].uuid;
    return CH_OK;
}

int UnbanFromChannel(Channel* channel, ncUuid op, ncUuid target)
{
    if (!channel) return CH_NOT_FOUND;
    if (op != channel->opId)                       return CH_NOT_OPERATOR; // 0x2C6
    if (!channel->banned.Find(target))             return CH_NOT_BANNED;   // 0x2C5
    (void)channel->banned.Remove(target);
    return CH_OK;
}

int ChangeChannelProperty(Channel* channel, ncUuid op, int isPublic,
                          const wchar_t* password, int maxMember, int propertyFlag)
{
    if (!channel) return CH_NOT_FOUND;
    if (op != channel->opId)                       return CH_NOT_OPERATOR; // 0x2C6

    const wchar_t* pass = password ? password : L"";
    bool changePassword = false;
    bool changeMax      = false;

    // disasm:L292564 — the password restriction applies to non-public changes.
    if (isPublic == 0 && (propertyFlag & 0x2))
    {
        changePassword = true;
        if (wcslen(pass) > 16)                     return CH_PASSWORD_TOO_LONG; // 0x2C0
    }
    // disasm:L292577 — maxMember is clamped to the AccountServer channel cap.
    if (propertyFlag & 0x4)
    {
        changeMax = true;
        if (maxMember < 2 || (uint32_t)maxMember > ChannelMaxUserLimit())
                                                   return CH_MAXMEMBER_RANGE;   // 0x2BE
    }

    if (changePassword)
    {
        if (pass[0] != L'\0')
        {
            channel->flags |= 0x2;
            CopyString(channel->password, pass);
        }
        else
        {
            channel->flags &= ~0x2u;
            channel->password[0] = L'\0';
        }
    }
    if (changeMax) channel->maxMember = (uint16_t)maxMember;
    return CH_OK;
}

int ChangeChannelOperator(Channel* channel, ncUuid op, ncUuid newOp)
{
    if (!channel) return CH_NOT_FOUND;
    if (op != channel->opId)                       return CH_NOT_OPERATOR; // 0x2C6
    if (!channel->member.Find(newOp))              return CH_NOT_MEMBER;   // 0x2C4
    channel->opId = newOp;
    return CH_OK;
}
