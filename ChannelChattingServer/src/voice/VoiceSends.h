// ============================================================================
// voice/VoiceSends.h - all S2C voice traffic is serialised HERE, in src/voice.
//
// The original reaches these packets through
// ChattingPacketParserHandler::Send_S2C_* / AccountServer::Send_S2C_* and
// AccountServer::Broadcast* (REPORT_voice.md §3/§8).  The reconstruction's
// dispatcher instead owns a ChatDomain::Voice_* stub path, which is not the
// faithful one.  To keep the voice subsystem self-contained we build the
// WritePacket_S2C_* objects directly from protocol/Packets.h and hand the
// finished bytes to one raw transport hook.
//
// INTEGRATOR CONTRACT (extern symbol, declared here and nowhere else):
//     int VoiceTransportSend(void* session, const unsigned char* buf, int len);
//   `session` is the Session* that originated the request for synchronous
//   results, or the Session* resolved from the ncUuid by SessionMng for
//   asynchronous relay callbacks / broadcast fan-out.  Return 0 on success;
//   any non-zero value is treated as "send failed" by the rollback logic in
//   VoiceHandlers.cpp (the original uses 4 = no session, 5 = SendPacket fail).
//   The existing ChattingPacketParserHandler::SetSendHook global is NOT used:
//   it has no getter and cannot route the uuid-addressed callback responses.
// ============================================================================
#pragma once
#include <cstdint>
#include "../util/PacketPrimitives.h"

class Session;

extern int VoiceTransportSend(void* session, const unsigned char* buf, int len);

namespace voicebridge
{
    // Immediate answers from the seven C2S handlers (Session* in hand).
    int SendActivateResult(Session*, int msgIndex, uint32_t channelId, uint32_t result,
                           int transportType, uint32_t maxSpeaker, int muteType);
    int SendDeactivateResult(Session*, int msgIndex, uint32_t channelId, uint32_t result);
    int SendStartResult(Session*, int msgIndex, uint32_t channelId, uint32_t result,
                        char* rendezvousAddr, uint16_t rendezvousPort,
                        char* relayAddr, uint16_t relayPort,
                        uint8_t* authKey, uint32_t roomId, uint32_t srcId, int mute);
    int SendStopResult(Session*, int msgIndex, uint32_t channelId, uint32_t result);
    int SendMuteResult(Session*, int msgIndex, uint32_t channelId, const ncUuid& target, uint32_t result);
    int SendUnmuteResult(Session*, int msgIndex, uint32_t channelId, const ncUuid& target, uint32_t result);
    int SendChangePropertyResult(Session*, int msgIndex, uint32_t result);

    // Asynchronous answers from the OnRelayAdm* callbacks, addressed by uuid.
    int AccountSendActivateResult(const ncUuid& user, int msgIndex, uint32_t channelId,
                                  uint32_t result, int transportType, uint32_t maxSpeaker, int muteType);
    int AccountSendDeactivateResult(const ncUuid& user, int msgIndex, uint32_t channelId, uint32_t result);
    int AccountSendStartResult(const ncUuid& user, int msgIndex, uint32_t channelId, uint32_t result,
                               char* rendezvousAddr, uint16_t rendezvousPort,
                               char* relayAddr, uint16_t relayPort,
                               uint8_t* authKey, uint32_t roomId, uint32_t srcId, int mute);
    int AccountSendStopResult(const ncUuid& user, int msgIndex, uint32_t channelId, uint32_t result);
    int AccountSendMuteResult(const ncUuid& user, int msgIndex, uint32_t channelId,
                              const ncUuid& target, uint32_t result);
    int AccountSendUnmuteResult(const ncUuid& user, int msgIndex, uint32_t channelId,
                                const ncUuid& target, uint32_t result);
    int AccountSendChangePropertyResult(const ncUuid& user, int msgIndex, uint32_t result);

    // AccountServer::Broadcast* fan-outs (all channel members except requester).
    int BroadcastActivated(uint32_t channelId, const ncUuid& requester, int transportType,
                           uint32_t maxSpeaker, int muteType);
    int BroadcastDeactivated(uint32_t channelId, const ncUuid& requester, int cause);
    int BroadcastStarted(uint32_t channelId, const ncUuid& requester, uint32_t srcId, int mute);
    int BroadcastStopped(uint32_t channelId, const ncUuid& requester);
    int BroadcastUserMuted(uint32_t channelId, const ncUuid& requester, const ncUuid& target);
    int BroadcastUserUnmuted(uint32_t channelId, const ncUuid& requester, const ncUuid& target);
    int BroadcastPropertyChanged(uint32_t channelId, const ncUuid& requester,
                                 uint32_t maxSpeaker, int muteType, int propertyFlag);
}
