// ============================================================================
// ChannelOps.h — free channel operations and result codes (REPORT §6.4/§6.7,
// §12; rvas 0x102670 Leave, 0x102830 Join, 0x102A20 ChangeProperty,
// 0x102B70 Ban, 0x1025C0 Unban, 0x102500 ChangeOperator).
// ============================================================================
#pragma once
#include "Domain.h"

namespace chatdomain
{
    enum ChannelResult : uint32_t
    {
        CH_OK                 = 0x000,
        CH_NOT_FOUND          = 0x2BC,  // 700 channel not found
        CH_RACE_MISMATCH      = 0x2BD,  // 701
        CH_MAXMEMBER_RANGE    = 0x2BE,  // 702
        CH_WRONG_PASSWORD     = 0x2BF,  // 703
        CH_PASSWORD_TOO_LONG  = 0x2C0,  // 704
        CH_NAME_EXISTS        = 0x2C1,  // 705
        CH_ALREADY_MEMBER     = 0x2C2,  // 706
        CH_BANNED             = 0x2C3,  // 707
        CH_NOT_MEMBER         = 0x2C4,  // 708
        CH_NOT_BANNED         = 0x2C5,  // 709 (disasm:L292241, UnbanFromChannel)
        CH_NOT_OPERATOR       = 0x2C6,  // 710
        CH_FULL               = 0x2C7,  // 711
        CH_CLOSED             = 0x2CD,  // 717
        CH_GUILD_AUTH_FAILED  = 0x38F,  // 911
    };

    // AccountServer limit mirror.  Defaults are the original's logged values;
    // the servers layer can push the XML-configured values in at startup.
    uint32_t ChannelMaxUserLimit();
    uint32_t OpenChannelMaxUserLimit();
    uint32_t ChannelMaxSpeakerLimit();
    void SetChannelMaxUserLimit(uint32_t value);
    void SetOpenChannelMaxUserLimit(uint32_t value);
    void SetChannelMaxSpeakerLimit(uint32_t value);
}

int JoinChannel(Channel* channel, ncUuid uuid, uint32_t race, const wchar_t* password);
int LeaveChannel(Channel* channel, ncUuid uuid, bool* outEmpty, bool* outOpChanged);
int BanFromChannel(Channel* channel, ncUuid op, ncUuid target);
int UnbanFromChannel(Channel* channel, ncUuid op, ncUuid target);
int ChangeChannelProperty(Channel* channel, ncUuid op, int isPublic,
                          const wchar_t* password, int maxMember, int propertyFlag);
int ChangeChannelOperator(Channel* channel, ncUuid op, ncUuid newOp);
