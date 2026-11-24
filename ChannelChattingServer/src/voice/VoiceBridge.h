// ============================================================================
// voice/VoiceBridge.h - narrow extern surface toward modules owned by other
// agents (ChannelMng / AccountServer / ChattingPacketParserHandler).
//
// Those classes are declared in chat/Domain.h, servers/Servers.h and
// protocol/ChattingPacketParserHandler.h, which are not owned by this
// subsystem.  VoiceBridge.cpp declares them with their ORIGINAL qualified
// names and exact PDB signatures; MSVC name mangling therefore resolves to
// the definitions supplied by those agents without this subsystem having to
// edit (or ODR-clash with) their headers.
// ============================================================================
#pragma once
#include <cstdint>
#include "../util/PacketPrimitives.h"
#include "VoiceSends.h"   // all S2C voice packets are built in src/voice

class Session;

namespace voicebridge
{
    // ChannelMng (rva 0x08020 / 0x07F90 / 0x07FE0)
    void*    ChannelMng_FindAndLock(uint32_t channelId);
    void     ChannelMng_Unlock(uint32_t channelId);

    // Channel field access (Channel+0x8C / +0x90 / +0xC0 / +0x11C).
    uint16_t Channel_MaxMember(void* channel);
    uint32_t Channel_Flags(void* channel);
    void     Channel_SetFlags(void* channel, uint32_t flags);
    uint32_t Channel_VoiceState(void* channel);
    void     Channel_SetVoiceState(void* channel, uint32_t state);
    ncUuid   Channel_OpId(void* channel);

    // AccountServer statics (rva 0xF2120 / 0xF21C0).
    uint32_t Account_GetChannelMaxSpeakerLimit();
    uint32_t Account_GetChannelMaxUserLimit();

    // S2C result/broadcast senders are declared in VoiceSends.h (included above).

    // The dispatcher (owned by another agent) calls these as members of
    // ChattingPacketParserHandler.  The forwarding definitions live in
    // VoiceBridge.cpp so the real header need not be touched here.
    int Handler_Activate(Session*, int ignoredMsgIndex, char* buf);
    int Handler_Deactivate(Session*, int ignoredMsgIndex, char* buf);
    int Handler_Start(Session*, int ignoredMsgIndex, char* buf);
    int Handler_Stop(Session*, int ignoredMsgIndex, char* buf);
    int Handler_Mute(Session*, int ignoredMsgIndex, char* buf);
    int Handler_Unmute(Session*, int ignoredMsgIndex, char* buf);
    int Handler_ChangeProperty(Session*, int ignoredMsgIndex, char* buf);
}

// Faithful standalone entry points ( voice/VoiceHandlers.cpp ).  The
// integrator may route the dispatcher to either these or the forwarding
// ChattingPacketParserHandler members above - use ONE path only.
namespace voice
{
    int Handler_Activate(Session*, int ignoredMsgIndex, char* buf);
    int Handler_Deactivate(Session*, int ignoredMsgIndex, char* buf);
    int Handler_Start(Session*, int ignoredMsgIndex, char* buf);
    int Handler_Stop(Session*, int ignoredMsgIndex, char* buf);
    int Handler_Mute(Session*, int ignoredMsgIndex, char* buf);
    int Handler_Unmute(Session*, int ignoredMsgIndex, char* buf);
    int Handler_ChangeProperty(Session*, int ignoredMsgIndex, char* buf);
}
