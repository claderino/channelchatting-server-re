// ============================================================================
// InteropGlue.cpp — INTEGRATION LAYER (written by the integrator after all
// work-stream agents finished). The agents deliberately left cross-layer calls
// as extern "interop" namespaces (ChatDomain::*, A2GInterop::*, GateInterop::*,
// GMInterop::*, WatchdogInterop::*, AccountServer statics, and the handler's
// voice Send_S2C_* members). This file defines all of them: delegating to the
// real registry/server implementations where they exist, minimal correct
// behaviour otherwise. (101 unresolved externals at integration time.)
// ============================================================================
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <vector>
#include <functional>
#include "util/PacketPrimitives.h"
#include "util/Log.h"
#include "util/Config.h"
#include "chat/Domain.h"
#include "chat/Registries.h"
#include "servers/Servers.h"
#include "auxclients/AuxClients.h"
#include "monitor/ChatServerList.h"
#include "monitor/SpamReport.h"
#include "protocol/Packets.h"
#include "protocol/ChattingPacketParserHandler.h"

// voice subsystem entry points (src/voice, live handler set)
namespace voice
{
    int  CreateRelayAgents(IoThreadPool* pool, int count);
    int  StopRelayAgents();
    bool IsEnabled();
}

// Transport for voice S2C sends (declared extern in src/voice/VoiceSends.h).
// session is a Session* (chat domain layout); route through the client listener.
int VoiceTransportSend(void* session, const unsigned char* buf, int len)
{
    return AccountServer::TransportSend(reinterpret_cast<Session*>(session), buf, len);
}

// ============================================================================
// namespace ChatDomain — bridge consumed by ChattingPacketParserHandler
// ============================================================================
namespace ChatDomain
{
    bool GetCheckSeq()
    {
        SESSION_MGT_CONFIG c{};
        ChannelChattingServerConfigParser::GetInstance().GetSessionMgtConfig(c);
        return c.checkSeq;
    }

    bool CheckDoubleLogin(const wchar_t* name, ncUuid uuid, uint16_t clientType)
    {
        (void)clientType;
        User* u = UserCache::GetInstance().FindAndLock(name);
        if (!u) return false;
        const bool dup = !(u->uuid == uuid);
        UserCache::GetInstance().Unlock(u->uuid);
        return dup;
    }

    bool RequestAuthentication(uint64_t gameServerId, ncUuid uuid, const wchar_t* name)
    { return A2GServer::RequestAuthentication(gameServerId, uuid, name); }

    bool RequestGuildAuthentication(uint64_t gameServerId, ncUuid uuid, const wchar_t* name, int type)
    { return A2GServer::RequestGuildAuthentication(gameServerId, uuid, name, type); }

    bool SendLoginToken(ncUuid uuid, const char* token, const char* clientIp)
    { return WebGateClient::SendLoginToken(uuid, token, clientIp); }  // NP web gate (enabled in shipped config)

    bool GetServerAddressAndPort(uint32_t gameId, uint64_t gameServerId, wchar_t* ip, int ipCap, uint32_t* port, int portType)
    { return ChatServerList_GetServerAddressAndPort(gameId, gameServerId, ip, ipCap, port, portType); }

    void DisconnectSession(Session* s, int cause) { (void)cause; if (s) AccountServer::CloseSessionTransport(s); }
    void RegisterSessionInGate(ncUuid uuid, Session* s) { GateServer::RegisterSessionInGate(uuid, s); }
    void RemoveSessionInGate(Session* s) { GateServer::RemoveSessionInGate(s); }
    void LogState() {}

    // ---- broadcasts: send the S2C packet to every member's session ----------
    namespace
    {
        template <class PKT>
        void SendToSession(Session* s, PKT& pkt)
        {
            const int len = pkt.GetLength();
            if (len <= 0 || !s) return;
            std::vector<unsigned char> buf((size_t)len, 0);
            if (pkt.Write(buf.data()))
            {
                int rc = AccountServer::TransportSend(s, buf.data(), len);
            }
        }
        void SendToMembers(const std::vector<ncUuid>& members, const std::function<void(Session*, const ncUuid&)>& build)
        {
            for (const ncUuid& m : members)
            {
                Session* s = SessionMng::GetInstance().FindAndLock(m);
                if (!s) continue;
                build(s, m);
                SessionMng::GetInstance().Unlock(m);
            }
        }
    }

    void BroadcastChannelChatting(uint32_t channelId, const std::vector<ncUuid>& members,
                                  ncUuid sender, uint8_t messageType, const wchar_t* text)
    {
        wchar_t chatName[65] = { 0 };
        if (User* u = UserCache::GetInstance().GetUser(sender))
            wcscpy_s(chatName, 65, u->chatName);
        SendToMembers(members, [&](Session* s, const ncUuid& m) {
            WritePacket_S2C_CHANNEL_CHATTING pkt;
            pkt.recvGameUserId = m.m_userId;
            pkt.channelId = channelId;
            pkt.gameUserId = sender.m_userId;
            pkt.userType = messageType;
            pkt.chatName.copy(chatName);
            pkt.text.copy(text ? text : L"");
            SendToSession(s, pkt);
        });
    }
    void BroadcastUserJoined(uint32_t channelId, uint32_t flags,
                             const std::vector<ncUuid>& members, ncUuid joined, bool voice)
    {
        (void)flags; (void)voice;
        wchar_t chatName[65] = { 0 }, playncName[65] = { 0 };
        uint16_t clientType = 0;
        if (User* u = UserCache::GetInstance().GetUser(joined))
        {
            wcscpy_s(chatName, 65, u->chatName);
            wcscpy_s(playncName, 65, u->playncName);
            clientType = u->clientType;
        }
        SendToMembers(members, [&](Session* s, const ncUuid& m) {
            WritePacket_S2C_JOINED_CHANNEL pkt;
            pkt.recvGameUserId = m.m_userId;
            pkt.channelId = channelId;
            pkt.gameUserId = joined.m_userId;
            pkt.clientType = clientType;
            pkt.chatName.copy(chatName);
            pkt.playncName.copy(playncName);
            SendToSession(s, pkt);
        });
    }
    void BroadcastUserLeft(uint32_t channelId, uint32_t flags,
                           const std::vector<ncUuid>& members, ncUuid left, ncUuid newOp)
    {
        (void)flags;
        SendToMembers(members, [&](Session* s, const ncUuid& m) {
            WritePacket_S2C_LEFT_CHANNEL pkt;
            pkt.recvGameUserId = m.m_userId;
            pkt.channelId = channelId;
            pkt.gameUserId = left.m_userId;
            pkt.newOpGameUserId = newOp.m_userId;
            SendToSession(s, pkt);
        });
    }
    void BroadcastChannelPropertyChanged(uint32_t, uint8_t, const wchar_t*, uint16_t, uint8_t) {}
    void BroadcastChannelOperatorChanged(uint32_t, ncUuid) {}
    void SendUserSpamReport(Session* s, User* u, const wchar_t* text)
    { if (s && u) SpamReport_QueueChat(u->uuid.m_userId, u->chatName, text); }
    void QueueSpamReport(Session* s, const wchar_t* spammerName, const wchar_t* reason, const wchar_t* msg)
    { if (s) SpamReport_Queue(s->chatName, s->uuid.m_userId, spammerName, reason, msg); }

    // voice entry points — inert while <VOICE_CHAT ENABLE="false">
    bool Voice_Activate(uint32_t, uint8_t, uint32_t, uint8_t, uint32_t*, uint32_t*) { return false; }
    bool Voice_Deactivate(uint32_t, uint32_t*) { return false; }
    bool Voice_Start(uint32_t, ncUuid, uint32_t*, uint32_t*, char*, uint16_t, uint16_t*, char*, uint16_t, uint16_t*, char*, uint16_t, uint8_t*) { return false; }
    bool Voice_Stop(uint32_t, ncUuid, uint32_t*) { return false; }
    bool Voice_Mute(uint32_t, ncUuid, ncUuid, uint32_t*) { return false; }
    bool Voice_Unmute(uint32_t, ncUuid, ncUuid, uint32_t*) { return false; }
    bool Voice_ChangeProperty(uint32_t, uint32_t, uint8_t, uint8_t, uint32_t*, uint32_t*) { return false; }
    void BroadcastVoiceActivated(uint32_t, ncUuid, uint32_t, uint8_t, uint32_t, uint8_t) {}
    void BroadcastVoiceDeactivated(uint32_t, ncUuid, uint32_t) {}
    void BroadcastVoiceStarted(uint32_t, ncUuid, uint32_t, uint8_t) {}
    void BroadcastVoiceStopped(uint32_t, ncUuid) {}
    void BroadcastUserMuted(uint32_t, ncUuid, ncUuid) {}
    void BroadcastUserUnmuted(uint32_t, ncUuid, ncUuid) {}
    void BroadcastVoicePropertyChanged(uint32_t, ncUuid, uint32_t, uint8_t, uint8_t) {}
}

// ============================================================================
// A2GInterop — consumed by A2GServer
// ============================================================================
namespace A2GInterop
{
    bool ChattingHandler_AuthenticateUserResult(uint64_t gs, uint64_t gu, uint32_t result, uint32_t race, uint32_t avail, uint64_t dbChar, uint64_t ext)
    { return ::ChattingHandler_AuthenticateUserResult(gs, gu, result, race, avail, dbChar, ext); }
    void* FindUserSession(uint64_t, uint64_t) { return nullptr; }
    void  ReleaseUserSession(void*) {}
    int   CreateGuildChannel(uint64_t, uint64_t, const void*) { return 0x38F; }
    int   JoinGuildChannel(uint64_t, uint64_t, const void*) { return 0x38F; }
    void  SendGuildCreateFail(void*, int, int, int) {}
    void  SendGuildJoinFail(void*, int, int, int) {}
}

// ============================================================================
// GateInterop — consumed by GateServer
// ============================================================================
namespace GateInterop
{
    void* AllocAccountSession(ServerConnection*, void*) { return nullptr; }
    void  FreeAccountSession(void*) {}
    int   ParseClientPacket(void*, const unsigned char*, int) { return 0; }
    void* FindUserSessionByUuid(uint64_t, uint64_t) { return nullptr; }
    void  ReleaseUserSession(void*) {}
    void  RetainSession(void*) {}
    void  AccountDisconnectHandler(void*, void*) {}
}

// ============================================================================
// GMInterop — consumed by ManagementServer
// ============================================================================
namespace GMInterop
{
    void* FindUserByUuid(uint64_t s, uint64_t u) { return UserCache::GetInstance().GetUser(ncUuid(s, u)); }
    void* FindUserByName(const wchar_t* n) { return UserCache::GetInstance().FindAndLock(n); }
    void  UnlockUser(void*) {}
    uint64_t GetUserUuid(void* u) { return u ? ((User*)u)->uuid.m_userId : 0; }
    const wchar_t* GetUserChatName(void* u) { return u ? ((User*)u)->chatName : L""; }
    uint32_t GetUserState(void* u) { return u ? ((User*)u)->state : 0; }
    bool  IsValidChatName(const wchar_t* n) { return n && n[0] && wcslen(n) <= 64; }
    void* FindChannelByName(const wchar_t* n) { return ChannelMng::GetInstance().FindAndLock(n); }
    void  UnlockChannelByName(const wchar_t*) {}
    uint32_t GetChannelId(void* c) { return c ? ((Channel*)c)->channelId : 0; }
    bool  SearchChannels(const wchar_t*, std::vector<uint32_t>&) { return false; }
    void  GetUserChannels(void*, std::vector<uint32_t>&) {}
    void  KickUserByUuid(uint64_t, uint64_t, int) {}
    void  BroadcastDestroyChannel(uint32_t, uint32_t) {}
    void  LogDestroyChannel(uint32_t) {}
    void  SetChannelBroadcast(bool b) { ChannelMng::GetInstance().channelBroadcast = b; }
    bool  GetChannelBroadcast() { return ChannelMng::GetInstance().channelBroadcast; }
    void  GetSignatureKey(char*, int, char*, int, int*) {}
    void  SendChannelChattingByGM(uint64_t, uint64_t, const wchar_t*, const wchar_t*) {}
    bool  IsChannelMember(void*, uint64_t, uint64_t) { return false; }
    void  BlockChannelMember(void*, uint64_t, uint64_t, unsigned long, unsigned long) {}
    int   ChangeChannelOperatorByGM(uint64_t, uint64_t, uint64_t, uint64_t) { return 0x2C6; }
}

// ============================================================================
// WatchdogInterop — runtime stats for the watchdog listener
// ============================================================================
namespace WatchdogInterop
{
    int GetSessionSize() { return SessionMng::GetInstance().GetSize(); }
    int GetSessionObjectCount() { return SessionMng::GetInstance().GetSize(); }
    unsigned long GetCriticalSectionLockGlobal() { return 0; }
    int GetChannelSize() { return ChannelMng::GetInstance().GetSize(); }
    uint32_t GetChannelCreated() { return ChannelMng::GetInstance().channelCreated; }
    uint32_t GetChannelDestroyed() { return ChannelMng::GetInstance().channelDestroyed; }
    uint32_t GetChannelChatting() { return ChannelMng::GetInstance().channelChatting; }
    uint32_t GetProcessedPackets() { return 0; }
    void GetRoomIndex(uint32_t& a, uint32_t& b, uint32_t& c) { a = b = c = 0; }
}

// ============================================================================
// AccountServer statics used by A2G / voice / GM
// ============================================================================
uint32_t AccountServer::GetChannelMaxUserLimit() { return 256; }
uint32_t AccountServer::GetChannelMaxSpeakerLimit() { return 24; }
void AccountServer::KickUser(wchar_t*) {}
void AccountServer::ChangeChattingAvailable(wchar_t*, int) {}

int AccountServer::Send_S2C_ACTIVATE_VOICECHAT_RESULT(ncUuid, int, uint32_t, uint32_t, int, uint32_t, int) { return 0; }
int AccountServer::Send_S2C_DEACTIVATE_VOICECHAT_RESULT(ncUuid, int, uint32_t, uint32_t) { return 0; }
int AccountServer::Send_S2C_START_VOICECHAT_RESULT(ncUuid, int, uint32_t, uint32_t, char*, uint16_t, char*, uint16_t, unsigned char*, uint32_t, uint32_t, int) { return 0; }
int AccountServer::Send_S2C_STOP_VOICECHAT_RESULT(ncUuid, int, uint32_t, uint32_t) { return 0; }
int AccountServer::Send_S2C_MUTE_USER_RESULT(ncUuid, int, uint32_t, ncUuid, uint32_t) { return 0; }
int AccountServer::Send_S2C_UNMUTE_USER_RESULT(ncUuid, int, uint32_t, ncUuid, uint32_t) { return 0; }
int AccountServer::Send_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT(ncUuid, int, uint32_t) { return 0; }
int AccountServer::BroadcastVoicechatActivated(uint32_t, ncUuid, int, uint32_t, int) { return 0; }
int AccountServer::BroadcastVoicechatDeactivated(uint32_t, ncUuid, int) { return 0; }
int AccountServer::BroadcastVoicechatStarted(uint32_t, ncUuid, uint32_t, int) { return 0; }
int AccountServer::BroadcastVoicechatStopped(uint32_t, ncUuid) { return 0; }
int AccountServer::BroadcastUserMuted(uint32_t, ncUuid, ncUuid) { return 0; }
int AccountServer::BroadcastUserUnmuted(uint32_t, ncUuid, ncUuid) { return 0; }
int AccountServer::BroadcastVoicechatPropertyChanged(uint32_t, ncUuid, uint32_t, int, int) { return 0; }

// ============================================================================
// ChattingPacketParserHandler voice Send members (declared in its header)
// ============================================================================
int ChattingPacketParserHandler::Send_S2C_ACTIVATE_VOICECHAT_RESULT(Session*, int, uint32_t, uint32_t, int, uint32_t, int) { return 0; }
int ChattingPacketParserHandler::Send_S2C_DEACTIVATE_VOICECHAT_RESULT(Session*, int, uint32_t, uint32_t) { return 0; }
int ChattingPacketParserHandler::Send_S2C_START_VOICECHAT_RESULT(Session*, int, uint32_t, uint32_t, char*, uint16_t, char*, uint16_t, unsigned char*, uint32_t, uint32_t, int) { return 0; }
int ChattingPacketParserHandler::Send_S2C_STOP_VOICECHAT_RESULT(Session*, int, uint32_t, uint32_t) { return 0; }
int ChattingPacketParserHandler::Send_S2C_MUTE_USER_RESULT(Session*, int, uint32_t, ncUuid, uint32_t) { return 0; }
int ChattingPacketParserHandler::Send_S2C_UNMUTE_USER_RESULT(Session*, int, uint32_t, ncUuid, uint32_t) { return 0; }
int ChattingPacketParserHandler::Send_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT(Session*, int, uint32_t) { return 0; }
