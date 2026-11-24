// ============================================================================
// protocol/ChattingPacketParserHandler.h — the client-packet dispatcher.
// Full behaviour (dispatch table, prerecv/preprocess, login, papering, channel
// ops) is specified in analysis/REPORT_chatlogic.md §3-§11.
//
// Wire classes (Packets.h / PacketIds.h) are taken as-is; this file only adds
// the business-logic surface.  Session is opaque here — see the .cpp for the
// locally mirrored layout used to reach its fields.
// ============================================================================
#pragma once
#include <cstdint>
#include "TwoFish.h"

class Session;
class ncUuid;
class TwoFishDecrypter;

// Result codes used by the reconstructed server (REPORT_chatlogic.md §4.5,
// §6.7, §7).  Values are the original numeric codes.
namespace ChatResult
{
    constexpr uint16_t OK                 = 0x0000;

    // login / prerecv
    constexpr uint16_t BAD_LOGIN_PACKET   = 0x0FFF;  // 4095: malformed / empty name
    constexpr uint16_t NAME_TOO_LONG      = 0x006E;  // 110
    constexpr uint16_t DOUBLE_LOGIN       = 0x006A;  // 106
    constexpr uint16_t INTERNAL_FAILURE   = 0x03E8;  // 1000
    constexpr uint16_t SIG_USERID_MISMATCH= 0x0323;  // 803
    constexpr uint16_t SIG_GAMEID_MISMATCH= 0x0324;  // 804
    constexpr uint16_t SIG_SERVERID_MISMATCH=0x0325; // 805
    constexpr uint16_t SIG_DECRYPT_FAILED = 0x032D;  // 813
    constexpr uint16_t SIG_BAD_SIGNATURE  = 0x032E;  // 814
    constexpr uint16_t SIG_TIME_SKEW      = 0x032F;  // 815

    // chatId / address
    constexpr uint16_t USER_NOT_ONLINE    = 0x0066;  // 102
    constexpr uint16_t NO_SERVER_ADDRESS  = 0x0334;  // 820

    // channel ops
    constexpr uint16_t CHANNEL_NOT_FOUND  = 0x02BC;  // 700
    constexpr uint16_t RACE_MISMATCH      = 0x02BD;  // 701
    constexpr uint16_t MAXMEMBER_RANGE    = 0x02BE;  // 702
    constexpr uint16_t WRONG_PASSWORD     = 0x02BF;  // 703
    constexpr uint16_t PASSWORD_TOO_LONG  = 0x02C0;  // 704
    constexpr uint16_t NAME_EXISTS        = 0x02C1;  // 705
    constexpr uint16_t ALREADY_MEMBER     = 0x02C2;  // 706
    constexpr uint16_t BANNED             = 0x02C3;  // 707
    constexpr uint16_t NOT_MEMBER         = 0x02C4;  // 708
    constexpr uint16_t NOT_OPERATOR       = 0x02C6;  // 710
    constexpr uint16_t CHANNEL_FULL       = 0x02C7;  // 711
    constexpr uint16_t CHANNEL_CLOSED     = 0x02CD;  // 717
    constexpr uint16_t GUILD_AUTH_FAILED  = 0x038F;  // 911

    // chat failures / kick causes
    constexpr uint16_t PAPERING           = 0x02C8;  // 712
    constexpr uint16_t CHANNEL_BUSY       = 0x02C9;  // 713
    constexpr uint16_t MUTED_BY_GM        = 0x02CE;  // 718
    constexpr uint16_t CHANNEL_GM_MUTE    = 0x02CF;  // 719
    constexpr uint16_t CHANNEL_NOT_CHAT_ENABLED = 0x02D1; // 721
    constexpr uint16_t GM_BLOCK           = 0x0391;  // 913
}

// Free entry point used by the A2G / WebGate layer when the authentication
// result arrives.  Forwards to ChattingPacketParserHandler::AuthenticateUserResult.
bool ChattingHandler_AuthenticateUserResult(uint64_t gameServerID, uint64_t gameUserID,
                                            uint32_t result, uint32_t race,
                                            uint32_t chattingAvailable,
                                            uint64_t dbCharacterID, uint64_t externalAccountId);

class ChattingPacketParserHandler
{
public:
    // Raw send hook: the framework is a skeleton, so the real transport is
    // supplied by whoever initialises the server.  Defaults to a no-op.
    typedef int (*SendHook)(Session* session, const unsigned char* buffer, int length);
    static void SetSendHook(SendHook hook);

    static ChattingPacketParserHandler& GetInstance();

    // CreateInstance equivalent (rva 0x00003270): loads SIGNATURE_LOGIN key,
    // signature, ALLOWED_DIFFTIME, papering rules and the Tencent toggles.
    void Init();

    // ---- §3.1 / §3.2 / §3.3 -------------------------------------------------
    int  ProcessPacket(Session* session, char* buf, int len);
    bool PreprocessMessage(Session* session, const unsigned char* buf);
    int  HandleMessage(Session* session, int type, char* buf);

    // ---- §4 prerecv / login -------------------------------------------------
    int  Prerecv_C2S_VERSION_INFO(Session* session, const unsigned char* buf);
    int  Prerecv_C2S_NP_LOGIN(Session* session, const unsigned char* buf);
    int  Prerecv_C2S_SIGNATURE_LOGIN(Session* session, const unsigned char* buf);

    // §7.1 papering buckets (used by the chat pipeline)
    bool CheckChannelPapering(void* member, Session* session, uint32_t now, bool& newBlock);
    bool CheckUserPapering(Session* session, uint32_t now, bool& newBlock);

    // IsValidSignature (free function rva 0x000D3790, exposed as a member here)
    // returns 0 on success or one of ChatResult::SIG_*.
    uint16_t IsValidSignature(const void* encryptedData, int encryptedLen,
                              uint32_t gameID, uint64_t gameServerID,
                              uint64_t gameUserID, uint32_t msgIndex);

    // Login completion, called by the A2G / WebGate layer when
    // G2A_AUTHENTICATE_USER_RESULT (or the WebGate equivalent) arrives.
    static bool AuthenticateUserResult(uint64_t gameServerID, uint64_t gameUserID,
                                       uint32_t result, uint32_t race,
                                       uint32_t chattingAvailable,
                                       uint64_t dbCharacterID, uint64_t externalAccountId);

    // ---- §11 kick -----------------------------------------------------------
    void KickSession(Session* session, int cause);
    static int Send_S2C_KICK(Session* session, int cause);

    // ---- voice result sends (used by the voice bridge) ----------------------
    int Send_S2C_ACTIVATE_VOICECHAT_RESULT(Session*, int, uint32_t, uint32_t, int, uint32_t, int);
    int Send_S2C_DEACTIVATE_VOICECHAT_RESULT(Session*, int, uint32_t, uint32_t);
    int Send_S2C_START_VOICECHAT_RESULT(Session*, int, uint32_t, uint32_t, char*, uint16_t, char*, uint16_t, unsigned char*, uint32_t, uint32_t, int);
    int Send_S2C_STOP_VOICECHAT_RESULT(Session*, int, uint32_t, uint32_t);
    int Send_S2C_MUTE_USER_RESULT(Session*, int, uint32_t, ncUuid, uint32_t);
    int Send_S2C_UNMUTE_USER_RESULT(Session*, int, uint32_t, ncUuid, uint32_t);
    int Send_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT(Session*, int, uint32_t);

    // ---- §5 - §10 recv handlers --------------------------------------------
    int Recv_C2S_LEAVE_CHANNEL(Session*, const unsigned char*);
    int Recv_C2S_CHANNEL_CHATTING(Session*, const unsigned char*);
    int Recv_C2S_SET_USER_GAME_INFO(Session*, const unsigned char*);
    int Recv_C2S_CHANNEL_CHATTING_EX(Session*, const unsigned char*);
    int Recv_C2S_GET_CHAT_ID_FROM_GLOBAL(Session*, const unsigned char*);
    int Recv_C2S_SIGNATURE_LOGIN(Session*, const unsigned char*);
    int Recv_C2S_NP_LOGIN(Session*, const unsigned char*);
    int Recv_C2S_WEB_LOGOUT(Session*, const unsigned char*);
    int Recv_C2S_CREATE_CHANNEL(Session*, const unsigned char*);
    int Recv_C2S_JOIN_CHANNEL(Session*, const unsigned char*);
    int Recv_C2S_JOIN_OPEN_CHANNEL(Session*, const unsigned char*);
    int Recv_C2S_GET_CHANNEL_MEMBER(Session*, const unsigned char*);
    int Recv_C2S_GET_CHANNEL_BANNED_MEMBER(Session*, const unsigned char*);
    int Recv_C2S_BAN_FROM_CHANNEL(Session*, const unsigned char*);
    int Recv_C2S_UNBAN_FROM_CHANNEL(Session*, const unsigned char*);
    int Recv_C2S_SEARCH_CHANNEL(Session*, const unsigned char*);
    int Recv_C2S_CHANGE_CHANNEL_OPERATOR(Session*, const unsigned char*);
    int Recv_C2S_CHANGE_CHANNEL_PROPERTY(Session*, const unsigned char*);
    int Recv_C2S_GET_USER_GAME_INFO(Session*, const unsigned char*);
    int Recv_C2S_GET_CHAT_SERVER_ADDR(Session*, const unsigned char*);
    int Recv_C2S_CREATE_AND_JOIN_CHANNEL(Session*, const unsigned char*);
    int Recv_C2S_SPAMMER_REGIST(Session*, const unsigned char*);
    int Recv_C2S_ACTIVATE_VOICECHAT(Session*, const unsigned char*);
    int Recv_C2S_DEACTIVATE_VOICECHAT(Session*, const unsigned char*);
    int Recv_C2S_START_VOICECHAT(Session*, const unsigned char*);
    int Recv_C2S_STOP_VOICECHAT(Session*, const unsigned char*);
    int Recv_C2S_MUTE_USER(Session*, const unsigned char*);
    int Recv_C2S_UNMUTE_USER(Session*, const unsigned char*);
    int Recv_C2S_CHANGE_VOICECHAT_PROPERTY(Session*, const unsigned char*);

    // ---- config accessors used by the A2G / servers layer -------------------
    const char* GetSignature() const;
    const char* GetKey() const;
    int         GetAllowedDiffTime() const;

private:
    ChattingPacketParserHandler();

    // §4.1 shared login preprocess (templated on the two login packet classes)
    template <class PKT>
    int PreprocessLogin(Session* session, const PKT& pkt, uint64_t serverId, uint64_t userId);

    // §6.3 shared join path. msgType is the C2S packet id that triggered it.
    int ProcessJoin(Session* session, const wchar_t* channelName, const wchar_t* password,
                    uint32_t msgIndex, int msgType, bool fromUser);
    // §6.6 leave helper
    int LeaveChannel(Session* session, uint32_t channelId, ncUuid uuid);

    // Instance state (REPORT_chatlogic.md §2.1, offsets +0x30/+0x48/+0x8C).
    char             m_signature[24];
    char             m_key[65];
    int32_t          m_allowedDiffTime;
    TwoFishDecrypter m_decrypter;
};
