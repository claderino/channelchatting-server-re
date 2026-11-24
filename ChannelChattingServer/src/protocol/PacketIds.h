// ============================================================================================================
// PacketIds.h - every packet type id of the ChannelChattingServer wire protocol that
// has been recovered from the original binary.
//
//   S2C / A2G / A2M : the immediate the original packet constructor stores into _type.
//   C2S             : decoded from the ChattingPacketParserHandler::HandleMessage jump
//                     tables (rva 0xE61DC and 0xE6228), i.e. what the client listener
//                     on port 10241 accepts. C2S packets that are only accepted by the
//                     management listener (the 0x48xx GM range) are listed in
//                     ManagementPackets.h.
//
// Names are the suffix of the original packet class, unchanged.
// ============================================================================================================
#pragma once
#include <cstdint>

namespace PacketId
{
    // server -> client   (AccountServer listener)
    constexpr uint16_t S2C_KICK                                         = 0x0006;
    constexpr uint16_t S2C_JOINED_CHANNEL                               = 0x000F;
    constexpr uint16_t S2C_LEFT_CHANNEL                                 = 0x0013;
    constexpr uint16_t S2C_CHANNEL_CHATTING_FAILED                      = 0x0019;
    constexpr uint16_t S2C_CHANNEL_CHATTING                             = 0x001A;
    constexpr uint16_t S2C_BANNED_FROM_CHANNEL                          = 0x001D;
    constexpr uint16_t S2C_CHANNEL_OPERATOR_CHANGED                     = 0x0026;
    constexpr uint16_t S2C_CHANNEL_PROPERTY_CHANGED                     = 0x0029;
    constexpr uint16_t S2C_VOICECHAT_ACTIVATED                          = 0x0903;
    constexpr uint16_t S2C_VOICECHAT_DEACTIVATED                        = 0x0906;
    constexpr uint16_t S2C_VOICECHAT_STARTED                            = 0x0909;
    constexpr uint16_t S2C_VOICECHAT_STOPPED                            = 0x0912;
    constexpr uint16_t S2C_USER_MUTED                                   = 0x0915;
    constexpr uint16_t S2C_USER_UNMUTED                                 = 0x0918;
    constexpr uint16_t S2C_VOICECHAT_PROPERTY_CHANGED                   = 0x0921;
    constexpr uint16_t S2C_LOGIN_RESULT                                 = 0x4002;
    constexpr uint16_t S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT               = 0x4004;
    constexpr uint16_t S2C_CREATE_CHANNEL_RESULT                        = 0x400C;
    constexpr uint16_t S2C_JOIN_CHANNEL_RESULT                          = 0x400E;
    constexpr uint16_t S2C_JOIN_OPEN_CHANNEL_RESULT                     = 0x4011;
    constexpr uint16_t S2C_CHANNEL_MEMBER                               = 0x4015;
    constexpr uint16_t S2C_CHANNEL_BANNED_MEMBER                        = 0x4017;
    constexpr uint16_t S2C_BAN_FROM_CHANNEL_RESULT                      = 0x401C;
    constexpr uint16_t S2C_UNBAN_FROM_CHANNEL_RESULT                    = 0x4021;
    constexpr uint16_t S2C_SEARCH_CHANNEL_RESULT                        = 0x4023;
    constexpr uint16_t S2C_CHANGE_CHANNEL_OPERATOR_RESULT               = 0x4025;
    constexpr uint16_t S2C_CHANGE_CHANNEL_PROPERTY_RESULT               = 0x4028;
    constexpr uint16_t S2C_GET_USER_GAME_INFO_RESULT                    = 0x402B;
    constexpr uint16_t S2C_GET_CHAT_SERVER_ADDR_RESULT                  = 0x402E;
    constexpr uint16_t S2C_VERSION_INFO_RESULT                          = 0x4031;
    constexpr uint16_t S2C_CREATE_AND_JOIN_CHANNEL_RESULT               = 0x4033;
    constexpr uint16_t S2C_SPAMMER_REGIST_RESULT                        = 0x4035;
    constexpr uint16_t S2C_GM_LOGIN_RESULT                              = 0x4802;
    constexpr uint16_t S2C_READY_CHATID_RESULT                          = 0x4804;
    constexpr uint16_t S2C_GET_CHATID_RESULT                            = 0x4806;
    constexpr uint16_t S2C_LOGIN_STATES_BY_CHATID_RESULT                = 0x4808;
    constexpr uint16_t S2C_LOGIN_STATES_BY_CHATNAME_RESULT              = 0x480A;
    constexpr uint16_t S2C_REQUEST_KICK_RESULT                          = 0x480C;
    constexpr uint16_t S2C_DESTROY_CHANNEL_RESULT                       = 0x480E;
    constexpr uint16_t S2C_SEARCH_CHANNEL_BY_GM_RESULT                  = 0x4810;
    constexpr uint16_t S2C_SEARCH_JOINNED_CHANNEL_RESULT                = 0x4812;
    constexpr uint16_t S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT         = 0x4814;
    constexpr uint16_t S2C_GET_SIGNATURE_KEY_RANGE_RESULT               = 0x4816;
    constexpr uint16_t S2C_CHANNEL_CHATTING_BY_GM_FAILED                = 0x4818;
    constexpr uint16_t S2C_BLOCK_USER_BY_GM_RESULT                      = 0x481A;
    constexpr uint16_t S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT            = 0x481C;
    constexpr uint16_t S2C_ACTIVATE_VOICECHAT_RESULT                    = 0x4902;
    constexpr uint16_t S2C_DEACTIVATE_VOICECHAT_RESULT                  = 0x4905;
    constexpr uint16_t S2C_START_VOICECHAT_RESULT                       = 0x4908;
    constexpr uint16_t S2C_STOP_VOICECHAT_RESULT                        = 0x4911;
    constexpr uint16_t S2C_MUTE_USER_RESULT                             = 0x4914;
    constexpr uint16_t S2C_UNMUTE_USER_RESULT                           = 0x4917;
    constexpr uint16_t S2C_CHANGE_VOICECHAT_PROPERTY_RESULT             = 0x4920;

    // client -> server   (HandleMessage dispatch)
    constexpr uint16_t C2S_LEAVE_CHANNEL                                = 0x0012;
    constexpr uint16_t C2S_CHANNEL_CHATTING                             = 0x0018;
    constexpr uint16_t C2S_SET_USER_GAME_INFO                           = 0x002C;
    constexpr uint16_t C2S_CHANNEL_CHATTING_EX                          = 0x002F;
    constexpr uint16_t C2S_GET_CHAT_ID_FROM_GLOBAL                      = 0x4003;
    constexpr uint16_t C2S_SIGNATURE_LOGIN                              = 0x4005;
    constexpr uint16_t C2S_NP_LOGIN                                     = 0x4006;
    constexpr uint16_t C2S_WEB_LOGOUT                                   = 0x4007;
    constexpr uint16_t C2S_CREATE_CHANNEL                               = 0x400B;
    constexpr uint16_t C2S_JOIN_CHANNEL                                 = 0x400D;
    constexpr uint16_t C2S_JOIN_OPEN_CHANNEL                            = 0x4010;
    constexpr uint16_t C2S_GET_CHANNEL_MEMBER                           = 0x4014;
    constexpr uint16_t C2S_GET_CHANNEL_BANNED_MEMBER                    = 0x4016;
    constexpr uint16_t C2S_BAN_FROM_CHANNEL                             = 0x401B;
    constexpr uint16_t C2S_UNBAN_FROM_CHANNEL                           = 0x4020;
    constexpr uint16_t C2S_SEARCH_CHANNEL                               = 0x4022;
    constexpr uint16_t C2S_CHANGE_CHANNEL_OPERATOR                      = 0x4024;
    constexpr uint16_t C2S_CHANGE_CHANNEL_PROPERTY                      = 0x4027;
    constexpr uint16_t C2S_GET_USER_GAME_INFO                           = 0x402A;
    constexpr uint16_t C2S_GET_CHAT_SERVER_ADDR                         = 0x402D;
    constexpr uint16_t C2S_CREATE_AND_JOIN_CHANNEL                      = 0x4032;
    constexpr uint16_t C2S_SPAMMER_REGIST                               = 0x4034;
    constexpr uint16_t C2S_ACTIVATE_VOICECHAT                           = 0x4901;
    constexpr uint16_t C2S_DEACTIVATE_VOICECHAT                         = 0x4904;
    constexpr uint16_t C2S_START_VOICECHAT                              = 0x4907;
    constexpr uint16_t C2S_STOP_VOICECHAT                               = 0x4910;
    constexpr uint16_t C2S_MUTE_USER                                    = 0x4913;
    constexpr uint16_t C2S_UNMUTE_USER                                  = 0x4916;
    constexpr uint16_t C2S_CHANGE_VOICECHAT_PROPERTY                    = 0x4919;

    // agent -> game server   (A2G listener, port 10254)
    constexpr uint16_t A2G_PROTOCOL_VERSION                             = 0x0007;
    constexpr uint16_t A2G_AUTHENTICATE_USER                            = 0x4003;
    constexpr uint16_t A2G_AUTHENTICATE_GUILD                           = 0x4008;

    // agent -> management server   (port 10261)
    constexpr uint16_t A2M_GET_RUN_TIME_INFO_RESULT                     = 0x0803;

} // namespace PacketId
