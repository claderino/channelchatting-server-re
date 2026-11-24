// ============================================================================
// voice/VoiceSends.cpp - local serialisation of every S2C voice packet.
//
// Foreign classes are declared locally with their ORIGINAL global names and
// signatures so MSVC emits the same mangled symbols as chat/Registries.cpp;
// no file outside src/voice is edited.  See IMPL_voice_live.md for the exact
// extern contract.
// ============================================================================
#include "VoiceSends.h"
#include "../protocol/Packets.h"
#include <vector>

// ---- extern cross-dependencies (defined by the chat subsystem) -------------
class Session;
class ncUuid; // already complete via PacketPrimitives.h, forward is harmless

class SessionMng
{
public:
    static SessionMng& GetInstance();
    Session* FindAndLock(const ncUuid& uuid);
    void     Unlock(const ncUuid& uuid);
};

class Channel
{
public:
    void GetMembers(std::vector<ncUuid>* out);
};

class ChannelMng
{
public:
    static ChannelMng& GetInstance();
    Channel* FindAndLock(unsigned int channelId);
    void     Unlock(unsigned int channelId);
};

namespace
{
template <class PKT>
int SendToSession(void* session, PKT& pkt)
{
    const int len = pkt.GetLength();   // GetLength() fills in _length
    if (len <= 0) return 5;            // original SendPacket-failure code
    std::vector<unsigned char> buf((size_t)len);
    if (!pkt.Write(buf.data())) return 5;
    return VoiceTransportSend(session, buf.data(), len);
}

template <class PKT>
int SendToUuid(const ncUuid& user, PKT& pkt)
{
    SessionMng& mng = SessionMng::GetInstance();
    Session* s = mng.FindAndLock(user);
    if (!s) return 4;                  // AccountServer's "Invalid session" code
    const int rc = SendToSession((void*)s, pkt);
    mng.Unlock(user);
    return rc;
}

template <class PKT>
int BroadcastPacket(uint32_t channelId, const ncUuid& requester, PKT& pkt)
{
    ChannelMng& mng = ChannelMng::GetInstance();
    Channel* ch = mng.FindAndLock(channelId);
    if (!ch) return 3;                 // AccountServer::Broadcast* channel-missing code
    std::vector<ncUuid> members;
    ch->GetMembers(&members);
    mng.Unlock(channelId);
    for (const ncUuid& u : members)
        if (u != requester) (void)SendToUuid(u, pkt);
    return 0;
}
} // namespace

namespace voicebridge
{
// ---------------------------------------------------------------------------
// Immediate results (C2S handlers)
// ---------------------------------------------------------------------------
int SendActivateResult(Session* s, int mi, uint32_t ci, uint32_t r,
                       int tt, uint32_t ms, int mt)
{
    WritePacket_S2C_ACTIVATE_VOICECHAT_RESULT out;
    out.msgIndex = (uint32_t)mi; out.channelId = ci; out.result = r;
    out.transportType = (uint8_t)tt; out.maxSpeaker = ms; out.muteType = (uint8_t)mt;
    return SendToSession((void*)s, out);
}
int SendDeactivateResult(Session* s, int mi, uint32_t ci, uint32_t r)
{
    WritePacket_S2C_DEACTIVATE_VOICECHAT_RESULT out;
    out.msgIndex = (uint32_t)mi; out.channelId = ci; out.result = r;
    return SendToSession((void*)s, out);
}
int SendStartResult(Session* s, int mi, uint32_t ci, uint32_t r,
                    char* ra, uint16_t rp, char* relay, uint16_t relayp,
                    uint8_t* key, uint32_t room, uint32_t src, int mute)
{
    WritePacket_S2C_START_VOICECHAT_RESULT out;
    out.msgIndex = (uint32_t)mi; out.channelId = ci; out.result = r;
    // L239919-239942: the original copies the three strings only when all
    // three pointers are non-NULL (error paths pass NULL/NULL/NULL).
    if (ra && relay && key)
    {
        out.rendezvousServerAddr.copy(ra);
        out.relayServerAddr.copy(relay);
        out.authKey.copy((const char*)key);   // strlen() semantics: quirk §11.3
    }
    out.rendezvousServerPort = rp;
    out.relayServerPort = relayp;
    out.roomId = room; out.srcId = src; out.mute = (uint8_t)mute;
    return SendToSession((void*)s, out);
}
int SendStopResult(Session* s, int mi, uint32_t ci, uint32_t r)
{
    WritePacket_S2C_STOP_VOICECHAT_RESULT out;
    out.msgIndex = (uint32_t)mi; out.channelId = ci; out.result = r;
    return SendToSession((void*)s, out);
}
int SendMuteResult(Session* s, int mi, uint32_t ci, const ncUuid& target, uint32_t r)
{
    WritePacket_S2C_MUTE_USER_RESULT out;
    out.msgIndex = (uint32_t)mi; out.channelId = ci;
    out.gameUserId = target.GetUserId(); out.result = r;
    return SendToSession((void*)s, out);
}
int SendUnmuteResult(Session* s, int mi, uint32_t ci, const ncUuid& target, uint32_t r)
{
    WritePacket_S2C_UNMUTE_USER_RESULT out;
    out.msgIndex = (uint32_t)mi; out.channelId = ci;
    out.gameUserId = target.GetUserId(); out.result = r;
    return SendToSession((void*)s, out);
}
int SendChangePropertyResult(Session* s, int mi, uint32_t r)
{
    WritePacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT out;
    out.msgIndex = (uint32_t)mi; out.result = (uint16_t)r;
    return SendToSession((void*)s, out);
}

// ---------------------------------------------------------------------------
// Async results (relay callbacks, addressed by ncUuid)
// ---------------------------------------------------------------------------
int AccountSendActivateResult(const ncUuid& u, int mi, uint32_t ci, uint32_t r,
                              int tt, uint32_t ms, int mt)
{
    WritePacket_S2C_ACTIVATE_VOICECHAT_RESULT out;
    out.msgIndex = (uint32_t)mi; out.channelId = ci; out.result = r;
    out.transportType = (uint8_t)tt; out.maxSpeaker = ms; out.muteType = (uint8_t)mt;
    return SendToUuid(u, out);
}
int AccountSendDeactivateResult(const ncUuid& u, int mi, uint32_t ci, uint32_t r)
{
    WritePacket_S2C_DEACTIVATE_VOICECHAT_RESULT out;
    out.msgIndex = (uint32_t)mi; out.channelId = ci; out.result = r;
    return SendToUuid(u, out);
}
int AccountSendStartResult(const ncUuid& u, int mi, uint32_t ci, uint32_t r,
                           char* ra, uint16_t rp, char* relay, uint16_t relayp,
                           uint8_t* key, uint32_t room, uint32_t src, int mute)
{
    WritePacket_S2C_START_VOICECHAT_RESULT out;
    out.msgIndex = (uint32_t)mi; out.channelId = ci; out.result = r;
    if (ra && relay && key)
    {
        out.rendezvousServerAddr.copy(ra);
        out.relayServerAddr.copy(relay);
        out.authKey.copy((const char*)key);   // strlen() semantics: quirk §11.3
    }
    out.rendezvousServerPort = rp;
    out.relayServerPort = relayp;
    out.roomId = room; out.srcId = src; out.mute = (uint8_t)mute;
    return SendToUuid(u, out);
}
int AccountSendStopResult(const ncUuid& u, int mi, uint32_t ci, uint32_t r)
{
    WritePacket_S2C_STOP_VOICECHAT_RESULT out;
    out.msgIndex = (uint32_t)mi; out.channelId = ci; out.result = r;
    return SendToUuid(u, out);
}
int AccountSendMuteResult(const ncUuid& u, int mi, uint32_t ci, const ncUuid& target, uint32_t r)
{
    WritePacket_S2C_MUTE_USER_RESULT out;
    out.msgIndex = (uint32_t)mi; out.channelId = ci;
    out.gameUserId = target.GetUserId(); out.result = r;
    return SendToUuid(u, out);
}
int AccountSendUnmuteResult(const ncUuid& u, int mi, uint32_t ci, const ncUuid& target, uint32_t r)
{
    WritePacket_S2C_UNMUTE_USER_RESULT out;
    out.msgIndex = (uint32_t)mi; out.channelId = ci;
    out.gameUserId = target.GetUserId(); out.result = r;
    return SendToUuid(u, out);
}
int AccountSendChangePropertyResult(const ncUuid& u, int mi, uint32_t r)
{
    WritePacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT out;
    out.msgIndex = (uint32_t)mi; out.result = (uint16_t)r;
    return SendToUuid(u, out);
}

// ---------------------------------------------------------------------------
// Broadcasts (all channel members except the requester)
// ---------------------------------------------------------------------------
int BroadcastActivated(uint32_t ci, const ncUuid& u, int tt, uint32_t ms, int mt)
{
    WritePacket_S2C_VOICECHAT_ACTIVATED out;
    out.channelId = ci; out.transportType = (uint8_t)tt;
    out.maxSpeaker = ms; out.muteType = (uint8_t)mt;
    return BroadcastPacket(ci, u, out);
}
int BroadcastDeactivated(uint32_t ci, const ncUuid& u, int cause)
{
    WritePacket_S2C_VOICECHAT_DEACTIVATED out;
    out.channelId = ci; out.cause = (uint16_t)cause;
    return BroadcastPacket(ci, u, out);
}
int BroadcastStarted(uint32_t ci, const ncUuid& u, uint32_t src, int mute)
{
    WritePacket_S2C_VOICECHAT_STARTED out;
    out.channelId = ci; out.gameUserId = u.GetUserId();
    out.srcId = src; out.mute = (uint8_t)mute;
    return BroadcastPacket(ci, u, out);
}
int BroadcastStopped(uint32_t ci, const ncUuid& u)
{
    WritePacket_S2C_VOICECHAT_STOPPED out;
    out.channelId = ci; out.gameUserId = u.GetUserId();
    return BroadcastPacket(ci, u, out);
}
int BroadcastUserMuted(uint32_t ci, const ncUuid& u, const ncUuid& target)
{
    WritePacket_S2C_USER_MUTED out;
    out.channelId = ci; out.gameUserId = target.GetUserId();
    return BroadcastPacket(ci, u, out);
}
int BroadcastUserUnmuted(uint32_t ci, const ncUuid& u, const ncUuid& target)
{
    WritePacket_S2C_USER_UNMUTED out;
    out.channelId = ci; out.gameUserId = target.GetUserId();
    return BroadcastPacket(ci, u, out);
}
int BroadcastPropertyChanged(uint32_t ci, const ncUuid& u,
                             uint32_t ms, int mt, int flag)
{
    WritePacket_S2C_VOICECHAT_PROPERTY_CHANGED out;
    out.channelId = ci; out.maxSpeaker = ms;
    out.muteType = (uint8_t)mt; out.propertyFlag = (uint8_t)flag;
    return BroadcastPacket(ci, u, out);
}
} // namespace voicebridge
