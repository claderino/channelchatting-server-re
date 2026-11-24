// ============================================================================
// voice/VoiceBridge.cpp - implements voicebridge::* by calling the original
// qualified symbols.  This file deliberately does NOT include chat/Domain.h
// or servers/Servers.h: declaring the foreign classes locally keeps this
// subsystem independent of files owned by other agents while producing the
// exact same MSVC-mangled symbols for their static/instance methods.
// ============================================================================
#include "VoiceBridge.h"
#include <cstddef>

// Foreign class declarations with the original PDB field order / signatures.
class Session;

class Channel
{
public:
    uint32_t channelId;            // +0x000
    wchar_t  channelName[65];      // +0x004
    uint32_t race;                 // +0x088
    uint16_t maxMember;            // +0x08C
    uint32_t flags;                // +0x090
    wchar_t  password[17];         // +0x094
    uint32_t guildId;              // +0x0B8
    ncUuid   opId;                 // +0x0C0
    char     padA[0x11C - 0x0D0];   // banned + member + chatGuard
    uint32_t voiceState;           // +0x11C
};
static_assert(offsetof(Channel, maxMember)  == 0x08C, "Channel layout");
static_assert(offsetof(Channel, flags)      == 0x090, "Channel layout");
static_assert(offsetof(Channel, opId)       == 0x0C0, "Channel layout");
static_assert(offsetof(Channel, voiceState) == 0x11C, "Channel layout");

class ChannelMng
{
public:
    static ChannelMng& GetInstance();
    Channel* FindAndLock(uint32_t channelId);
    void Unlock(uint32_t channelId);
};

class AccountServer
{
public:
    static uint32_t GetChannelMaxSpeakerLimit();
    static uint32_t GetChannelMaxUserLimit();

    static int Send_S2C_ACTIVATE_VOICECHAT_RESULT(ncUuid, int, uint32_t, uint32_t, int, uint32_t, int);
    static int Send_S2C_DEACTIVATE_VOICECHAT_RESULT(ncUuid, int, uint32_t, uint32_t);
    static int Send_S2C_START_VOICECHAT_RESULT(ncUuid, int, uint32_t, uint32_t,
                                               char*, uint16_t, char*, uint16_t,
                                               uint8_t*, uint32_t, uint32_t, int);
    static int Send_S2C_STOP_VOICECHAT_RESULT(ncUuid, int, uint32_t, uint32_t);
    static int Send_S2C_MUTE_USER_RESULT(ncUuid, int, uint32_t, ncUuid, uint32_t);
    static int Send_S2C_UNMUTE_USER_RESULT(ncUuid, int, uint32_t, ncUuid, uint32_t);
    static int Send_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT(ncUuid, int, uint32_t);

    static int BroadcastVoicechatActivated(uint32_t, ncUuid, int, uint32_t, int);
    static int BroadcastVoicechatDeactivated(uint32_t, ncUuid, int);
    static int BroadcastVoicechatStarted(uint32_t, ncUuid, uint32_t, int);
    static int BroadcastVoicechatStopped(uint32_t, ncUuid);
    static int BroadcastUserMuted(uint32_t, ncUuid, ncUuid);
    static int BroadcastUserUnmuted(uint32_t, ncUuid, ncUuid);
    static int BroadcastVoicechatPropertyChanged(uint32_t, ncUuid, uint32_t, int, int);
};

class ChattingPacketParserHandler
{
public:
    static ChattingPacketParserHandler& GetInstance();
    int Send_S2C_ACTIVATE_VOICECHAT_RESULT(Session*, int, uint32_t, uint32_t, int, uint32_t, int);
    int Send_S2C_DEACTIVATE_VOICECHAT_RESULT(Session*, int, uint32_t, uint32_t);
    int Send_S2C_START_VOICECHAT_RESULT(Session*, int, uint32_t, uint32_t,
                                        char*, uint16_t, char*, uint16_t,
                                        uint8_t*, uint32_t, uint32_t, int);
    int Send_S2C_STOP_VOICECHAT_RESULT(Session*, int, uint32_t, uint32_t);
    int Send_S2C_MUTE_USER_RESULT(Session*, int, uint32_t, ncUuid, uint32_t);
    int Send_S2C_UNMUTE_USER_RESULT(Session*, int, uint32_t, ncUuid, uint32_t);
    int Send_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT(Session*, int, uint32_t);

    // Original dispatcher member names; forwarding bodies below.
    int Recv_C2S_ACTIVATE_VOICECHAT(Session* s, int i, char* b)
    { return voicebridge::Handler_Activate(s, i, b); }
    int Recv_C2S_DEACTIVATE_VOICECHAT(Session* s, int i, char* b)
    { return voicebridge::Handler_Deactivate(s, i, b); }
    int Recv_C2S_START_VOICECHAT(Session* s, int i, char* b)
    { return voicebridge::Handler_Start(s, i, b); }
    int Recv_C2S_STOP_VOICECHAT(Session* s, int i, char* b)
    { return voicebridge::Handler_Stop(s, i, b); }
    int Recv_C2S_MUTE_USER(Session* s, int i, char* b)
    { return voicebridge::Handler_Mute(s, i, b); }
    int Recv_C2S_UNMUTE_USER(Session* s, int i, char* b)
    { return voicebridge::Handler_Unmute(s, i, b); }
    int Recv_C2S_CHANGE_VOICECHAT_PROPERTY(Session* s, int i, char* b)
    { return voicebridge::Handler_ChangeProperty(s, i, b); }
};

namespace voicebridge
{
void* ChannelMng_FindAndLock(uint32_t channelId)
{
    ChannelMng& mng = ChannelMng::GetInstance();
    return (void*)mng.FindAndLock(channelId);
}
void ChannelMng_Unlock(uint32_t channelId)
{
    ChannelMng::GetInstance().Unlock(channelId);
}
uint16_t Channel_MaxMember(void* ch)   { return ch ? ((Channel*)ch)->maxMember : 0; }
uint32_t Channel_Flags(void* ch)       { return ch ? ((Channel*)ch)->flags : 0; }
void Channel_SetFlags(void* ch, uint32_t v) { if (ch) ((Channel*)ch)->flags = v; }
uint32_t Channel_VoiceState(void* ch)  { return ch ? ((Channel*)ch)->voiceState : 0; }
void Channel_SetVoiceState(void* ch, uint32_t v) { if (ch) ((Channel*)ch)->voiceState = v; }
ncUuid Channel_OpId(void* ch)          { return ch ? ((Channel*)ch)->opId : ncUuid(0, 0); }

uint32_t Account_GetChannelMaxSpeakerLimit() { return AccountServer::GetChannelMaxSpeakerLimit(); }
uint32_t Account_GetChannelMaxUserLimit()    { return AccountServer::GetChannelMaxUserLimit(); }

// S2C senders now live in VoiceSends.cpp (packets built in src/voice).
} // namespace voicebridge
