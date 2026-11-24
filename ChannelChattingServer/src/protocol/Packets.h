// ============================================================================================================
// Packets.h - wire protocol of the ChannelChattingServer (reconstructed).
//
// GENERATED from the shipping binary's PDB. Field names, types and declaration order are
// the original developer's; nothing is renamed. Do not edit by hand.
//
//   ReadPacket_*   packets this server receives  - Read() is the inverse of the serializer.
//   WritePacket_*  packets this server sends     - GetLength()/Write() reproduce it.

// Provenance of each class's serializer:
//   [read]      the original Read()/Write() machine code was read in full.
//   [checked]   the original Read()/Write() is linked in the binary and its decoded header
//              widths match this serializer; the remaining fields follow rules R1-R8, which
//              were confirmed on the [read] functions and are consistent with the field
//              offsets of every decoded table.
//   [mirror]    the original binary links no serializer for this class (it existed only for
//              the original unit tests); it is the inverse of its twin in the other direction.

// Wire format (little-endian):
//   uint16 length        total wire size, including these 4 bytes
//   uint16 type          PacketId::*
//   payload              fields in declaration order at natural width;
//                       int32 _seq is the one exception (uint16 on the wire)
//   _P_String        uint16 charCount + charCount*2 bytes UTF-16LE, no NUL
//   _P_StringA       uint16 byteCount + bytes
//   _P_Binary        uint16 byteCount + bytes
//   _P_VarArray<T>   uint16 count + T's fields in declaration order
//   ncUuid           uint64 serverId + uint64 userId
//
// Ownership of raw pointer fields (wchar_t*/char*/void*): ReadPacket_ objects own them
// (Read() allocates, the destructor frees). WritePacket_ objects do not own them; the
// caller keeps the buffers alive until Write() has run.
// ============================================================================================================
#pragma once
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include "../util/PacketPrimitives.h"
#include "PacketIds.h"

// ------------------------------------------------------------------------------------------------------------
// Element structs of _P_VarArray fields.  Original name <Packet>::_S_<name>; flattened here.
// ------------------------------------------------------------------------------------------------------------

// ReadPacket_S2C_CHANNEL_BANNED_MEMBER::_S_banned   (sizeof=16 / 0x10)
struct Read_S2C_CHANNEL_BANNED_MEMBER_S_banned
{
    uint64_t                       gameUserId;  // +0x0000
    wchar_t*                       chatName;  // +0x0008

    Read_S2C_CHANNEL_BANNED_MEMBER_S_banned();
    ~Read_S2C_CHANNEL_BANNED_MEMBER_S_banned();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// WritePacket_S2C_SEARCH_CHANNEL_RESULT::_S_channel   (sizeof=16 / 0x10)
struct Write_S2C_SEARCH_CHANNEL_RESULT_S_channel
{
    _P_String                      name;  // +0x0000

    Write_S2C_SEARCH_CHANNEL_RESULT_S_channel();
    ~Write_S2C_SEARCH_CHANNEL_RESULT_S_channel();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// ReadPacket_S2C_JOIN_CHANNEL_RESULT::_S_member   (sizeof=32 / 0x20)
struct Read_S2C_JOIN_CHANNEL_RESULT_S_member
{
    uint64_t                       gameUserId;  // +0x0000
    uint16_t                       clientType;  // +0x0008
    wchar_t*                       chatName;  // +0x0010
    wchar_t*                       playncName;  // +0x0018

    Read_S2C_JOIN_CHANNEL_RESULT_S_member();
    ~Read_S2C_JOIN_CHANNEL_RESULT_S_member();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// ReadPacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT::_S_channel   (sizeof=8 / 0x8)
struct Read_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel
{
    wchar_t*                       name;  // +0x0000

    Read_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel();
    ~Read_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// WritePacket_S2C_CHANNEL_MEMBER::_S_member   (sizeof=48 / 0x30)
struct Write_S2C_CHANNEL_MEMBER_S_member
{
    uint64_t                       gameUserId;  // +0x0000
    uint16_t                       clientType;  // +0x0008
    _P_String                      chatName;  // +0x0010
    _P_String                      playncName;  // +0x0020

    Write_S2C_CHANNEL_MEMBER_S_member();
    ~Write_S2C_CHANNEL_MEMBER_S_member();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT::_S_member   (sizeof=48 / 0x30)
struct Write_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member
{
    uint64_t                       gameUserId;  // +0x0000
    uint16_t                       clientType;  // +0x0008
    _P_String                      chatName;  // +0x0010
    _P_String                      playncName;  // +0x0020

    Write_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member();
    ~Write_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// WritePacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT::_S_channel   (sizeof=16 / 0x10)
struct Write_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel
{
    _P_String                      name;  // +0x0000

    Write_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel();
    ~Write_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// ReadPacket_S2C_CHANNEL_OPERATOR_CHANGED::_S_banned   (sizeof=16 / 0x10)
struct Read_S2C_CHANNEL_OPERATOR_CHANGED_S_banned
{
    uint64_t                       gameUserId;  // +0x0000
    wchar_t*                       chatName;  // +0x0008

    Read_S2C_CHANNEL_OPERATOR_CHANGED_S_banned();
    ~Read_S2C_CHANNEL_OPERATOR_CHANGED_S_banned();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// WritePacket_S2C_JOIN_CHANNEL_RESULT::_S_member   (sizeof=48 / 0x30)
struct Write_S2C_JOIN_CHANNEL_RESULT_S_member
{
    uint64_t                       gameUserId;  // +0x0000
    uint16_t                       clientType;  // +0x0008
    _P_String                      chatName;  // +0x0010
    _P_String                      playncName;  // +0x0020

    Write_S2C_JOIN_CHANNEL_RESULT_S_member();
    ~Write_S2C_JOIN_CHANNEL_RESULT_S_member();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// WritePacket_S2C_CHANNEL_OPERATOR_CHANGED::_S_banned   (sizeof=24 / 0x18)
struct Write_S2C_CHANNEL_OPERATOR_CHANGED_S_banned
{
    uint64_t                       gameUserId;  // +0x0000
    _P_String                      chatName;  // +0x0008

    Write_S2C_CHANNEL_OPERATOR_CHANGED_S_banned();
    ~Write_S2C_CHANNEL_OPERATOR_CHANGED_S_banned();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// WritePacket_S2C_LEFT_CHANNEL::_S_banned   (sizeof=24 / 0x18)
struct Write_S2C_LEFT_CHANNEL_S_banned
{
    uint64_t                       gameUserId;  // +0x0000
    _P_String                      chatName;  // +0x0008

    Write_S2C_LEFT_CHANNEL_S_banned();
    ~Write_S2C_LEFT_CHANNEL_S_banned();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// ReadPacket_S2C_LEFT_CHANNEL::_S_banned   (sizeof=16 / 0x10)
struct Read_S2C_LEFT_CHANNEL_S_banned
{
    uint64_t                       gameUserId;  // +0x0000
    wchar_t*                       chatName;  // +0x0008

    Read_S2C_LEFT_CHANNEL_S_banned();
    ~Read_S2C_LEFT_CHANNEL_S_banned();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// WritePacket_S2C_CHANNEL_BANNED_MEMBER::_S_banned   (sizeof=24 / 0x18)
struct Write_S2C_CHANNEL_BANNED_MEMBER_S_banned
{
    uint64_t                       gameUserId;  // +0x0000
    _P_String                      chatName;  // +0x0008

    Write_S2C_CHANNEL_BANNED_MEMBER_S_banned();
    ~Write_S2C_CHANNEL_BANNED_MEMBER_S_banned();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// ReadPacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT::_S_channel   (sizeof=8 / 0x8)
struct Read_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel
{
    wchar_t*                       name;  // +0x0000

    Read_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel();
    ~Read_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// ReadPacket_S2C_SEARCH_CHANNEL_RESULT::_S_channel   (sizeof=8 / 0x8)
struct Read_S2C_SEARCH_CHANNEL_RESULT_S_channel
{
    wchar_t*                       name;  // +0x0000

    Read_S2C_SEARCH_CHANNEL_RESULT_S_channel();
    ~Read_S2C_SEARCH_CHANNEL_RESULT_S_channel();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// ReadPacket_S2C_CHANNEL_MEMBER::_S_member   (sizeof=32 / 0x20)
struct Read_S2C_CHANNEL_MEMBER_S_member
{
    uint64_t                       gameUserId;  // +0x0000
    uint16_t                       clientType;  // +0x0008
    wchar_t*                       chatName;  // +0x0010
    wchar_t*                       playncName;  // +0x0018

    Read_S2C_CHANNEL_MEMBER_S_member();
    ~Read_S2C_CHANNEL_MEMBER_S_member();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// WritePacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT::_S_channel   (sizeof=16 / 0x10)
struct Write_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel
{
    _P_String                      name;  // +0x0000

    Write_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel();
    ~Write_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// ReadPacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT::_S_member   (sizeof=32 / 0x20)
struct Read_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member
{
    uint64_t                       gameUserId;  // +0x0000
    uint16_t                       clientType;  // +0x0008
    wchar_t*                       chatName;  // +0x0010
    wchar_t*                       playncName;  // +0x0018

    Read_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member();
    ~Read_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// WritePacket_A2M_GET_RUN_TIME_INFO_RESULT::_S_info   (sizeof=4 / 0x4)
struct Write_A2M_GET_RUN_TIME_INFO_RESULT_S_info
{
    uint32_t                       value;  // +0x0000

    Write_A2M_GET_RUN_TIME_INFO_RESULT_S_info();
    ~Write_A2M_GET_RUN_TIME_INFO_RESULT_S_info();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// ReadPacket_A2M_GET_RUN_TIME_INFO_RESULT::_S_info   (sizeof=4 / 0x4)
struct Read_A2M_GET_RUN_TIME_INFO_RESULT_S_info
{
    uint32_t                       value;  // +0x0000

    Read_A2M_GET_RUN_TIME_INFO_RESULT_S_info();
    ~Read_A2M_GET_RUN_TIME_INFO_RESULT_S_info();
    int  GetLength() const;                        // bytes this element takes on the wire
    bool Write(unsigned char* p);                  // serialises; advances p to End
    bool Read(const unsigned char* p, const unsigned char* end);
    const unsigned char* End;                      // after Read()/Write(): first byte past this element
};

// ============================================================================================================
// Server -> client  (S2C)  - sent on the AccountServer listener
// ============================================================================================================

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_ACTIVATE_VOICECHAT_RESULT   sizeof=32 (0x20)   id 0x4902
// [checked]  original Write() at rva 0x26440 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  channelId:u4  result:u4  transportType:u1  maxSpeaker:u4  muteType:u1
class WritePacket_S2C_ACTIVATE_VOICECHAT_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4902;
    static const char* GetName() { return "WritePacket_S2C_ACTIVATE_VOICECHAT_RESULT"; }
    WritePacket_S2C_ACTIVATE_VOICECHAT_RESULT();
    ~WritePacket_S2C_ACTIVATE_VOICECHAT_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       channelId;  // +0x000c
    uint32_t                       result;  // +0x0010
    uint8_t                        transportType;  // +0x0014
    uint32_t                       maxSpeaker;  // +0x0018
    uint8_t                        muteType;  // +0x001c
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_BANNED_FROM_CHANNEL   sizeof=32 (0x20)   id 0x001D
// [checked]  original Write() at rva 0x248E0 is linked; header widths match
// wire: _length:u2  _type:u2  recvGameUserId:u8  channelId:u4  bannedGameUserId:u8
class WritePacket_S2C_BANNED_FROM_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x001D;
    static const char* GetName() { return "WritePacket_S2C_BANNED_FROM_CHANNEL"; }
    WritePacket_S2C_BANNED_FROM_CHANNEL();
    ~WritePacket_S2C_BANNED_FROM_CHANNEL();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint64_t                       recvGameUserId;  // +0x0008
    uint32_t                       channelId;  // +0x0010
    uint64_t                       bannedGameUserId;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_BAN_FROM_CHANNEL_RESULT   sizeof=16 (0x10)   id 0x401C
// [checked]  original Write() at rva 0x278E0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2
class WritePacket_S2C_BAN_FROM_CHANNEL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x401C;
    static const char* GetName() { return "WritePacket_S2C_BAN_FROM_CHANNEL_RESULT"; }
    WritePacket_S2C_BAN_FROM_CHANNEL_RESULT();
    ~WritePacket_S2C_BAN_FROM_CHANNEL_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_BLOCK_USER_BY_GM_RESULT   sizeof=20 (0x14)   id 0x481A
// [checked]  original Write() at rva 0x374C0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  result:u2
class WritePacket_S2C_BLOCK_USER_BY_GM_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x481A;
    static const char* GetName() { return "WritePacket_S2C_BLOCK_USER_BY_GM_RESULT"; }
    WritePacket_S2C_BLOCK_USER_BY_GM_RESULT();
    ~WritePacket_S2C_BLOCK_USER_BY_GM_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    uint16_t                       result;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT   sizeof=56 (0x38)   id 0x4814
// [checked]  original Write() at rva 0x36520 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  channelName:str16  newOpGameServerId:u8  newOpGameUserId:u8  result:u2
class WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4814;
    static const char* GetName() { return "WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT"; }
    WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT();
    ~WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    _P_String                      channelName;  // +0x0010
    uint64_t                       newOpGameServerId;  // +0x0020
    uint64_t                       newOpGameUserId;  // +0x0028
    uint16_t                       result;  // +0x0030
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT   sizeof=16 (0x10)   id 0x4025
// [checked]  original Write() at rva 0x278E0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2
class WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4025;
    static const char* GetName() { return "WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT"; }
    WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT();
    ~WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT   sizeof=16 (0x10)   id 0x4028
// [checked]  original Write() at rva 0x278E0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2
class WritePacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4028;
    static const char* GetName() { return "WritePacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT"; }
    WritePacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT();
    ~WritePacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT   sizeof=16 (0x10)   id 0x4920
// [checked]  original Write() at rva 0x278E0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2
class WritePacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4920;
    static const char* GetName() { return "WritePacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT"; }
    WritePacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT();
    ~WritePacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_CHANNEL_BANNED_MEMBER   sizeof=32 (0x20)   id 0x4017
// [checked]  original Write() at rva 0x23980 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  channelId:u4  banned[Write_S2C_CHANNEL_BANNED_MEMBER_S_banned]
class WritePacket_S2C_CHANNEL_BANNED_MEMBER
{
public:
    static const uint16_t PACKET_ID = 0x4017;
    static const char* GetName() { return "WritePacket_S2C_CHANNEL_BANNED_MEMBER"; }
    WritePacket_S2C_CHANNEL_BANNED_MEMBER();
    ~WritePacket_S2C_CHANNEL_BANNED_MEMBER();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       channelId;  // +0x000c
    _P_VarArray<Write_S2C_CHANNEL_BANNED_MEMBER_S_banned> banned;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_CHANNEL_CHATTING   sizeof=72 (0x48)   id 0x001A
// [checked]  original Write() at rva 0x24560 is linked; header widths match
// wire: _length:u2  _type:u2  recvGameUserId:u8  channelId:u4  gameUserId:u8  userType:u1  chatName:str16  text:str16
class WritePacket_S2C_CHANNEL_CHATTING
{
public:
    static const uint16_t PACKET_ID = 0x001A;
    static const char* GetName() { return "WritePacket_S2C_CHANNEL_CHATTING"; }
    WritePacket_S2C_CHANNEL_CHATTING();
    ~WritePacket_S2C_CHANNEL_CHATTING();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint64_t                       recvGameUserId;  // +0x0008
    uint32_t                       channelId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint8_t                        userType;  // +0x0020
    _P_String                      chatName;  // +0x0028
    _P_String                      text;  // +0x0038
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED   sizeof=56 (0x38)   id 0x4818
// [checked]  original Write() at rva 0x36F70 is linked; header widths match
// wire: _length:u2  _type:u2  gmUid:u4  channelName:str16  cause:u2  text:str16
class WritePacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED
{
public:
    static const uint16_t PACKET_ID = 0x4818;
    static const char* GetName() { return "WritePacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED"; }
    WritePacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED();
    ~WritePacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       gmUid;  // +0x0008
    _P_String                      channelName;  // +0x0010
    uint16_t                       cause;  // +0x0020
    _P_String                      text;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_CHANNEL_CHATTING_FAILED   sizeof=40 (0x28)   id 0x0019
// [checked]  original Write() at rva 0x24240 is linked; header widths match
// wire: _length:u2  _type:u2  gameUserID:u8  channelId:u4  cause:u2  text:str16
class WritePacket_S2C_CHANNEL_CHATTING_FAILED
{
public:
    static const uint16_t PACKET_ID = 0x0019;
    static const char* GetName() { return "WritePacket_S2C_CHANNEL_CHATTING_FAILED"; }
    WritePacket_S2C_CHANNEL_CHATTING_FAILED();
    ~WritePacket_S2C_CHANNEL_CHATTING_FAILED();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint64_t                       gameUserID;  // +0x0008
    uint32_t                       channelId;  // +0x0010
    uint16_t                       cause;  // +0x0014
    _P_String                      text;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_CHANNEL_MEMBER   sizeof=40 (0x28)   id 0x4015
// [checked]  original Write() at rva 0x23370 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  channelId:u4  opGameUserId:u8  member[Write_S2C_CHANNEL_MEMBER_S_member]
class WritePacket_S2C_CHANNEL_MEMBER
{
public:
    static const uint16_t PACKET_ID = 0x4015;
    static const char* GetName() { return "WritePacket_S2C_CHANNEL_MEMBER"; }
    WritePacket_S2C_CHANNEL_MEMBER();
    ~WritePacket_S2C_CHANNEL_MEMBER();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       channelId;  // +0x000c
    uint64_t                       opGameUserId;  // +0x0010
    _P_VarArray<Write_S2C_CHANNEL_MEMBER_S_member> member;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_CHANNEL_OPERATOR_CHANGED   sizeof=48 (0x30)   id 0x0026
// [checked]  original Write() at rva 0x24D40 is linked; header widths match
// wire: _length:u2  _type:u2  recvGameUserId:u8  channelId:u4  newOpGameUserId:u8  banned[Write_S2C_CHANNEL_OPERATOR_CHANGED_S_banned]
class WritePacket_S2C_CHANNEL_OPERATOR_CHANGED
{
public:
    static const uint16_t PACKET_ID = 0x0026;
    static const char* GetName() { return "WritePacket_S2C_CHANNEL_OPERATOR_CHANGED"; }
    WritePacket_S2C_CHANNEL_OPERATOR_CHANGED();
    ~WritePacket_S2C_CHANNEL_OPERATOR_CHANGED();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint64_t                       recvGameUserId;  // +0x0008
    uint32_t                       channelId;  // +0x0010
    uint64_t                       newOpGameUserId;  // +0x0018
    _P_VarArray<Write_S2C_CHANNEL_OPERATOR_CHANGED_S_banned> banned;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_CHANNEL_PROPERTY_CHANGED   sizeof=48 (0x30)   id 0x0029
// [checked]  original Write() at rva 0x25350 is linked; header widths match
// wire: _length:u2  _type:u2  recvGameUserId:u8  channelId:u4  isPublic:u1  password:str16  maxMember:u2  propertyFlag:u1
class WritePacket_S2C_CHANNEL_PROPERTY_CHANGED
{
public:
    static const uint16_t PACKET_ID = 0x0029;
    static const char* GetName() { return "WritePacket_S2C_CHANNEL_PROPERTY_CHANGED"; }
    WritePacket_S2C_CHANNEL_PROPERTY_CHANGED();
    ~WritePacket_S2C_CHANNEL_PROPERTY_CHANGED();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint64_t                       recvGameUserId;  // +0x0008
    uint32_t                       channelId;  // +0x0010
    uint8_t                        isPublic;  // +0x0014
    _P_String                      password;  // +0x0018
    uint16_t                       maxMember;  // +0x0028
    uint8_t                        propertyFlag;  // +0x002a
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT   sizeof=72 (0x48)   id 0x4033
// [checked]  original Write() at rva 0x21FE0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2  channelId:u4  isPublic:u1  password:str16  maxMember:u2  opGameUserId:u8  member[Write_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member]
class WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4033;
    static const char* GetName() { return "WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT"; }
    WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT();
    ~WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
    uint32_t                       channelId;  // +0x0010
    uint8_t                        isPublic;  // +0x0014
    _P_String                      password;  // +0x0018
    uint16_t                       maxMember;  // +0x0028
    uint64_t                       opGameUserId;  // +0x0030
    _P_VarArray<Write_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member> member;  // +0x0038
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_CREATE_CHANNEL_RESULT   sizeof=20 (0x14)   id 0x400C
// [checked]  original Write() at rva 0x22B40 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2  channelId:u4
class WritePacket_S2C_CREATE_CHANNEL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x400C;
    static const char* GetName() { return "WritePacket_S2C_CREATE_CHANNEL_RESULT"; }
    WritePacket_S2C_CREATE_CHANNEL_RESULT();
    ~WritePacket_S2C_CREATE_CHANNEL_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
    uint32_t                       channelId;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_DEACTIVATE_VOICECHAT_RESULT   sizeof=20 (0x14)   id 0x4905
// [checked]  original Write() at rva 0x267D0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  channelId:u4  result:u4
class WritePacket_S2C_DEACTIVATE_VOICECHAT_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4905;
    static const char* GetName() { return "WritePacket_S2C_DEACTIVATE_VOICECHAT_RESULT"; }
    WritePacket_S2C_DEACTIVATE_VOICECHAT_RESULT();
    ~WritePacket_S2C_DEACTIVATE_VOICECHAT_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       channelId;  // +0x000c
    uint32_t                       result;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_DESTROY_CHANNEL_RESULT   sizeof=40 (0x28)   id 0x480E
// [checked]  original Write() at rva 0x355F0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  channelName:str16  result:u2
class WritePacket_S2C_DESTROY_CHANNEL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x480E;
    static const char* GetName() { return "WritePacket_S2C_DESTROY_CHANNEL_RESULT"; }
    WritePacket_S2C_DESTROY_CHANNEL_RESULT();
    ~WritePacket_S2C_DESTROY_CHANNEL_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    _P_String                      channelName;  // +0x0010
    uint16_t                       result;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_GET_CHATID_RESULT   sizeof=56 (0x38)   id 0x4806
// [checked]  original Write() at rva 0x34BA0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  chatName:str16  gameServerId:u8  gameUserId:u8  result:u2
class WritePacket_S2C_GET_CHATID_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4806;
    static const char* GetName() { return "WritePacket_S2C_GET_CHATID_RESULT"; }
    WritePacket_S2C_GET_CHATID_RESULT();
    ~WritePacket_S2C_GET_CHATID_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    _P_String                      chatName;  // +0x0010
    uint64_t                       gameServerId;  // +0x0020
    uint64_t                       gameUserId;  // +0x0028
    uint16_t                       result;  // +0x0030
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT   sizeof=24 (0x18)   id 0x4004
// [checked]  original Write() at rva 0x25E50 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2  gameUserId:u8
class WritePacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4004;
    static const char* GetName() { return "WritePacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT"; }
    WritePacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT();
    ~WritePacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
    uint64_t                       gameUserId;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_GET_CHAT_SERVER_ADDR_RESULT   sizeof=40 (0x28)   id 0x402E
// [checked]  original Write() at rva 0x26050 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  ip:str16  port:u4  result:u2
class WritePacket_S2C_GET_CHAT_SERVER_ADDR_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x402E;
    static const char* GetName() { return "WritePacket_S2C_GET_CHAT_SERVER_ADDR_RESULT"; }
    WritePacket_S2C_GET_CHAT_SERVER_ADDR_RESULT();
    ~WritePacket_S2C_GET_CHAT_SERVER_ADDR_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    _P_String                      ip;  // +0x0010
    uint32_t                       port;  // +0x0020
    uint16_t                       result;  // +0x0024
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT   sizeof=56 (0x38)   id 0x4816
// [checked]  original Write() at rva 0x368A0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  Key:bin  signature:bin  range:u4  result:u2
class WritePacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4816;
    static const char* GetName() { return "WritePacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT"; }
    WritePacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT();
    ~WritePacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    _P_Binary                      Key;  // +0x0010
    _P_Binary                      signature;  // +0x0020
    uint32_t                       range;  // +0x0030
    uint16_t                       result;  // +0x0034
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_GET_USER_GAME_INFO_RESULT   sizeof=56 (0x38)   id 0x402B
// [checked]  original Write() at rva 0x259B0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2  gameID:u4  chClass:u4  chGender:u1  chLevel:u4  chGuild:u4  chIsGMaster:u1  chGDD:bin
class WritePacket_S2C_GET_USER_GAME_INFO_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x402B;
    static const char* GetName() { return "WritePacket_S2C_GET_USER_GAME_INFO_RESULT"; }
    WritePacket_S2C_GET_USER_GAME_INFO_RESULT();
    ~WritePacket_S2C_GET_USER_GAME_INFO_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
    uint32_t                       gameID;  // +0x0010
    uint32_t                       chClass;  // +0x0014
    uint8_t                        chGender;  // +0x0018
    uint32_t                       chLevel;  // +0x001c
    uint32_t                       chGuild;  // +0x0020
    uint8_t                        chIsGMaster;  // +0x0024
    _P_Binary                      chGDD;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_GM_LOGIN_RESULT   sizeof=16 (0x10)   id 0x4802
// [checked]  original Write() at rva 0x278E0 is linked; header widths match
// wire: _length:u2  _type:u2  gmUid:u4  result:u2
class WritePacket_S2C_GM_LOGIN_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4802;
    static const char* GetName() { return "WritePacket_S2C_GM_LOGIN_RESULT"; }
    WritePacket_S2C_GM_LOGIN_RESULT();
    ~WritePacket_S2C_GM_LOGIN_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       gmUid;  // +0x0008
    uint16_t                       result;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_JOINED_CHANNEL   sizeof=72 (0x48)   id 0x000F
// [checked]  original Write() at rva 0x22600 is linked; header widths match
// wire: _length:u2  _type:u2  recvGameUserId:u8  channelId:u4  gameUserId:u8  clientType:u2  chatName:str16  playncName:str16
class WritePacket_S2C_JOINED_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x000F;
    static const char* GetName() { return "WritePacket_S2C_JOINED_CHANNEL"; }
    WritePacket_S2C_JOINED_CHANNEL();
    ~WritePacket_S2C_JOINED_CHANNEL();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint64_t                       recvGameUserId;  // +0x0008
    uint32_t                       channelId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint16_t                       clientType;  // +0x0020
    _P_String                      chatName;  // +0x0028
    _P_String                      playncName;  // +0x0038
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_JOIN_CHANNEL_RESULT   sizeof=72 (0x48)   id 0x400E
// [read]     original Write at rva 0x21FE0 - Write() read in full: header widths, NULL-string rule, array count + element field order
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2  channelId:u4  isPublic:u1  password:str16  maxMember:u2  opGameUserId:u8  member[Write_S2C_JOIN_CHANNEL_RESULT_S_member]
class WritePacket_S2C_JOIN_CHANNEL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x400E;
    static const char* GetName() { return "WritePacket_S2C_JOIN_CHANNEL_RESULT"; }
    WritePacket_S2C_JOIN_CHANNEL_RESULT();
    ~WritePacket_S2C_JOIN_CHANNEL_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
    uint32_t                       channelId;  // +0x0010
    uint8_t                        isPublic;  // +0x0014
    _P_String                      password;  // +0x0018
    uint16_t                       maxMember;  // +0x0028
    uint64_t                       opGameUserId;  // +0x0030
    _P_VarArray<Write_S2C_JOIN_CHANNEL_RESULT_S_member> member;  // +0x0038
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_JOIN_OPEN_CHANNEL_RESULT   sizeof=20 (0x14)   id 0x4011
// [checked]  original Write() at rva 0x22B40 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2  channelId:u4
class WritePacket_S2C_JOIN_OPEN_CHANNEL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4011;
    static const char* GetName() { return "WritePacket_S2C_JOIN_OPEN_CHANNEL_RESULT"; }
    WritePacket_S2C_JOIN_OPEN_CHANNEL_RESULT();
    ~WritePacket_S2C_JOIN_OPEN_CHANNEL_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
    uint32_t                       channelId;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_KICK   sizeof=24 (0x18)   id 0x0006
// [checked]  original Write() at rva 0x21270 is linked; header widths match
// wire: _length:u2  _type:u2  recvGameUserId:u8  cause:u2
class WritePacket_S2C_KICK
{
public:
    static const uint16_t PACKET_ID = 0x0006;
    static const char* GetName() { return "WritePacket_S2C_KICK"; }
    WritePacket_S2C_KICK();
    ~WritePacket_S2C_KICK();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint64_t                       recvGameUserId;  // +0x0008
    uint16_t                       cause;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_LEFT_CHANNEL   sizeof=56 (0x38)   id 0x0013
// [checked]  original Write() at rva 0x22EF0 is linked; header widths match
// wire: _length:u2  _type:u2  recvGameUserId:u8  channelId:u4  gameUserId:u8  newOpGameUserId:u8  banned[Write_S2C_LEFT_CHANNEL_S_banned]
class WritePacket_S2C_LEFT_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x0013;
    static const char* GetName() { return "WritePacket_S2C_LEFT_CHANNEL"; }
    WritePacket_S2C_LEFT_CHANNEL();
    ~WritePacket_S2C_LEFT_CHANNEL();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint64_t                       recvGameUserId;  // +0x0008
    uint32_t                       channelId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint64_t                       newOpGameUserId;  // +0x0020
    _P_VarArray<Write_S2C_LEFT_CHANNEL_S_banned> banned;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_LOGIN_RESULT   sizeof=16 (0x10)   id 0x4002
// [checked]  original Write() at rva 0x210F0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2  nextSeed:u2
class WritePacket_S2C_LOGIN_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4002;
    static const char* GetName() { return "WritePacket_S2C_LOGIN_RESULT"; }
    WritePacket_S2C_LOGIN_RESULT();
    ~WritePacket_S2C_LOGIN_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
    uint16_t                       nextSeed;  // +0x000e
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_LOGIN_STATES_BY_CHATID_RESULT   sizeof=56 (0x38)   id 0x4808
// [checked]  original Write() at rva 0x34DF0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  gameServerId:u8  gameUserId:u8  chatName:str16  result:u2
class WritePacket_S2C_LOGIN_STATES_BY_CHATID_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4808;
    static const char* GetName() { return "WritePacket_S2C_LOGIN_STATES_BY_CHATID_RESULT"; }
    WritePacket_S2C_LOGIN_STATES_BY_CHATID_RESULT();
    ~WritePacket_S2C_LOGIN_STATES_BY_CHATID_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    _P_String                      chatName;  // +0x0020
    uint16_t                       result;  // +0x0030
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT   sizeof=56 (0x38)   id 0x480A
// [checked]  original Write() at rva 0x34DF0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  gameServerId:u8  gameUserId:u8  chatName:str16  result:u2
class WritePacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x480A;
    static const char* GetName() { return "WritePacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT"; }
    WritePacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT();
    ~WritePacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    _P_String                      chatName;  // +0x0020
    uint16_t                       result;  // +0x0030
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_MUTE_USER_RESULT   sizeof=32 (0x20)   id 0x4914
// [checked]  original Write() at rva 0x27320 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  channelId:u4  gameUserId:u8  result:u4
class WritePacket_S2C_MUTE_USER_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4914;
    static const char* GetName() { return "WritePacket_S2C_MUTE_USER_RESULT"; }
    WritePacket_S2C_MUTE_USER_RESULT();
    ~WritePacket_S2C_MUTE_USER_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       channelId;  // +0x000c
    uint64_t                       gameUserId;  // +0x0010
    uint32_t                       result;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_READY_CHATID_RESULT   sizeof=40 (0x28)   id 0x4804
// [checked]  original Write() at rva 0x34770 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  result:u2
class WritePacket_S2C_READY_CHATID_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4804;
    static const char* GetName() { return "WritePacket_S2C_READY_CHATID_RESULT"; }
    WritePacket_S2C_READY_CHATID_RESULT();
    ~WritePacket_S2C_READY_CHATID_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint16_t                       result;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_REQUEST_KICK_RESULT   sizeof=40 (0x28)   id 0x480C
// [checked]  original Write() at rva 0x351D0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  gameServerId:u8  gameUserId:u8  result:u2
class WritePacket_S2C_REQUEST_KICK_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x480C;
    static const char* GetName() { return "WritePacket_S2C_REQUEST_KICK_RESULT"; }
    WritePacket_S2C_REQUEST_KICK_RESULT();
    ~WritePacket_S2C_REQUEST_KICK_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint16_t                       result;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT   sizeof=40 (0x28)   id 0x4810
// [checked]  original Write() at rva 0x35B10 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  matchCount:u2  channel[Write_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel]
class WritePacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4810;
    static const char* GetName() { return "WritePacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT"; }
    WritePacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT();
    ~WritePacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    uint16_t                       matchCount;  // +0x0010
    _P_VarArray<Write_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel> channel;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_SEARCH_CHANNEL_RESULT   sizeof=32 (0x20)   id 0x4023
// [read]     original GetLength at rva 0x215E0 - GetLength() read in full: _length accumulates from 4 (the length/type prefix)
// wire: _length:u2  _type:u2  msgIndex:u4  matchCount:u2  channel[Write_S2C_SEARCH_CHANNEL_RESULT_S_channel]
class WritePacket_S2C_SEARCH_CHANNEL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4023;
    static const char* GetName() { return "WritePacket_S2C_SEARCH_CHANNEL_RESULT"; }
    WritePacket_S2C_SEARCH_CHANNEL_RESULT();
    ~WritePacket_S2C_SEARCH_CHANNEL_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       matchCount;  // +0x000c
    _P_VarArray<Write_S2C_SEARCH_CHANNEL_RESULT_S_channel> channel;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT   sizeof=56 (0x38)   id 0x4812
// [checked]  original Write() at rva 0x35F80 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  gameServerId:u8  gameUserId:u8  matchCount:u2  channel[Write_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel]
class WritePacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4812;
    static const char* GetName() { return "WritePacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT"; }
    WritePacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT();
    ~WritePacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint16_t                       matchCount;  // +0x0020
    _P_VarArray<Write_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel> channel;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT   sizeof=20 (0x14)   id 0x481C
// [checked]  original Write() at rva 0x37770 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  broadcast:u1  result:u2
class WritePacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x481C;
    static const char* GetName() { return "WritePacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT"; }
    WritePacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT();
    ~WritePacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    uint8_t                        broadcast;  // +0x0010
    uint16_t                       result;  // +0x0012
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_SPAMMER_REGIST_RESULT   sizeof=16 (0x10)   id 0x4035
// [checked]  original Write() at rva 0x278E0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2
class WritePacket_S2C_SPAMMER_REGIST_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4035;
    static const char* GetName() { return "WritePacket_S2C_SPAMMER_REGIST_RESULT"; }
    WritePacket_S2C_SPAMMER_REGIST_RESULT();
    ~WritePacket_S2C_SPAMMER_REGIST_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_START_VOICECHAT_RESULT   sizeof=104 (0x68)   id 0x4908
// [checked]  original Write() at rva 0x26BA0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  channelId:u4  result:u4  rendezvousServerAddr:str8  rendezvousServerPort:u2  relayServerAddr:str8  relayServerPort:u2  authKey:str8  roomId:u4  srcId:u4  mute:u1
class WritePacket_S2C_START_VOICECHAT_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4908;
    static const char* GetName() { return "WritePacket_S2C_START_VOICECHAT_RESULT"; }
    WritePacket_S2C_START_VOICECHAT_RESULT();
    ~WritePacket_S2C_START_VOICECHAT_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       channelId;  // +0x000c
    uint32_t                       result;  // +0x0010
    _P_StringA                     rendezvousServerAddr;  // +0x0018
    uint16_t                       rendezvousServerPort;  // +0x0028
    _P_StringA                     relayServerAddr;  // +0x0030
    uint16_t                       relayServerPort;  // +0x0040
    _P_StringA                     authKey;  // +0x0048
    uint32_t                       roomId;  // +0x0058
    uint32_t                       srcId;  // +0x005c
    uint8_t                        mute;  // +0x0060
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_STOP_VOICECHAT_RESULT   sizeof=20 (0x14)   id 0x4911
// [checked]  original Write() at rva 0x267D0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  channelId:u4  result:u4
class WritePacket_S2C_STOP_VOICECHAT_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4911;
    static const char* GetName() { return "WritePacket_S2C_STOP_VOICECHAT_RESULT"; }
    WritePacket_S2C_STOP_VOICECHAT_RESULT();
    ~WritePacket_S2C_STOP_VOICECHAT_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       channelId;  // +0x000c
    uint32_t                       result;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_UNBAN_FROM_CHANNEL_RESULT   sizeof=16 (0x10)   id 0x4021
// [checked]  original Write() at rva 0x278E0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2
class WritePacket_S2C_UNBAN_FROM_CHANNEL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4021;
    static const char* GetName() { return "WritePacket_S2C_UNBAN_FROM_CHANNEL_RESULT"; }
    WritePacket_S2C_UNBAN_FROM_CHANNEL_RESULT();
    ~WritePacket_S2C_UNBAN_FROM_CHANNEL_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_UNMUTE_USER_RESULT   sizeof=32 (0x20)   id 0x4917
// [checked]  original Write() at rva 0x27320 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  channelId:u4  gameUserId:u8  result:u4
class WritePacket_S2C_UNMUTE_USER_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4917;
    static const char* GetName() { return "WritePacket_S2C_UNMUTE_USER_RESULT"; }
    WritePacket_S2C_UNMUTE_USER_RESULT();
    ~WritePacket_S2C_UNMUTE_USER_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       channelId;  // +0x000c
    uint64_t                       gameUserId;  // +0x0010
    uint32_t                       result;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_USER_MUTED   sizeof=24 (0x18)   id 0x0915
// [checked]  original Write() at rva 0x27640 is linked; header widths match
// wire: _length:u2  _type:u2  channelId:u4  gameUserId:u8
class WritePacket_S2C_USER_MUTED
{
public:
    static const uint16_t PACKET_ID = 0x0915;
    static const char* GetName() { return "WritePacket_S2C_USER_MUTED"; }
    WritePacket_S2C_USER_MUTED();
    ~WritePacket_S2C_USER_MUTED();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       channelId;  // +0x0008
    uint64_t                       gameUserId;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_USER_UNMUTED   sizeof=24 (0x18)   id 0x0918
// [checked]  original Write() at rva 0x27640 is linked; header widths match
// wire: _length:u2  _type:u2  channelId:u4  gameUserId:u8
class WritePacket_S2C_USER_UNMUTED
{
public:
    static const uint16_t PACKET_ID = 0x0918;
    static const char* GetName() { return "WritePacket_S2C_USER_UNMUTED"; }
    WritePacket_S2C_USER_UNMUTED();
    ~WritePacket_S2C_USER_UNMUTED();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       channelId;  // +0x0008
    uint64_t                       gameUserId;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_VERSION_INFO_RESULT   sizeof=16 (0x10)   id 0x4031
// [checked]  original Write() at rva 0x278E0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2
class WritePacket_S2C_VERSION_INFO_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4031;
    static const char* GetName() { return "WritePacket_S2C_VERSION_INFO_RESULT"; }
    WritePacket_S2C_VERSION_INFO_RESULT();
    ~WritePacket_S2C_VERSION_INFO_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_VOICECHAT_ACTIVATED   sizeof=24 (0x18)   id 0x0903
// [checked]  original Write() at rva 0x26630 is linked; header widths match
// wire: _length:u2  _type:u2  channelId:u4  transportType:u1  maxSpeaker:u4  muteType:u1
class WritePacket_S2C_VOICECHAT_ACTIVATED
{
public:
    static const uint16_t PACKET_ID = 0x0903;
    static const char* GetName() { return "WritePacket_S2C_VOICECHAT_ACTIVATED"; }
    WritePacket_S2C_VOICECHAT_ACTIVATED();
    ~WritePacket_S2C_VOICECHAT_ACTIVATED();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       channelId;  // +0x0008
    uint8_t                        transportType;  // +0x000c
    uint32_t                       maxSpeaker;  // +0x0010
    uint8_t                        muteType;  // +0x0014
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_VOICECHAT_DEACTIVATED   sizeof=16 (0x10)   id 0x0906
// [checked]  original Write() at rva 0x278E0 is linked; header widths match
// wire: _length:u2  _type:u2  channelId:u4  cause:u2
class WritePacket_S2C_VOICECHAT_DEACTIVATED
{
public:
    static const uint16_t PACKET_ID = 0x0906;
    static const char* GetName() { return "WritePacket_S2C_VOICECHAT_DEACTIVATED"; }
    WritePacket_S2C_VOICECHAT_DEACTIVATED();
    ~WritePacket_S2C_VOICECHAT_DEACTIVATED();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       channelId;  // +0x0008
    uint16_t                       cause;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_VOICECHAT_PROPERTY_CHANGED   sizeof=20 (0x14)   id 0x0921
// [checked]  original Write() at rva 0x27A60 is linked; header widths match
// wire: _length:u2  _type:u2  channelId:u4  maxSpeaker:u4  muteType:u1  propertyFlag:u1
class WritePacket_S2C_VOICECHAT_PROPERTY_CHANGED
{
public:
    static const uint16_t PACKET_ID = 0x0921;
    static const char* GetName() { return "WritePacket_S2C_VOICECHAT_PROPERTY_CHANGED"; }
    WritePacket_S2C_VOICECHAT_PROPERTY_CHANGED();
    ~WritePacket_S2C_VOICECHAT_PROPERTY_CHANGED();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       channelId;  // +0x0008
    uint32_t                       maxSpeaker;  // +0x000c
    uint8_t                        muteType;  // +0x0010
    uint8_t                        propertyFlag;  // +0x0011
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_VOICECHAT_STARTED   sizeof=32 (0x20)   id 0x0909
// [checked]  original Write() at rva 0x26FD0 is linked; header widths match
// wire: _length:u2  _type:u2  channelId:u4  gameUserId:u8  srcId:u4  mute:u1
class WritePacket_S2C_VOICECHAT_STARTED
{
public:
    static const uint16_t PACKET_ID = 0x0909;
    static const char* GetName() { return "WritePacket_S2C_VOICECHAT_STARTED"; }
    WritePacket_S2C_VOICECHAT_STARTED();
    ~WritePacket_S2C_VOICECHAT_STARTED();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       channelId;  // +0x0008
    uint64_t                       gameUserId;  // +0x0010
    uint32_t                       srcId;  // +0x0018
    uint8_t                        mute;  // +0x001c
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_S2C_VOICECHAT_STOPPED   sizeof=24 (0x18)   id 0x0912
// [checked]  original Write() at rva 0x27640 is linked; header widths match
// wire: _length:u2  _type:u2  channelId:u4  gameUserId:u8
class WritePacket_S2C_VOICECHAT_STOPPED
{
public:
    static const uint16_t PACKET_ID = 0x0912;
    static const char* GetName() { return "WritePacket_S2C_VOICECHAT_STOPPED"; }
    WritePacket_S2C_VOICECHAT_STOPPED();
    ~WritePacket_S2C_VOICECHAT_STOPPED();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       channelId;  // +0x0008
    uint64_t                       gameUserId;  // +0x0010
};

// ============================================================================================================
// Agent -> game server  (A2G)
// ============================================================================================================

// ----------------------------------------------------------------------------------------------------------
// WritePacket_A2G_AUTHENTICATE_GUILD   sizeof=48 (0x30)   id 0x4008
// [checked]  original Write() at rva 0x024A0 is linked; header widths match
// wire: _length:u2  _type:u2  channelName:str16  gameServerId:u8  gameUserId:u8  cause:u4
class WritePacket_A2G_AUTHENTICATE_GUILD
{
public:
    static const uint16_t PACKET_ID = 0x4008;
    static const char* GetName() { return "WritePacket_A2G_AUTHENTICATE_GUILD"; }
    WritePacket_A2G_AUTHENTICATE_GUILD();
    ~WritePacket_A2G_AUTHENTICATE_GUILD();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    _P_String                      channelName;  // +0x0008
    uint64_t                       gameServerId;  // +0x0018
    uint64_t                       gameUserId;  // +0x0020
    uint32_t                       cause;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_A2G_AUTHENTICATE_USER   sizeof=48 (0x30)   id 0x4003
// [checked]  original Write() at rva 0x024A0 is linked; header widths match
// wire: _length:u2  _type:u2  characterName:str16  gameServerId:u8  gameUserId:u8  cause:u4
class WritePacket_A2G_AUTHENTICATE_USER
{
public:
    static const uint16_t PACKET_ID = 0x4003;
    static const char* GetName() { return "WritePacket_A2G_AUTHENTICATE_USER"; }
    WritePacket_A2G_AUTHENTICATE_USER();
    ~WritePacket_A2G_AUTHENTICATE_USER();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    _P_String                      characterName;  // +0x0008
    uint64_t                       gameServerId;  // +0x0018
    uint64_t                       gameUserId;  // +0x0020
    uint32_t                       cause;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_A2G_PROTOCOL_VERSION   sizeof=12 (0xc)   id 0x0007
// [checked]  original Write() at rva 0x02BE0 is linked; header widths match
// wire: _length:u2  _type:u2  protocolVersion:u4
class WritePacket_A2G_PROTOCOL_VERSION
{
public:
    static const uint16_t PACKET_ID = 0x0007;
    static const char* GetName() { return "WritePacket_A2G_PROTOCOL_VERSION"; }
    WritePacket_A2G_PROTOCOL_VERSION();
    ~WritePacket_A2G_PROTOCOL_VERSION();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       protocolVersion;  // +0x0008
};

// ============================================================================================================
// Agent -> management server  (A2M)
// ============================================================================================================

// ----------------------------------------------------------------------------------------------------------
// WritePacket_A2M_GET_RUN_TIME_INFO_RESULT   sizeof=48 (0x30)   id 0x0803
// [checked]  original Write() at rva 0x4F3A0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u2  result:u2  subWCRev:u4  tickCount:u4  time:u8  info[Write_A2M_GET_RUN_TIME_INFO_RESULT_S_info]
class WritePacket_A2M_GET_RUN_TIME_INFO_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x0803;
    static const char* GetName() { return "WritePacket_A2M_GET_RUN_TIME_INFO_RESULT"; }
    WritePacket_A2M_GET_RUN_TIME_INFO_RESULT();
    ~WritePacket_A2M_GET_RUN_TIME_INFO_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint16_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000a
    uint32_t                       subWCRev;  // +0x000c
    uint32_t                       tickCount;  // +0x0010
    int64_t                        time;  // +0x0018
    _P_VarArray<Write_A2M_GET_RUN_TIME_INFO_RESULT_S_info> info;  // +0x0020
};

// ============================================================================================================
// Client -> server  (C2S)  - dispatched by ChattingPacketParserHandler
// ============================================================================================================

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_ACTIVATE_VOICECHAT   sizeof=32 (0x20)   id 0x4901
// [checked]  original Read() at rva 0x26230 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  channelId:u4  transportType:u1  maxSpeaker:u4  muteType:u1
class ReadPacket_C2S_ACTIVATE_VOICECHAT
{
public:
    static const uint16_t PACKET_ID = 0x4901;
    static const char* GetName() { return "ReadPacket_C2S_ACTIVATE_VOICECHAT"; }
    ReadPacket_C2S_ACTIVATE_VOICECHAT();
    ~ReadPacket_C2S_ACTIVATE_VOICECHAT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       channelId;  // +0x0010
    uint8_t                        transportType;  // +0x0014
    uint32_t                       maxSpeaker;  // +0x0018
    uint8_t                        muteType;  // +0x001c
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_BAN_FROM_CHANNEL   sizeof=48 (0x30)   id 0x401B
// [checked]  original Read() at rva 0x249E0 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelId:u4  bannedGameUserId:u8
class ReadPacket_C2S_BAN_FROM_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x401B;
    static const char* GetName() { return "ReadPacket_C2S_BAN_FROM_CHANNEL"; }
    ReadPacket_C2S_BAN_FROM_CHANNEL();
    ~ReadPacket_C2S_BAN_FROM_CHANNEL();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       channelId;  // +0x0020
    uint64_t                       bannedGameUserId;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_BLOCK_USER_BY_GM   sizeof=56 (0x38)
// [checked]  original Read() at rva 0x37210 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4  gameServerId:u8  gameUserId:u8  channelName:str16  blockingTime:u4
class ReadPacket_C2S_BLOCK_USER_BY_GM
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_C2S_BLOCK_USER_BY_GM"; }
    ReadPacket_C2S_BLOCK_USER_BY_GM();
    ~ReadPacket_C2S_BLOCK_USER_BY_GM();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
    uint64_t                       gameServerId;  // +0x0018
    uint64_t                       gameUserId;  // +0x0020
    wchar_t*                       channelName;  // +0x0028
    uint32_t                       blockingTime;  // +0x0030
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR   sizeof=48 (0x30)   id 0x4024
// [checked]  original Read() at rva 0x249E0 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelId:u4  newOpGameUserId:u8
class ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR
{
public:
    static const uint16_t PACKET_ID = 0x4024;
    static const char* GetName() { return "ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR"; }
    ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR();
    ~ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       channelId;  // +0x0020
    uint64_t                       newOpGameUserId;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM   sizeof=48 (0x30)
// [checked]  original Read() at rva 0x361E0 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4  channelName:str16  newOpGameServerId:u8  newOpGameUserId:u8
class ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM"; }
    ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM();
    ~ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
    wchar_t*                       channelName;  // +0x0018
    uint64_t                       newOpGameServerId;  // +0x0020
    uint64_t                       newOpGameUserId;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_CHANGE_CHANNEL_PROPERTY   sizeof=56 (0x38)   id 0x4027
// [checked]  original Read() at rva 0x24FA0 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelId:u4  isPublic:u1  password:str16  maxMember:u2  propertyFlag:u1
class ReadPacket_C2S_CHANGE_CHANNEL_PROPERTY
{
public:
    static const uint16_t PACKET_ID = 0x4027;
    static const char* GetName() { return "ReadPacket_C2S_CHANGE_CHANNEL_PROPERTY"; }
    ReadPacket_C2S_CHANGE_CHANNEL_PROPERTY();
    ~ReadPacket_C2S_CHANGE_CHANNEL_PROPERTY();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       channelId;  // +0x0020
    uint8_t                        isPublic;  // +0x0024
    wchar_t*                       password;  // +0x0028
    uint16_t                       maxMember;  // +0x0030
    uint8_t                        propertyFlag;  // +0x0032
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_CHANGE_VOICECHAT_PROPERTY   sizeof=28 (0x1c)   id 0x4919
// [checked]  original Read() at rva 0x27750 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  channelId:u4  maxSpeaker:u4  muteType:u1  propertyFlag:u1
class ReadPacket_C2S_CHANGE_VOICECHAT_PROPERTY
{
public:
    static const uint16_t PACKET_ID = 0x4919;
    static const char* GetName() { return "ReadPacket_C2S_CHANGE_VOICECHAT_PROPERTY"; }
    ReadPacket_C2S_CHANGE_VOICECHAT_PROPERTY();
    ~ReadPacket_C2S_CHANGE_VOICECHAT_PROPERTY();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       channelId;  // +0x0010
    uint32_t                       maxSpeaker;  // +0x0014
    uint8_t                        muteType;  // +0x0018
    uint8_t                        propertyFlag;  // +0x0019
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_CHANNEL_CHATTING   sizeof=48 (0x30)   id 0x0018
// [checked]  original Read() at rva 0x23BB0 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  gameServerId:u8  gameUserId:u8  channelId:u4  messageType:u1  text:str16
class ReadPacket_C2S_CHANNEL_CHATTING
{
public:
    static const uint16_t PACKET_ID = 0x0018;
    static const char* GetName() { return "ReadPacket_C2S_CHANNEL_CHATTING"; }
    ReadPacket_C2S_CHANNEL_CHATTING();
    ~ReadPacket_C2S_CHANNEL_CHATTING();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       channelId;  // +0x0020
    uint8_t                        messageType;  // +0x0024
    wchar_t*                       text;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_CHANNEL_CHATTING_BY_GM   sizeof=48 (0x30)
// [checked]  original Read() at rva 0x36B50 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  gmUid:u4  gameServerId:u8  gameUserId:u8  channelName:str16  text:str16
class ReadPacket_C2S_CHANNEL_CHATTING_BY_GM
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_C2S_CHANNEL_CHATTING_BY_GM"; }
    ReadPacket_C2S_CHANNEL_CHATTING_BY_GM();
    ~ReadPacket_C2S_CHANNEL_CHATTING_BY_GM();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    wchar_t*                       channelName;  // +0x0020
    wchar_t*                       text;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_CHANNEL_CHATTING_EX   sizeof=72 (0x48)   id 0x002F
// [checked]  original Read() at rva 0x23E20 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  gameServerId:u8  gameUserId:u8  channelId:u4  messageType:u1  actorZoneId:u8  actorZoneUid:u8  actorLocationXYZ:str16  text:str16
class ReadPacket_C2S_CHANNEL_CHATTING_EX
{
public:
    static const uint16_t PACKET_ID = 0x002F;
    static const char* GetName() { return "ReadPacket_C2S_CHANNEL_CHATTING_EX"; }
    ReadPacket_C2S_CHANNEL_CHATTING_EX();
    ~ReadPacket_C2S_CHANNEL_CHATTING_EX();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       channelId;  // +0x0020
    uint8_t                        messageType;  // +0x0024
    uint64_t                       actorZoneId;  // +0x0028
    uint64_t                       actorZoneUid;  // +0x0030
    wchar_t*                       actorLocationXYZ;  // +0x0038
    wchar_t*                       text;  // +0x0040
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_CREATE_AND_JOIN_CHANNEL   sizeof=64 (0x40)   id 0x4032
// [checked]  original Read() at rva 0x21950 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelName:str16  isPublic:u1  isVoice:u1  isGuild:u1  race:u4  password:str16  maxMember:u2
class ReadPacket_C2S_CREATE_AND_JOIN_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x4032;
    static const char* GetName() { return "ReadPacket_C2S_CREATE_AND_JOIN_CHANNEL"; }
    ReadPacket_C2S_CREATE_AND_JOIN_CHANNEL();
    ~ReadPacket_C2S_CREATE_AND_JOIN_CHANNEL();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    wchar_t*                       channelName;  // +0x0020
    uint8_t                        isPublic;  // +0x0028
    uint8_t                        isVoice;  // +0x0029
    uint8_t                        isGuild;  // +0x002a
    uint32_t                       race;  // +0x002c
    wchar_t*                       password;  // +0x0030
    uint16_t                       maxMember;  // +0x0038
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_CREATE_CHANNEL   sizeof=64 (0x40)   id 0x400B
// [checked]  original Read() at rva 0x21950 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelName:str16  isPublic:u1  isVoice:u1  isGuild:u1  race:u4  password:str16  maxMember:u2
class ReadPacket_C2S_CREATE_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x400B;
    static const char* GetName() { return "ReadPacket_C2S_CREATE_CHANNEL"; }
    ReadPacket_C2S_CREATE_CHANNEL();
    ~ReadPacket_C2S_CREATE_CHANNEL();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    wchar_t*                       channelName;  // +0x0020
    uint8_t                        isPublic;  // +0x0028
    uint8_t                        isVoice;  // +0x0029
    uint8_t                        isGuild;  // +0x002a
    uint32_t                       race;  // +0x002c
    wchar_t*                       password;  // +0x0030
    uint16_t                       maxMember;  // +0x0038
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_DEACTIVATE_VOICECHAT   sizeof=20 (0x14)   id 0x4904
// [checked]  original Read() at rva 0x27110 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  channelId:u4
class ReadPacket_C2S_DEACTIVATE_VOICECHAT
{
public:
    static const uint16_t PACKET_ID = 0x4904;
    static const char* GetName() { return "ReadPacket_C2S_DEACTIVATE_VOICECHAT"; }
    ReadPacket_C2S_DEACTIVATE_VOICECHAT();
    ~ReadPacket_C2S_DEACTIVATE_VOICECHAT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       channelId;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_DESTROY_CHANNEL   sizeof=32 (0x20)
// [checked]  original Read() at rva 0x35330 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4  channelName:str16
class ReadPacket_C2S_DESTROY_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_C2S_DESTROY_CHANNEL"; }
    ReadPacket_C2S_DESTROY_CHANNEL();
    ~ReadPacket_C2S_DESTROY_CHANNEL();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
    wchar_t*                       channelName;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_GET_CHANNEL_BANNED_MEMBER   sizeof=40 (0x28)   id 0x4016
// [checked]  original Read() at rva 0x236E0 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelId:u4
class ReadPacket_C2S_GET_CHANNEL_BANNED_MEMBER
{
public:
    static const uint16_t PACKET_ID = 0x4016;
    static const char* GetName() { return "ReadPacket_C2S_GET_CHANNEL_BANNED_MEMBER"; }
    ReadPacket_C2S_GET_CHANNEL_BANNED_MEMBER();
    ~ReadPacket_C2S_GET_CHANNEL_BANNED_MEMBER();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       channelId;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_GET_CHANNEL_MEMBER   sizeof=40 (0x28)   id 0x4014
// [checked]  original Read() at rva 0x236E0 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelId:u4
class ReadPacket_C2S_GET_CHANNEL_MEMBER
{
public:
    static const uint16_t PACKET_ID = 0x4014;
    static const char* GetName() { return "ReadPacket_C2S_GET_CHANNEL_MEMBER"; }
    ReadPacket_C2S_GET_CHANNEL_MEMBER();
    ~ReadPacket_C2S_GET_CHANNEL_MEMBER();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       channelId;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_GET_CHATID   sizeof=24 (0x18)
// [checked]  original Read() at rva 0x348F0 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  chatName:str16
class ReadPacket_C2S_GET_CHATID
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_C2S_GET_CHATID"; }
    ReadPacket_C2S_GET_CHATID();
    ~ReadPacket_C2S_GET_CHATID();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    wchar_t*                       chatName;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_GET_CHAT_ID_FROM_GLOBAL   sizeof=40 (0x28)   id 0x4003
// [checked]  original Read() at rva 0x25BE0 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerID:u8  gameUserID:u8  chatName:str16
class ReadPacket_C2S_GET_CHAT_ID_FROM_GLOBAL
{
public:
    static const uint16_t PACKET_ID = 0x4003;
    static const char* GetName() { return "ReadPacket_C2S_GET_CHAT_ID_FROM_GLOBAL"; }
    ReadPacket_C2S_GET_CHAT_ID_FROM_GLOBAL();
    ~ReadPacket_C2S_GET_CHAT_ID_FROM_GLOBAL();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerID;  // +0x0010
    uint64_t                       gameUserID;  // +0x0018
    wchar_t*                       chatName;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_GET_CHAT_SERVER_ADDR   sizeof=32 (0x20)   id 0x402D
// [checked]  original Read() at rva 0x27470 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameID:u4  gameServerID:u8
class ReadPacket_C2S_GET_CHAT_SERVER_ADDR
{
public:
    static const uint16_t PACKET_ID = 0x402D;
    static const char* GetName() { return "ReadPacket_C2S_GET_CHAT_SERVER_ADDR"; }
    ReadPacket_C2S_GET_CHAT_SERVER_ADDR();
    ~ReadPacket_C2S_GET_CHAT_SERVER_ADDR();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gameID;  // +0x0010
    uint64_t                       gameServerID;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_GET_SIGNATURE_KEY_RANGE   sizeof=20 (0x14)
// [checked]  original Read() at rva 0x27110 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4
class ReadPacket_C2S_GET_SIGNATURE_KEY_RANGE
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_C2S_GET_SIGNATURE_KEY_RANGE"; }
    ReadPacket_C2S_GET_SIGNATURE_KEY_RANGE();
    ~ReadPacket_C2S_GET_SIGNATURE_KEY_RANGE();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_GET_USER_GAME_INFO   sizeof=24 (0x18)   id 0x402A
// [checked]  original Read() at rva 0x25760 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameUserId:u8
class ReadPacket_C2S_GET_USER_GAME_INFO
{
public:
    static const uint16_t PACKET_ID = 0x402A;
    static const char* GetName() { return "ReadPacket_C2S_GET_USER_GAME_INFO"; }
    ReadPacket_C2S_GET_USER_GAME_INFO();
    ~ReadPacket_C2S_GET_USER_GAME_INFO();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameUserId;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_GM_LOGIN   sizeof=12 (0xc)
// [checked]  original Read() at rva 0x344C0 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2
class ReadPacket_C2S_GM_LOGIN
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_C2S_GM_LOGIN"; }
    ReadPacket_C2S_GM_LOGIN();
    ~ReadPacket_C2S_GM_LOGIN();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_JOIN_CHANNEL   sizeof=48 (0x30)   id 0x400D
// [checked]  original Read() at rva 0x36B50 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelName:str16  password:str16
class ReadPacket_C2S_JOIN_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x400D;
    static const char* GetName() { return "ReadPacket_C2S_JOIN_CHANNEL"; }
    ReadPacket_C2S_JOIN_CHANNEL();
    ~ReadPacket_C2S_JOIN_CHANNEL();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    wchar_t*                       channelName;  // +0x0020
    wchar_t*                       password;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_JOIN_OPEN_CHANNEL   sizeof=48 (0x30)   id 0x4010
// [checked]  original Read() at rva 0x228B0 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelName:str16  race:u4
class ReadPacket_C2S_JOIN_OPEN_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x4010;
    static const char* GetName() { return "ReadPacket_C2S_JOIN_OPEN_CHANNEL"; }
    ReadPacket_C2S_JOIN_OPEN_CHANNEL();
    ~ReadPacket_C2S_JOIN_OPEN_CHANNEL();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    wchar_t*                       channelName;  // +0x0020
    uint32_t                       race;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_KEEP_ALIVE   sizeof=32 (0x20)
// [mirror]    inverse of WritePacket_C2S_KEEP_ALIVE;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  _seq:u2  gameServerId:u8  gameUserId:u8
class ReadPacket_C2S_KEEP_ALIVE
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_C2S_KEEP_ALIVE"; }
    ReadPacket_C2S_KEEP_ALIVE();
    ~ReadPacket_C2S_KEEP_ALIVE();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_LEAVE_CHANNEL   sizeof=40 (0x28)   id 0x0012
// [checked]  original Read() at rva 0x22C40 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  gameServerId:u8  gameUserId:u8  channelId:u4
class ReadPacket_C2S_LEAVE_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x0012;
    static const char* GetName() { return "ReadPacket_C2S_LEAVE_CHANNEL"; }
    ReadPacket_C2S_LEAVE_CHANNEL();
    ~ReadPacket_C2S_LEAVE_CHANNEL();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       channelId;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_LOGIN_STATES_BY_CHATID   sizeof=40 (0x28)
// [checked]  original Read() at rva 0x35D30 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4  gameServerId:u8  gameUserId:u8
class ReadPacket_C2S_LOGIN_STATES_BY_CHATID
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_C2S_LOGIN_STATES_BY_CHATID"; }
    ReadPacket_C2S_LOGIN_STATES_BY_CHATID();
    ~ReadPacket_C2S_LOGIN_STATES_BY_CHATID();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
    uint64_t                       gameServerId;  // +0x0018
    uint64_t                       gameUserId;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_LOGIN_STATES_BY_CHATNAME   sizeof=32 (0x20)
// [checked]  original Read() at rva 0x35330 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4  chatName:str16
class ReadPacket_C2S_LOGIN_STATES_BY_CHATNAME
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_C2S_LOGIN_STATES_BY_CHATNAME"; }
    ReadPacket_C2S_LOGIN_STATES_BY_CHATNAME();
    ~ReadPacket_C2S_LOGIN_STATES_BY_CHATNAME();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
    wchar_t*                       chatName;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_MUTE_USER   sizeof=32 (0x20)   id 0x4913
// [checked]  original Read() at rva 0x27470 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  channelId:u4  gameUserId:u8
class ReadPacket_C2S_MUTE_USER
{
public:
    static const uint16_t PACKET_ID = 0x4913;
    static const char* GetName() { return "ReadPacket_C2S_MUTE_USER"; }
    ReadPacket_C2S_MUTE_USER();
    ~ReadPacket_C2S_MUTE_USER();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       channelId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_NP_LOGIN   sizeof=88 (0x58)   id 0x4006
// [checked]  original Read() at rva 0x20B90 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameName:str16  gameID:u4  gameServerID:u8  gameUserID:u8  chatName:str16  playncName:str16  clientType:u2  authnToken:str8  clientIp:str8
class ReadPacket_C2S_NP_LOGIN
{
public:
    static const uint16_t PACKET_ID = 0x4006;
    static const char* GetName() { return "ReadPacket_C2S_NP_LOGIN"; }
    ReadPacket_C2S_NP_LOGIN();
    ~ReadPacket_C2S_NP_LOGIN();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    wchar_t*                       gameName;  // +0x0010
    uint32_t                       gameID;  // +0x0018
    uint64_t                       gameServerID;  // +0x0020
    uint64_t                       gameUserID;  // +0x0028
    wchar_t*                       chatName;  // +0x0030
    wchar_t*                       playncName;  // +0x0038
    uint16_t                       clientType;  // +0x0040
    char*                          authnToken;  // +0x0048
    char*                          clientIp;  // +0x0050
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_READY_CHATID   sizeof=32 (0x20)
// [checked]  original Read() at rva 0x345C0 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8
class ReadPacket_C2S_READY_CHATID
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_C2S_READY_CHATID"; }
    ReadPacket_C2S_READY_CHATID();
    ~ReadPacket_C2S_READY_CHATID();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_REQUEST_KICK   sizeof=40 (0x28)
// [checked]  original Read() at rva 0x35D30 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4  gameServerId:u8  gameUserId:u8
class ReadPacket_C2S_REQUEST_KICK
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_C2S_REQUEST_KICK"; }
    ReadPacket_C2S_REQUEST_KICK();
    ~ReadPacket_C2S_REQUEST_KICK();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
    uint64_t                       gameServerId;  // +0x0018
    uint64_t                       gameUserId;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_SEARCH_CHANNEL   sizeof=48 (0x30)   id 0x4022
// [checked]  original Read() at rva 0x21350 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  pattern:str16  skipCount:u2  searchCount:u2
class ReadPacket_C2S_SEARCH_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x4022;
    static const char* GetName() { return "ReadPacket_C2S_SEARCH_CHANNEL"; }
    ReadPacket_C2S_SEARCH_CHANNEL();
    ~ReadPacket_C2S_SEARCH_CHANNEL();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    wchar_t*                       pattern;  // +0x0020
    uint16_t                       skipCount;  // +0x0028
    uint16_t                       searchCount;  // +0x002a
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_SEARCH_CHANNEL_BY_GM   sizeof=40 (0x28)
// [checked]  original Read() at rva 0x357A0 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4  pattern:str16  skipCount:u2  searchCount:u2
class ReadPacket_C2S_SEARCH_CHANNEL_BY_GM
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_C2S_SEARCH_CHANNEL_BY_GM"; }
    ReadPacket_C2S_SEARCH_CHANNEL_BY_GM();
    ~ReadPacket_C2S_SEARCH_CHANNEL_BY_GM();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
    wchar_t*                       pattern;  // +0x0018
    uint16_t                       skipCount;  // +0x0020
    uint16_t                       searchCount;  // +0x0022
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_SEARCH_JOINNED_CHANNEL   sizeof=40 (0x28)
// [checked]  original Read() at rva 0x35D30 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4  gameServerId:u8  gameUserId:u8
class ReadPacket_C2S_SEARCH_JOINNED_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_C2S_SEARCH_JOINNED_CHANNEL"; }
    ReadPacket_C2S_SEARCH_JOINNED_CHANNEL();
    ~ReadPacket_C2S_SEARCH_JOINNED_CHANNEL();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
    uint64_t                       gameServerId;  // +0x0018
    uint64_t                       gameUserId;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_SET_OPEN_CHANNEL_BROADCAST   sizeof=24 (0x18)
// [checked]  original Read() at rva 0x375C0 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4  broadcast:u1
class ReadPacket_C2S_SET_OPEN_CHANNEL_BROADCAST
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_C2S_SET_OPEN_CHANNEL_BROADCAST"; }
    ReadPacket_C2S_SET_OPEN_CHANNEL_BROADCAST();
    ~ReadPacket_C2S_SET_OPEN_CHANNEL_BROADCAST();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
    uint8_t                        broadcast;  // +0x0014
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_SET_USER_GAME_INFO   sizeof=48 (0x30)   id 0x002C
// [checked]  original Read() at rva 0x25540 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  chClass:u4  chGender:u1  chLevel:u4  chGuild:u4  chIsGMaster:u1  chGDD:bin
class ReadPacket_C2S_SET_USER_GAME_INFO
{
public:
    static const uint16_t PACKET_ID = 0x002C;
    static const char* GetName() { return "ReadPacket_C2S_SET_USER_GAME_INFO"; }
    ReadPacket_C2S_SET_USER_GAME_INFO();
    ~ReadPacket_C2S_SET_USER_GAME_INFO();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       chClass;  // +0x000c
    uint8_t                        chGender;  // +0x0010
    uint32_t                       chLevel;  // +0x0014
    uint32_t                       chGuild;  // +0x0018
    uint8_t                        chIsGMaster;  // +0x001c
    void*                          chGDD;  // +0x0020
    int32_t                        chGDDLen;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_SIGNATURE_LOGIN   sizeof=88 (0x58)   id 0x4005
// [read]     original Read at rva 0x20690 - Read() read in full: header widths, string shape, bounds check, derived <ptr>Len field
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameName:str16  gameID:u4  gameServerID:u8  gameUserID:u8  macAddress:u8  chatName:str16  playncName:str16  encryptedData:bin
class ReadPacket_C2S_SIGNATURE_LOGIN
{
public:
    static const uint16_t PACKET_ID = 0x4005;
    static const char* GetName() { return "ReadPacket_C2S_SIGNATURE_LOGIN"; }
    ReadPacket_C2S_SIGNATURE_LOGIN();
    ~ReadPacket_C2S_SIGNATURE_LOGIN();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    wchar_t*                       gameName;  // +0x0010
    uint32_t                       gameID;  // +0x0018
    uint64_t                       gameServerID;  // +0x0020
    uint64_t                       gameUserID;  // +0x0028
    uint64_t                       macAddress;  // +0x0030
    wchar_t*                       chatName;  // +0x0038
    wchar_t*                       playncName;  // +0x0040
    void*                          encryptedData;  // +0x0048
    int32_t                        encryptedDataLen;  // +0x0050
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_SPAMMER_REGIST   sizeof=56 (0x38)   id 0x4034
// [checked]  original Read() at rva 0x27BD0 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  spammerChatName:str16  reason:str16  message:str16
class ReadPacket_C2S_SPAMMER_REGIST
{
public:
    static const uint16_t PACKET_ID = 0x4034;
    static const char* GetName() { return "ReadPacket_C2S_SPAMMER_REGIST"; }
    ReadPacket_C2S_SPAMMER_REGIST();
    ~ReadPacket_C2S_SPAMMER_REGIST();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    wchar_t*                       spammerChatName;  // +0x0020
    wchar_t*                       reason;  // +0x0028
    wchar_t*                       message;  // +0x0030
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_START_VOICECHAT   sizeof=20 (0x14)   id 0x4907
// [checked]  original Read() at rva 0x27110 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  channelId:u4
class ReadPacket_C2S_START_VOICECHAT
{
public:
    static const uint16_t PACKET_ID = 0x4907;
    static const char* GetName() { return "ReadPacket_C2S_START_VOICECHAT"; }
    ReadPacket_C2S_START_VOICECHAT();
    ~ReadPacket_C2S_START_VOICECHAT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       channelId;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_STOP_VOICECHAT   sizeof=20 (0x14)   id 0x4910
// [checked]  original Read() at rva 0x27110 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  channelId:u4
class ReadPacket_C2S_STOP_VOICECHAT
{
public:
    static const uint16_t PACKET_ID = 0x4910;
    static const char* GetName() { return "ReadPacket_C2S_STOP_VOICECHAT"; }
    ReadPacket_C2S_STOP_VOICECHAT();
    ~ReadPacket_C2S_STOP_VOICECHAT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       channelId;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_UNBAN_FROM_CHANNEL   sizeof=48 (0x30)   id 0x4020
// [checked]  original Read() at rva 0x249E0 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelId:u4  unbannedGameUserId:u8
class ReadPacket_C2S_UNBAN_FROM_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x4020;
    static const char* GetName() { return "ReadPacket_C2S_UNBAN_FROM_CHANNEL"; }
    ReadPacket_C2S_UNBAN_FROM_CHANNEL();
    ~ReadPacket_C2S_UNBAN_FROM_CHANNEL();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       channelId;  // +0x0020
    uint64_t                       unbannedGameUserId;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_UNMUTE_USER   sizeof=32 (0x20)   id 0x4916
// [checked]  original Read() at rva 0x27470 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  channelId:u4  gameUserId:u8
class ReadPacket_C2S_UNMUTE_USER
{
public:
    static const uint16_t PACKET_ID = 0x4916;
    static const char* GetName() { return "ReadPacket_C2S_UNMUTE_USER"; }
    ReadPacket_C2S_UNMUTE_USER();
    ~ReadPacket_C2S_UNMUTE_USER();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       channelId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_VERSION_INFO   sizeof=24 (0x18)
// [checked]  original Read() at rva 0x20490 is linked; header widths match
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  major:u4  minor:u4
class ReadPacket_C2S_VERSION_INFO
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_C2S_VERSION_INFO"; }
    ReadPacket_C2S_VERSION_INFO();
    ~ReadPacket_C2S_VERSION_INFO();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       major;  // +0x0010
    uint32_t                       minor;  // +0x0014
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_C2S_WEB_LOGOUT   sizeof=32 (0x20)   id 0x4007
// [mirror]    inverse of WritePacket_C2S_WEB_LOGOUT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  _seq:u2  gameServerId:u8  gameUserId:u8
class ReadPacket_C2S_WEB_LOGOUT
{
public:
    static const uint16_t PACKET_ID = 0x4007;
    static const char* GetName() { return "ReadPacket_C2S_WEB_LOGOUT"; }
    ReadPacket_C2S_WEB_LOGOUT();
    ~ReadPacket_C2S_WEB_LOGOUT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
};

// ============================================================================================================
// Game server -> agent  (G2A)
// ============================================================================================================

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_G2A_AUTHENTICATE_GUILD_RESULT   sizeof=40 (0x28)
// [checked]  original Read() at rva 0x02650 is linked; header widths match
// wire: _length:u2  _type:u2  channelName:str16  gameServerId:u8  gameUserId:u8  cause:u4  result:u4
class ReadPacket_G2A_AUTHENTICATE_GUILD_RESULT
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_G2A_AUTHENTICATE_GUILD_RESULT"; }
    ReadPacket_G2A_AUTHENTICATE_GUILD_RESULT();
    ~ReadPacket_G2A_AUTHENTICATE_GUILD_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    wchar_t*                       channelName;  // +0x0008
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       cause;  // +0x0020
    uint32_t                       result;  // +0x0024
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_G2A_AUTHENTICATE_USER_RESULT   sizeof=72 (0x48)
// [checked]  original Read() at rva 0x020F0 is linked; header widths match
// wire: _length:u2  _type:u2  characterName:str16  gameServerId:u8  gameUserId:u8  dbCharacterId:u8  externalAccountId:u8  cause:u4  result:u4  available:u4  race:u4  reserved1:u4  reserved2:u4
class ReadPacket_G2A_AUTHENTICATE_USER_RESULT
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_G2A_AUTHENTICATE_USER_RESULT"; }
    ReadPacket_G2A_AUTHENTICATE_USER_RESULT();
    ~ReadPacket_G2A_AUTHENTICATE_USER_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    wchar_t*                       characterName;  // +0x0008
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint64_t                       dbCharacterId;  // +0x0020
    uint64_t                       externalAccountId;  // +0x0028
    uint32_t                       cause;  // +0x0030
    uint32_t                       result;  // +0x0034
    uint32_t                       available;  // +0x0038
    uint32_t                       race;  // +0x003c
    uint32_t                       reserved1;  // +0x0040
    uint32_t                       reserved2;  // +0x0044
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_G2A_CHATTING_AVAILABLE   sizeof=24 (0x18)
// [checked]  original Read() at rva 0x029F0 is linked; header widths match
// wire: _length:u2  _type:u2  characterName:str16  available:u4
class ReadPacket_G2A_CHATTING_AVAILABLE
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_G2A_CHATTING_AVAILABLE"; }
    ReadPacket_G2A_CHATTING_AVAILABLE();
    ~ReadPacket_G2A_CHATTING_AVAILABLE();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    wchar_t*                       characterName;  // +0x0008
    uint32_t                       available;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_G2A_GAME_SERVER_ID   sizeof=16 (0x10)
// [checked]  original Read() at rva 0x01FD0 is linked; header widths match
// wire: _length:u2  _type:u2  gameID:u4  gameServerID:u4
class ReadPacket_G2A_GAME_SERVER_ID
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_G2A_GAME_SERVER_ID"; }
    ReadPacket_G2A_GAME_SERVER_ID();
    ~ReadPacket_G2A_GAME_SERVER_ID();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       gameID;  // +0x0008
    uint32_t                       gameServerID;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_G2A_KEEP_ALIVE   sizeof=8 (0x8)
// [mirror]    inverse of WritePacket_G2A_KEEP_ALIVE;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2
class ReadPacket_G2A_KEEP_ALIVE
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_G2A_KEEP_ALIVE"; }
    ReadPacket_G2A_KEEP_ALIVE();
    ~ReadPacket_G2A_KEEP_ALIVE();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_G2A_LOGOUT_NOTIFY   sizeof=16 (0x10)
// [checked]  original Read() at rva 0x02890 is linked; header widths match
// wire: _length:u2  _type:u2  characterName:str16
class ReadPacket_G2A_LOGOUT_NOTIFY
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_G2A_LOGOUT_NOTIFY"; }
    ReadPacket_G2A_LOGOUT_NOTIFY();
    ~ReadPacket_G2A_LOGOUT_NOTIFY();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    wchar_t*                       characterName;  // +0x0008
};

// ============================================================================================================
// Management server -> agent  (M2A)
// ============================================================================================================

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_M2A_GET_RUN_TIME_INFO   sizeof=12 (0xc)
// [checked]  original Read() at rva 0x4F1B0 is linked; header widths match
// wire: _length:u2  _type:u2  msgIndex:u2
class ReadPacket_M2A_GET_RUN_TIME_INFO
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "ReadPacket_M2A_GET_RUN_TIME_INFO"; }
    ReadPacket_M2A_GET_RUN_TIME_INFO();
    ~ReadPacket_M2A_GET_RUN_TIME_INFO();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint16_t                       msgIndex;  // +0x0008
};

// ============================================================================================================
// Mirror classes: client -> server packets seen from the sending side
// ============================================================================================================

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_ACTIVATE_VOICECHAT   sizeof=32 (0x20)   id 0x4901
// [mirror]    inverse of ReadPacket_C2S_ACTIVATE_VOICECHAT;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  channelId:u4  transportType:u1  maxSpeaker:u4  muteType:u1
class WritePacket_C2S_ACTIVATE_VOICECHAT
{
public:
    static const uint16_t PACKET_ID = 0x4901;
    static const char* GetName() { return "WritePacket_C2S_ACTIVATE_VOICECHAT"; }
    WritePacket_C2S_ACTIVATE_VOICECHAT();
    ~WritePacket_C2S_ACTIVATE_VOICECHAT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       channelId;  // +0x0010
    uint8_t                        transportType;  // +0x0014
    uint32_t                       maxSpeaker;  // +0x0018
    uint8_t                        muteType;  // +0x001c
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_BAN_FROM_CHANNEL   sizeof=48 (0x30)   id 0x401B
// [mirror]    inverse of ReadPacket_C2S_BAN_FROM_CHANNEL;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelId:u4  bannedGameUserId:u8
class WritePacket_C2S_BAN_FROM_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x401B;
    static const char* GetName() { return "WritePacket_C2S_BAN_FROM_CHANNEL"; }
    WritePacket_C2S_BAN_FROM_CHANNEL();
    ~WritePacket_C2S_BAN_FROM_CHANNEL();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       channelId;  // +0x0020
    uint64_t                       bannedGameUserId;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_BLOCK_USER_BY_GM   sizeof=64 (0x40)
// [mirror]    inverse of ReadPacket_C2S_BLOCK_USER_BY_GM;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4  gameServerId:u8  gameUserId:u8  channelName:str16  blockingTime:u4
class WritePacket_C2S_BLOCK_USER_BY_GM
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_C2S_BLOCK_USER_BY_GM"; }
    WritePacket_C2S_BLOCK_USER_BY_GM();
    ~WritePacket_C2S_BLOCK_USER_BY_GM();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
    uint64_t                       gameServerId;  // +0x0018
    uint64_t                       gameUserId;  // +0x0020
    _P_String                      channelName;  // +0x0028
    uint32_t                       blockingTime;  // +0x0038
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_CHANGE_CHANNEL_OPERATOR   sizeof=48 (0x30)   id 0x4024
// [mirror]    inverse of ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelId:u4  newOpGameUserId:u8
class WritePacket_C2S_CHANGE_CHANNEL_OPERATOR
{
public:
    static const uint16_t PACKET_ID = 0x4024;
    static const char* GetName() { return "WritePacket_C2S_CHANGE_CHANNEL_OPERATOR"; }
    WritePacket_C2S_CHANGE_CHANNEL_OPERATOR();
    ~WritePacket_C2S_CHANGE_CHANNEL_OPERATOR();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       channelId;  // +0x0020
    uint64_t                       newOpGameUserId;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM   sizeof=56 (0x38)
// [mirror]    inverse of ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4  channelName:str16  newOpGameServerId:u8  newOpGameUserId:u8
class WritePacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM"; }
    WritePacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM();
    ~WritePacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
    _P_String                      channelName;  // +0x0018
    uint64_t                       newOpGameServerId;  // +0x0028
    uint64_t                       newOpGameUserId;  // +0x0030
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_CHANGE_CHANNEL_PROPERTY   sizeof=64 (0x40)   id 0x4027
// [mirror]    inverse of ReadPacket_C2S_CHANGE_CHANNEL_PROPERTY;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelId:u4  isPublic:u1  password:str16  maxMember:u2  propertyFlag:u1
class WritePacket_C2S_CHANGE_CHANNEL_PROPERTY
{
public:
    static const uint16_t PACKET_ID = 0x4027;
    static const char* GetName() { return "WritePacket_C2S_CHANGE_CHANNEL_PROPERTY"; }
    WritePacket_C2S_CHANGE_CHANNEL_PROPERTY();
    ~WritePacket_C2S_CHANGE_CHANNEL_PROPERTY();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       channelId;  // +0x0020
    uint8_t                        isPublic;  // +0x0024
    _P_String                      password;  // +0x0028
    uint16_t                       maxMember;  // +0x0038
    uint8_t                        propertyFlag;  // +0x003a
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_CHANGE_VOICECHAT_PROPERTY   sizeof=28 (0x1c)   id 0x4919
// [mirror]    inverse of ReadPacket_C2S_CHANGE_VOICECHAT_PROPERTY;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  channelId:u4  maxSpeaker:u4  muteType:u1  propertyFlag:u1
class WritePacket_C2S_CHANGE_VOICECHAT_PROPERTY
{
public:
    static const uint16_t PACKET_ID = 0x4919;
    static const char* GetName() { return "WritePacket_C2S_CHANGE_VOICECHAT_PROPERTY"; }
    WritePacket_C2S_CHANGE_VOICECHAT_PROPERTY();
    ~WritePacket_C2S_CHANGE_VOICECHAT_PROPERTY();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       channelId;  // +0x0010
    uint32_t                       maxSpeaker;  // +0x0014
    uint8_t                        muteType;  // +0x0018
    uint8_t                        propertyFlag;  // +0x0019
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_CHANNEL_CHATTING   sizeof=56 (0x38)   id 0x0018
// [mirror]    inverse of ReadPacket_C2S_CHANNEL_CHATTING;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  gameServerId:u8  gameUserId:u8  channelId:u4  messageType:u1  text:str16
class WritePacket_C2S_CHANNEL_CHATTING
{
public:
    static const uint16_t PACKET_ID = 0x0018;
    static const char* GetName() { return "WritePacket_C2S_CHANNEL_CHATTING"; }
    WritePacket_C2S_CHANNEL_CHATTING();
    ~WritePacket_C2S_CHANNEL_CHATTING();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       channelId;  // +0x0020
    uint8_t                        messageType;  // +0x0024
    _P_String                      text;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_CHANNEL_CHATTING_BY_GM   sizeof=64 (0x40)
// [mirror]    inverse of ReadPacket_C2S_CHANNEL_CHATTING_BY_GM;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  gmUid:u4  gameServerId:u8  gameUserId:u8  channelName:str16  text:str16
class WritePacket_C2S_CHANNEL_CHATTING_BY_GM
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_C2S_CHANNEL_CHATTING_BY_GM"; }
    WritePacket_C2S_CHANNEL_CHATTING_BY_GM();
    ~WritePacket_C2S_CHANNEL_CHATTING_BY_GM();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    _P_String                      channelName;  // +0x0020
    _P_String                      text;  // +0x0030
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_CHANNEL_CHATTING_EX   sizeof=88 (0x58)   id 0x002F
// [mirror]    inverse of ReadPacket_C2S_CHANNEL_CHATTING_EX;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  gameServerId:u8  gameUserId:u8  channelId:u4  messageType:u1  actorZoneId:u8  actorZoneUid:u8  actorLocationXYZ:str16  text:str16
class WritePacket_C2S_CHANNEL_CHATTING_EX
{
public:
    static const uint16_t PACKET_ID = 0x002F;
    static const char* GetName() { return "WritePacket_C2S_CHANNEL_CHATTING_EX"; }
    WritePacket_C2S_CHANNEL_CHATTING_EX();
    ~WritePacket_C2S_CHANNEL_CHATTING_EX();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       channelId;  // +0x0020
    uint8_t                        messageType;  // +0x0024
    uint64_t                       actorZoneId;  // +0x0028
    uint64_t                       actorZoneUid;  // +0x0030
    _P_String                      actorLocationXYZ;  // +0x0038
    _P_String                      text;  // +0x0048
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_CREATE_AND_JOIN_CHANNEL   sizeof=80 (0x50)   id 0x4032
// [mirror]    inverse of ReadPacket_C2S_CREATE_AND_JOIN_CHANNEL;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelName:str16  isPublic:u1  isVoice:u1  isGuild:u1  race:u4  password:str16  maxMember:u2
class WritePacket_C2S_CREATE_AND_JOIN_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x4032;
    static const char* GetName() { return "WritePacket_C2S_CREATE_AND_JOIN_CHANNEL"; }
    WritePacket_C2S_CREATE_AND_JOIN_CHANNEL();
    ~WritePacket_C2S_CREATE_AND_JOIN_CHANNEL();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    _P_String                      channelName;  // +0x0020
    uint8_t                        isPublic;  // +0x0030
    uint8_t                        isVoice;  // +0x0031
    uint8_t                        isGuild;  // +0x0032
    uint32_t                       race;  // +0x0034
    _P_String                      password;  // +0x0038
    uint16_t                       maxMember;  // +0x0048
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_CREATE_CHANNEL   sizeof=80 (0x50)   id 0x400B
// [mirror]    inverse of ReadPacket_C2S_CREATE_CHANNEL;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelName:str16  isPublic:u1  isVoice:u1  isGuild:u1  race:u4  password:str16  maxMember:u2
class WritePacket_C2S_CREATE_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x400B;
    static const char* GetName() { return "WritePacket_C2S_CREATE_CHANNEL"; }
    WritePacket_C2S_CREATE_CHANNEL();
    ~WritePacket_C2S_CREATE_CHANNEL();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    _P_String                      channelName;  // +0x0020
    uint8_t                        isPublic;  // +0x0030
    uint8_t                        isVoice;  // +0x0031
    uint8_t                        isGuild;  // +0x0032
    uint32_t                       race;  // +0x0034
    _P_String                      password;  // +0x0038
    uint16_t                       maxMember;  // +0x0048
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_DEACTIVATE_VOICECHAT   sizeof=20 (0x14)   id 0x4904
// [mirror]    inverse of ReadPacket_C2S_DEACTIVATE_VOICECHAT;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  channelId:u4
class WritePacket_C2S_DEACTIVATE_VOICECHAT
{
public:
    static const uint16_t PACKET_ID = 0x4904;
    static const char* GetName() { return "WritePacket_C2S_DEACTIVATE_VOICECHAT"; }
    WritePacket_C2S_DEACTIVATE_VOICECHAT();
    ~WritePacket_C2S_DEACTIVATE_VOICECHAT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       channelId;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_DESTROY_CHANNEL   sizeof=40 (0x28)
// [mirror]    inverse of ReadPacket_C2S_DESTROY_CHANNEL;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4  channelName:str16
class WritePacket_C2S_DESTROY_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_C2S_DESTROY_CHANNEL"; }
    WritePacket_C2S_DESTROY_CHANNEL();
    ~WritePacket_C2S_DESTROY_CHANNEL();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
    _P_String                      channelName;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_GET_CHANNEL_BANNED_MEMBER   sizeof=40 (0x28)   id 0x4016
// [mirror]    inverse of ReadPacket_C2S_GET_CHANNEL_BANNED_MEMBER;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelId:u4
class WritePacket_C2S_GET_CHANNEL_BANNED_MEMBER
{
public:
    static const uint16_t PACKET_ID = 0x4016;
    static const char* GetName() { return "WritePacket_C2S_GET_CHANNEL_BANNED_MEMBER"; }
    WritePacket_C2S_GET_CHANNEL_BANNED_MEMBER();
    ~WritePacket_C2S_GET_CHANNEL_BANNED_MEMBER();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       channelId;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_GET_CHANNEL_MEMBER   sizeof=40 (0x28)   id 0x4014
// [mirror]    inverse of ReadPacket_C2S_GET_CHANNEL_MEMBER;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelId:u4
class WritePacket_C2S_GET_CHANNEL_MEMBER
{
public:
    static const uint16_t PACKET_ID = 0x4014;
    static const char* GetName() { return "WritePacket_C2S_GET_CHANNEL_MEMBER"; }
    WritePacket_C2S_GET_CHANNEL_MEMBER();
    ~WritePacket_C2S_GET_CHANNEL_MEMBER();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       channelId;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_GET_CHATID   sizeof=32 (0x20)
// [mirror]    inverse of ReadPacket_C2S_GET_CHATID;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  chatName:str16
class WritePacket_C2S_GET_CHATID
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_C2S_GET_CHATID"; }
    WritePacket_C2S_GET_CHATID();
    ~WritePacket_C2S_GET_CHATID();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    _P_String                      chatName;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_GET_CHAT_ID_FROM_GLOBAL   sizeof=48 (0x30)   id 0x4003
// [mirror]    inverse of ReadPacket_C2S_GET_CHAT_ID_FROM_GLOBAL;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerID:u8  gameUserID:u8  chatName:str16
class WritePacket_C2S_GET_CHAT_ID_FROM_GLOBAL
{
public:
    static const uint16_t PACKET_ID = 0x4003;
    static const char* GetName() { return "WritePacket_C2S_GET_CHAT_ID_FROM_GLOBAL"; }
    WritePacket_C2S_GET_CHAT_ID_FROM_GLOBAL();
    ~WritePacket_C2S_GET_CHAT_ID_FROM_GLOBAL();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerID;  // +0x0010
    uint64_t                       gameUserID;  // +0x0018
    _P_String                      chatName;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_GET_CHAT_SERVER_ADDR   sizeof=32 (0x20)   id 0x402D
// [mirror]    inverse of ReadPacket_C2S_GET_CHAT_SERVER_ADDR;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameID:u4  gameServerID:u8
class WritePacket_C2S_GET_CHAT_SERVER_ADDR
{
public:
    static const uint16_t PACKET_ID = 0x402D;
    static const char* GetName() { return "WritePacket_C2S_GET_CHAT_SERVER_ADDR"; }
    WritePacket_C2S_GET_CHAT_SERVER_ADDR();
    ~WritePacket_C2S_GET_CHAT_SERVER_ADDR();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gameID;  // +0x0010
    uint64_t                       gameServerID;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_GET_SIGNATURE_KEY_RANGE   sizeof=20 (0x14)
// [mirror]    inverse of ReadPacket_C2S_GET_SIGNATURE_KEY_RANGE;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4
class WritePacket_C2S_GET_SIGNATURE_KEY_RANGE
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_C2S_GET_SIGNATURE_KEY_RANGE"; }
    WritePacket_C2S_GET_SIGNATURE_KEY_RANGE();
    ~WritePacket_C2S_GET_SIGNATURE_KEY_RANGE();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_GET_USER_GAME_INFO   sizeof=24 (0x18)   id 0x402A
// [mirror]    inverse of ReadPacket_C2S_GET_USER_GAME_INFO;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameUserId:u8
class WritePacket_C2S_GET_USER_GAME_INFO
{
public:
    static const uint16_t PACKET_ID = 0x402A;
    static const char* GetName() { return "WritePacket_C2S_GET_USER_GAME_INFO"; }
    WritePacket_C2S_GET_USER_GAME_INFO();
    ~WritePacket_C2S_GET_USER_GAME_INFO();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameUserId;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_GM_LOGIN   sizeof=12 (0xc)
// [mirror]    inverse of ReadPacket_C2S_GM_LOGIN;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2
class WritePacket_C2S_GM_LOGIN
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_C2S_GM_LOGIN"; }
    WritePacket_C2S_GM_LOGIN();
    ~WritePacket_C2S_GM_LOGIN();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_JOIN_CHANNEL   sizeof=64 (0x40)   id 0x400D
// [mirror]    inverse of ReadPacket_C2S_JOIN_CHANNEL;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelName:str16  password:str16
class WritePacket_C2S_JOIN_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x400D;
    static const char* GetName() { return "WritePacket_C2S_JOIN_CHANNEL"; }
    WritePacket_C2S_JOIN_CHANNEL();
    ~WritePacket_C2S_JOIN_CHANNEL();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    _P_String                      channelName;  // +0x0020
    _P_String                      password;  // +0x0030
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_JOIN_OPEN_CHANNEL   sizeof=56 (0x38)   id 0x4010
// [mirror]    inverse of ReadPacket_C2S_JOIN_OPEN_CHANNEL;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelName:str16  race:u4
class WritePacket_C2S_JOIN_OPEN_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x4010;
    static const char* GetName() { return "WritePacket_C2S_JOIN_OPEN_CHANNEL"; }
    WritePacket_C2S_JOIN_OPEN_CHANNEL();
    ~WritePacket_C2S_JOIN_OPEN_CHANNEL();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    _P_String                      channelName;  // +0x0020
    uint32_t                       race;  // +0x0030
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_KEEP_ALIVE   sizeof=32 (0x20)
// [mirror]    inverse of ReadPacket_C2S_KEEP_ALIVE;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  gameServerId:u8  gameUserId:u8
class WritePacket_C2S_KEEP_ALIVE
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_C2S_KEEP_ALIVE"; }
    WritePacket_C2S_KEEP_ALIVE();
    ~WritePacket_C2S_KEEP_ALIVE();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_LEAVE_CHANNEL   sizeof=40 (0x28)   id 0x0012
// [mirror]    inverse of ReadPacket_C2S_LEAVE_CHANNEL;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  gameServerId:u8  gameUserId:u8  channelId:u4
class WritePacket_C2S_LEAVE_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x0012;
    static const char* GetName() { return "WritePacket_C2S_LEAVE_CHANNEL"; }
    WritePacket_C2S_LEAVE_CHANNEL();
    ~WritePacket_C2S_LEAVE_CHANNEL();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       channelId;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_LOGIN_STATES_BY_CHATID   sizeof=40 (0x28)
// [mirror]    inverse of ReadPacket_C2S_LOGIN_STATES_BY_CHATID;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4  gameServerId:u8  gameUserId:u8
class WritePacket_C2S_LOGIN_STATES_BY_CHATID
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_C2S_LOGIN_STATES_BY_CHATID"; }
    WritePacket_C2S_LOGIN_STATES_BY_CHATID();
    ~WritePacket_C2S_LOGIN_STATES_BY_CHATID();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
    uint64_t                       gameServerId;  // +0x0018
    uint64_t                       gameUserId;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_LOGIN_STATES_BY_CHATNAME   sizeof=40 (0x28)
// [mirror]    inverse of ReadPacket_C2S_LOGIN_STATES_BY_CHATNAME;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4  chatName:str16
class WritePacket_C2S_LOGIN_STATES_BY_CHATNAME
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_C2S_LOGIN_STATES_BY_CHATNAME"; }
    WritePacket_C2S_LOGIN_STATES_BY_CHATNAME();
    ~WritePacket_C2S_LOGIN_STATES_BY_CHATNAME();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
    _P_String                      chatName;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_MUTE_USER   sizeof=32 (0x20)   id 0x4913
// [mirror]    inverse of ReadPacket_C2S_MUTE_USER;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  channelId:u4  gameUserId:u8
class WritePacket_C2S_MUTE_USER
{
public:
    static const uint16_t PACKET_ID = 0x4913;
    static const char* GetName() { return "WritePacket_C2S_MUTE_USER"; }
    WritePacket_C2S_MUTE_USER();
    ~WritePacket_C2S_MUTE_USER();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       channelId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_NP_LOGIN   sizeof=128 (0x80)   id 0x4006
// [mirror]    inverse of ReadPacket_C2S_NP_LOGIN;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameName:str16  gameID:u4  gameServerID:u8  gameUserID:u8  chatName:str16  playncName:str16  clientType:u2  authnToken:str8  clientIp:str8
class WritePacket_C2S_NP_LOGIN
{
public:
    static const uint16_t PACKET_ID = 0x4006;
    static const char* GetName() { return "WritePacket_C2S_NP_LOGIN"; }
    WritePacket_C2S_NP_LOGIN();
    ~WritePacket_C2S_NP_LOGIN();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    _P_String                      gameName;  // +0x0010
    uint32_t                       gameID;  // +0x0020
    uint64_t                       gameServerID;  // +0x0028
    uint64_t                       gameUserID;  // +0x0030
    _P_String                      chatName;  // +0x0038
    _P_String                      playncName;  // +0x0048
    uint16_t                       clientType;  // +0x0058
    _P_StringA                     authnToken;  // +0x0060
    _P_StringA                     clientIp;  // +0x0070
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_READY_CHATID   sizeof=32 (0x20)
// [mirror]    inverse of ReadPacket_C2S_READY_CHATID;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8
class WritePacket_C2S_READY_CHATID
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_C2S_READY_CHATID"; }
    WritePacket_C2S_READY_CHATID();
    ~WritePacket_C2S_READY_CHATID();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_REQUEST_KICK   sizeof=40 (0x28)
// [mirror]    inverse of ReadPacket_C2S_REQUEST_KICK;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4  gameServerId:u8  gameUserId:u8
class WritePacket_C2S_REQUEST_KICK
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_C2S_REQUEST_KICK"; }
    WritePacket_C2S_REQUEST_KICK();
    ~WritePacket_C2S_REQUEST_KICK();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
    uint64_t                       gameServerId;  // +0x0018
    uint64_t                       gameUserId;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_SEARCH_CHANNEL   sizeof=56 (0x38)   id 0x4022
// [mirror]    inverse of ReadPacket_C2S_SEARCH_CHANNEL;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  pattern:str16  skipCount:u2  searchCount:u2
class WritePacket_C2S_SEARCH_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x4022;
    static const char* GetName() { return "WritePacket_C2S_SEARCH_CHANNEL"; }
    WritePacket_C2S_SEARCH_CHANNEL();
    ~WritePacket_C2S_SEARCH_CHANNEL();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    _P_String                      pattern;  // +0x0020
    uint16_t                       skipCount;  // +0x0030
    uint16_t                       searchCount;  // +0x0032
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_SEARCH_CHANNEL_BY_GM   sizeof=48 (0x30)
// [mirror]    inverse of ReadPacket_C2S_SEARCH_CHANNEL_BY_GM;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4  pattern:str16  skipCount:u2  searchCount:u2
class WritePacket_C2S_SEARCH_CHANNEL_BY_GM
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_C2S_SEARCH_CHANNEL_BY_GM"; }
    WritePacket_C2S_SEARCH_CHANNEL_BY_GM();
    ~WritePacket_C2S_SEARCH_CHANNEL_BY_GM();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
    _P_String                      pattern;  // +0x0018
    uint16_t                       skipCount;  // +0x0028
    uint16_t                       searchCount;  // +0x002a
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_SEARCH_JOINNED_CHANNEL   sizeof=40 (0x28)
// [mirror]    inverse of ReadPacket_C2S_SEARCH_JOINNED_CHANNEL;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4  gameServerId:u8  gameUserId:u8
class WritePacket_C2S_SEARCH_JOINNED_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_C2S_SEARCH_JOINNED_CHANNEL"; }
    WritePacket_C2S_SEARCH_JOINNED_CHANNEL();
    ~WritePacket_C2S_SEARCH_JOINNED_CHANNEL();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
    uint64_t                       gameServerId;  // +0x0018
    uint64_t                       gameUserId;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_SET_OPEN_CHANNEL_BROADCAST   sizeof=24 (0x18)
// [mirror]    inverse of ReadPacket_C2S_SET_OPEN_CHANNEL_BROADCAST;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gmUid:u4  broadcast:u1
class WritePacket_C2S_SET_OPEN_CHANNEL_BROADCAST
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_C2S_SET_OPEN_CHANNEL_BROADCAST"; }
    WritePacket_C2S_SET_OPEN_CHANNEL_BROADCAST();
    ~WritePacket_C2S_SET_OPEN_CHANNEL_BROADCAST();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       gmUid;  // +0x0010
    uint8_t                        broadcast;  // +0x0014
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_SET_USER_GAME_INFO   sizeof=48 (0x30)   id 0x002C
// [mirror]    inverse of ReadPacket_C2S_SET_USER_GAME_INFO;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  chClass:u4  chGender:u1  chLevel:u4  chGuild:u4  chIsGMaster:u1  chGDD:bin
class WritePacket_C2S_SET_USER_GAME_INFO
{
public:
    static const uint16_t PACKET_ID = 0x002C;
    static const char* GetName() { return "WritePacket_C2S_SET_USER_GAME_INFO"; }
    WritePacket_C2S_SET_USER_GAME_INFO();
    ~WritePacket_C2S_SET_USER_GAME_INFO();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       chClass;  // +0x000c
    uint8_t                        chGender;  // +0x0010
    uint32_t                       chLevel;  // +0x0014
    uint32_t                       chGuild;  // +0x0018
    uint8_t                        chIsGMaster;  // +0x001c
    _P_Binary                      chGDD;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_SIGNATURE_LOGIN   sizeof=112 (0x70)   id 0x4005
// [mirror]    inverse of ReadPacket_C2S_SIGNATURE_LOGIN;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameName:str16  gameID:u4  gameServerID:u8  gameUserID:u8  macAddress:u8  chatName:str16  playncName:str16  encryptedData:bin
class WritePacket_C2S_SIGNATURE_LOGIN
{
public:
    static const uint16_t PACKET_ID = 0x4005;
    static const char* GetName() { return "WritePacket_C2S_SIGNATURE_LOGIN"; }
    WritePacket_C2S_SIGNATURE_LOGIN();
    ~WritePacket_C2S_SIGNATURE_LOGIN();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    _P_String                      gameName;  // +0x0010
    uint32_t                       gameID;  // +0x0020
    uint64_t                       gameServerID;  // +0x0028
    uint64_t                       gameUserID;  // +0x0030
    uint64_t                       macAddress;  // +0x0038
    _P_String                      chatName;  // +0x0040
    _P_String                      playncName;  // +0x0050
    _P_Binary                      encryptedData;  // +0x0060
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_SPAMMER_REGIST   sizeof=80 (0x50)   id 0x4034
// [mirror]    inverse of ReadPacket_C2S_SPAMMER_REGIST;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  spammerChatName:str16  reason:str16  message:str16
class WritePacket_C2S_SPAMMER_REGIST
{
public:
    static const uint16_t PACKET_ID = 0x4034;
    static const char* GetName() { return "WritePacket_C2S_SPAMMER_REGIST"; }
    WritePacket_C2S_SPAMMER_REGIST();
    ~WritePacket_C2S_SPAMMER_REGIST();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    _P_String                      spammerChatName;  // +0x0020
    _P_String                      reason;  // +0x0030
    _P_String                      message;  // +0x0040
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_START_VOICECHAT   sizeof=20 (0x14)   id 0x4907
// [mirror]    inverse of ReadPacket_C2S_START_VOICECHAT;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  channelId:u4
class WritePacket_C2S_START_VOICECHAT
{
public:
    static const uint16_t PACKET_ID = 0x4907;
    static const char* GetName() { return "WritePacket_C2S_START_VOICECHAT"; }
    WritePacket_C2S_START_VOICECHAT();
    ~WritePacket_C2S_START_VOICECHAT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       channelId;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_STOP_VOICECHAT   sizeof=20 (0x14)   id 0x4910
// [mirror]    inverse of ReadPacket_C2S_STOP_VOICECHAT;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  channelId:u4
class WritePacket_C2S_STOP_VOICECHAT
{
public:
    static const uint16_t PACKET_ID = 0x4910;
    static const char* GetName() { return "WritePacket_C2S_STOP_VOICECHAT"; }
    WritePacket_C2S_STOP_VOICECHAT();
    ~WritePacket_C2S_STOP_VOICECHAT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       channelId;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_UNBAN_FROM_CHANNEL   sizeof=48 (0x30)   id 0x4020
// [mirror]    inverse of ReadPacket_C2S_UNBAN_FROM_CHANNEL;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  channelId:u4  unbannedGameUserId:u8
class WritePacket_C2S_UNBAN_FROM_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x4020;
    static const char* GetName() { return "WritePacket_C2S_UNBAN_FROM_CHANNEL"; }
    WritePacket_C2S_UNBAN_FROM_CHANNEL();
    ~WritePacket_C2S_UNBAN_FROM_CHANNEL();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint32_t                       channelId;  // +0x0020
    uint64_t                       unbannedGameUserId;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_UNMUTE_USER   sizeof=32 (0x20)   id 0x4916
// [mirror]    inverse of ReadPacket_C2S_UNMUTE_USER;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  channelId:u4  gameUserId:u8
class WritePacket_C2S_UNMUTE_USER
{
public:
    static const uint16_t PACKET_ID = 0x4916;
    static const char* GetName() { return "WritePacket_C2S_UNMUTE_USER"; }
    WritePacket_C2S_UNMUTE_USER();
    ~WritePacket_C2S_UNMUTE_USER();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       channelId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_VERSION_INFO   sizeof=24 (0x18)
// [mirror]    inverse of ReadPacket_C2S_VERSION_INFO;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  msgIndex:u4  major:u4  minor:u4
class WritePacket_C2S_VERSION_INFO
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_C2S_VERSION_INFO"; }
    WritePacket_C2S_VERSION_INFO();
    ~WritePacket_C2S_VERSION_INFO();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint32_t                       msgIndex;  // +0x000c
    uint32_t                       major;  // +0x0010
    uint32_t                       minor;  // +0x0014
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_C2S_WEB_LOGOUT   sizeof=32 (0x20)   id 0x4007
// [mirror]    inverse of ReadPacket_C2S_WEB_LOGOUT;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  _seq:u2  gameServerId:u8  gameUserId:u8
class WritePacket_C2S_WEB_LOGOUT
{
public:
    static const uint16_t PACKET_ID = 0x4007;
    static const char* GetName() { return "WritePacket_C2S_WEB_LOGOUT"; }
    WritePacket_C2S_WEB_LOGOUT();
    ~WritePacket_C2S_WEB_LOGOUT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    int32_t                        _seq;  // +0x0008
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
};

// ============================================================================================================
// Mirror classes: game server -> agent packets seen from the sending side
// ============================================================================================================

// ----------------------------------------------------------------------------------------------------------
// WritePacket_G2A_AUTHENTICATE_GUILD_RESULT   sizeof=48 (0x30)
// [mirror]    inverse of ReadPacket_G2A_AUTHENTICATE_GUILD_RESULT;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  channelName:str16  gameServerId:u8  gameUserId:u8  cause:u4  result:u4
class WritePacket_G2A_AUTHENTICATE_GUILD_RESULT
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_G2A_AUTHENTICATE_GUILD_RESULT"; }
    WritePacket_G2A_AUTHENTICATE_GUILD_RESULT();
    ~WritePacket_G2A_AUTHENTICATE_GUILD_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    _P_String                      channelName;  // +0x0008
    uint64_t                       gameServerId;  // +0x0018
    uint64_t                       gameUserId;  // +0x0020
    uint32_t                       cause;  // +0x0028
    uint32_t                       result;  // +0x002c
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_G2A_AUTHENTICATE_USER_RESULT   sizeof=80 (0x50)
// [mirror]    inverse of ReadPacket_G2A_AUTHENTICATE_USER_RESULT;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  characterName:str16  gameServerId:u8  gameUserId:u8  dbCharacterId:u8  externalAccountId:u8  cause:u4  result:u4  available:u4  race:u4  reserved1:u4  reserved2:u4
class WritePacket_G2A_AUTHENTICATE_USER_RESULT
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_G2A_AUTHENTICATE_USER_RESULT"; }
    WritePacket_G2A_AUTHENTICATE_USER_RESULT();
    ~WritePacket_G2A_AUTHENTICATE_USER_RESULT();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    _P_String                      characterName;  // +0x0008
    uint64_t                       gameServerId;  // +0x0018
    uint64_t                       gameUserId;  // +0x0020
    uint64_t                       dbCharacterId;  // +0x0028
    uint64_t                       externalAccountId;  // +0x0030
    uint32_t                       cause;  // +0x0038
    uint32_t                       result;  // +0x003c
    uint32_t                       available;  // +0x0040
    uint32_t                       race;  // +0x0044
    uint32_t                       reserved1;  // +0x0048
    uint32_t                       reserved2;  // +0x004c
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_G2A_CHATTING_AVAILABLE   sizeof=32 (0x20)
// [mirror]    inverse of ReadPacket_G2A_CHATTING_AVAILABLE;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  characterName:str16  available:u4
class WritePacket_G2A_CHATTING_AVAILABLE
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_G2A_CHATTING_AVAILABLE"; }
    WritePacket_G2A_CHATTING_AVAILABLE();
    ~WritePacket_G2A_CHATTING_AVAILABLE();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    _P_String                      characterName;  // +0x0008
    uint32_t                       available;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_G2A_GAME_SERVER_ID   sizeof=16 (0x10)
// [mirror]    inverse of ReadPacket_G2A_GAME_SERVER_ID;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  gameID:u4  gameServerID:u4
class WritePacket_G2A_GAME_SERVER_ID
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_G2A_GAME_SERVER_ID"; }
    WritePacket_G2A_GAME_SERVER_ID();
    ~WritePacket_G2A_GAME_SERVER_ID();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       gameID;  // +0x0008
    uint32_t                       gameServerID;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_G2A_KEEP_ALIVE   sizeof=8 (0x8)
// [mirror]    inverse of ReadPacket_G2A_KEEP_ALIVE;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2
class WritePacket_G2A_KEEP_ALIVE
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_G2A_KEEP_ALIVE"; }
    WritePacket_G2A_KEEP_ALIVE();
    ~WritePacket_G2A_KEEP_ALIVE();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
};

// ----------------------------------------------------------------------------------------------------------
// WritePacket_G2A_LOGOUT_NOTIFY   sizeof=24 (0x18)
// [mirror]    inverse of ReadPacket_G2A_LOGOUT_NOTIFY;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  characterName:str16
class WritePacket_G2A_LOGOUT_NOTIFY
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_G2A_LOGOUT_NOTIFY"; }
    WritePacket_G2A_LOGOUT_NOTIFY();
    ~WritePacket_G2A_LOGOUT_NOTIFY();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    _P_String                      characterName;  // +0x0008
};

// ============================================================================================================
// Mirror classes: management -> agent packets seen from the sending side
// ============================================================================================================

// ----------------------------------------------------------------------------------------------------------
// WritePacket_M2A_GET_RUN_TIME_INFO   sizeof=12 (0xc)
// [mirror]    inverse of ReadPacket_M2A_GET_RUN_TIME_INFO;  the original binary links no Write() for this class
// wire: _length:u2  _type:u2  msgIndex:u2
class WritePacket_M2A_GET_RUN_TIME_INFO
{
public:
    static const uint16_t PACKET_ID = 0;
    static const char* GetName() { return "WritePacket_M2A_GET_RUN_TIME_INFO"; }
    WritePacket_M2A_GET_RUN_TIME_INFO();
    ~WritePacket_M2A_GET_RUN_TIME_INFO();
    int GetLength();
    bool Write(unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint16_t                       msgIndex;  // +0x0008
};

// ============================================================================================================
// Mirror classes: server -> client packets seen from the receiving side
// ============================================================================================================

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_ACTIVATE_VOICECHAT_RESULT   sizeof=32 (0x20)   id 0x4902
// [mirror]    inverse of WritePacket_S2C_ACTIVATE_VOICECHAT_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  channelId:u4  result:u4  transportType:u1  maxSpeaker:u4  muteType:u1
class ReadPacket_S2C_ACTIVATE_VOICECHAT_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4902;
    static const char* GetName() { return "ReadPacket_S2C_ACTIVATE_VOICECHAT_RESULT"; }
    ReadPacket_S2C_ACTIVATE_VOICECHAT_RESULT();
    ~ReadPacket_S2C_ACTIVATE_VOICECHAT_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       channelId;  // +0x000c
    uint32_t                       result;  // +0x0010
    uint8_t                        transportType;  // +0x0014
    uint32_t                       maxSpeaker;  // +0x0018
    uint8_t                        muteType;  // +0x001c
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_BANNED_FROM_CHANNEL   sizeof=32 (0x20)   id 0x001D
// [mirror]    inverse of WritePacket_S2C_BANNED_FROM_CHANNEL;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  recvGameUserId:u8  channelId:u4  bannedGameUserId:u8
class ReadPacket_S2C_BANNED_FROM_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x001D;
    static const char* GetName() { return "ReadPacket_S2C_BANNED_FROM_CHANNEL"; }
    ReadPacket_S2C_BANNED_FROM_CHANNEL();
    ~ReadPacket_S2C_BANNED_FROM_CHANNEL();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint64_t                       recvGameUserId;  // +0x0008
    uint32_t                       channelId;  // +0x0010
    uint64_t                       bannedGameUserId;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_BAN_FROM_CHANNEL_RESULT   sizeof=16 (0x10)   id 0x401C
// [mirror]    inverse of WritePacket_S2C_BAN_FROM_CHANNEL_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2
class ReadPacket_S2C_BAN_FROM_CHANNEL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x401C;
    static const char* GetName() { return "ReadPacket_S2C_BAN_FROM_CHANNEL_RESULT"; }
    ReadPacket_S2C_BAN_FROM_CHANNEL_RESULT();
    ~ReadPacket_S2C_BAN_FROM_CHANNEL_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_BLOCK_USER_BY_GM_RESULT   sizeof=20 (0x14)   id 0x481A
// [mirror]    inverse of WritePacket_S2C_BLOCK_USER_BY_GM_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  result:u2
class ReadPacket_S2C_BLOCK_USER_BY_GM_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x481A;
    static const char* GetName() { return "ReadPacket_S2C_BLOCK_USER_BY_GM_RESULT"; }
    ReadPacket_S2C_BLOCK_USER_BY_GM_RESULT();
    ~ReadPacket_S2C_BLOCK_USER_BY_GM_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    uint16_t                       result;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT   sizeof=48 (0x30)   id 0x4814
// [mirror]    inverse of WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  channelName:str16  newOpGameServerId:u8  newOpGameUserId:u8  result:u2
class ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4814;
    static const char* GetName() { return "ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT"; }
    ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT();
    ~ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    wchar_t*                       channelName;  // +0x0010
    uint64_t                       newOpGameServerId;  // +0x0018
    uint64_t                       newOpGameUserId;  // +0x0020
    uint16_t                       result;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT   sizeof=16 (0x10)   id 0x4025
// [mirror]    inverse of WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2
class ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4025;
    static const char* GetName() { return "ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT"; }
    ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT();
    ~ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT   sizeof=16 (0x10)   id 0x4028
// [mirror]    inverse of WritePacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2
class ReadPacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4028;
    static const char* GetName() { return "ReadPacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT"; }
    ReadPacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT();
    ~ReadPacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT   sizeof=16 (0x10)   id 0x4920
// [mirror]    inverse of WritePacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2
class ReadPacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4920;
    static const char* GetName() { return "ReadPacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT"; }
    ReadPacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT();
    ~ReadPacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_CHANNEL_BANNED_MEMBER   sizeof=32 (0x20)   id 0x4017
// [mirror]    inverse of WritePacket_S2C_CHANNEL_BANNED_MEMBER;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  channelId:u4  banned[Read_S2C_CHANNEL_BANNED_MEMBER_S_banned]
class ReadPacket_S2C_CHANNEL_BANNED_MEMBER
{
public:
    static const uint16_t PACKET_ID = 0x4017;
    static const char* GetName() { return "ReadPacket_S2C_CHANNEL_BANNED_MEMBER"; }
    ReadPacket_S2C_CHANNEL_BANNED_MEMBER();
    ~ReadPacket_S2C_CHANNEL_BANNED_MEMBER();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       channelId;  // +0x000c
    _P_VarArray<Read_S2C_CHANNEL_BANNED_MEMBER_S_banned> banned;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_CHANNEL_CHATTING   sizeof=56 (0x38)   id 0x001A
// [mirror]    inverse of WritePacket_S2C_CHANNEL_CHATTING;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  recvGameUserId:u8  channelId:u4  gameUserId:u8  userType:u1  chatName:str16  text:str16
class ReadPacket_S2C_CHANNEL_CHATTING
{
public:
    static const uint16_t PACKET_ID = 0x001A;
    static const char* GetName() { return "ReadPacket_S2C_CHANNEL_CHATTING"; }
    ReadPacket_S2C_CHANNEL_CHATTING();
    ~ReadPacket_S2C_CHANNEL_CHATTING();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint64_t                       recvGameUserId;  // +0x0008
    uint32_t                       channelId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint8_t                        userType;  // +0x0020
    wchar_t*                       chatName;  // +0x0028
    wchar_t*                       text;  // +0x0030
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED   sizeof=40 (0x28)   id 0x4818
// [mirror]    inverse of WritePacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  gmUid:u4  channelName:str16  cause:u2  text:str16
class ReadPacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED
{
public:
    static const uint16_t PACKET_ID = 0x4818;
    static const char* GetName() { return "ReadPacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED"; }
    ReadPacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED();
    ~ReadPacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       gmUid;  // +0x0008
    wchar_t*                       channelName;  // +0x0010
    uint16_t                       cause;  // +0x0018
    wchar_t*                       text;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_CHANNEL_CHATTING_FAILED   sizeof=32 (0x20)   id 0x0019
// [mirror]    inverse of WritePacket_S2C_CHANNEL_CHATTING_FAILED;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  gameUserID:u8  channelId:u4  cause:u2  text:str16
class ReadPacket_S2C_CHANNEL_CHATTING_FAILED
{
public:
    static const uint16_t PACKET_ID = 0x0019;
    static const char* GetName() { return "ReadPacket_S2C_CHANNEL_CHATTING_FAILED"; }
    ReadPacket_S2C_CHANNEL_CHATTING_FAILED();
    ~ReadPacket_S2C_CHANNEL_CHATTING_FAILED();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint64_t                       gameUserID;  // +0x0008
    uint32_t                       channelId;  // +0x0010
    uint16_t                       cause;  // +0x0014
    wchar_t*                       text;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_CHANNEL_MEMBER   sizeof=40 (0x28)   id 0x4015
// [mirror]    inverse of WritePacket_S2C_CHANNEL_MEMBER;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  channelId:u4  opGameUserId:u8  member[Read_S2C_CHANNEL_MEMBER_S_member]
class ReadPacket_S2C_CHANNEL_MEMBER
{
public:
    static const uint16_t PACKET_ID = 0x4015;
    static const char* GetName() { return "ReadPacket_S2C_CHANNEL_MEMBER"; }
    ReadPacket_S2C_CHANNEL_MEMBER();
    ~ReadPacket_S2C_CHANNEL_MEMBER();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       channelId;  // +0x000c
    uint64_t                       opGameUserId;  // +0x0010
    _P_VarArray<Read_S2C_CHANNEL_MEMBER_S_member> member;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_CHANNEL_OPERATOR_CHANGED   sizeof=48 (0x30)   id 0x0026
// [mirror]    inverse of WritePacket_S2C_CHANNEL_OPERATOR_CHANGED;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  recvGameUserId:u8  channelId:u4  newOpGameUserId:u8  banned[Read_S2C_CHANNEL_OPERATOR_CHANGED_S_banned]
class ReadPacket_S2C_CHANNEL_OPERATOR_CHANGED
{
public:
    static const uint16_t PACKET_ID = 0x0026;
    static const char* GetName() { return "ReadPacket_S2C_CHANNEL_OPERATOR_CHANGED"; }
    ReadPacket_S2C_CHANNEL_OPERATOR_CHANGED();
    ~ReadPacket_S2C_CHANNEL_OPERATOR_CHANGED();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint64_t                       recvGameUserId;  // +0x0008
    uint32_t                       channelId;  // +0x0010
    uint64_t                       newOpGameUserId;  // +0x0018
    _P_VarArray<Read_S2C_CHANNEL_OPERATOR_CHANGED_S_banned> banned;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_CHANNEL_PROPERTY_CHANGED   sizeof=40 (0x28)   id 0x0029
// [mirror]    inverse of WritePacket_S2C_CHANNEL_PROPERTY_CHANGED;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  recvGameUserId:u8  channelId:u4  isPublic:u1  password:str16  maxMember:u2  propertyFlag:u1
class ReadPacket_S2C_CHANNEL_PROPERTY_CHANGED
{
public:
    static const uint16_t PACKET_ID = 0x0029;
    static const char* GetName() { return "ReadPacket_S2C_CHANNEL_PROPERTY_CHANGED"; }
    ReadPacket_S2C_CHANNEL_PROPERTY_CHANGED();
    ~ReadPacket_S2C_CHANNEL_PROPERTY_CHANGED();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint64_t                       recvGameUserId;  // +0x0008
    uint32_t                       channelId;  // +0x0010
    uint8_t                        isPublic;  // +0x0014
    wchar_t*                       password;  // +0x0018
    uint16_t                       maxMember;  // +0x0020
    uint8_t                        propertyFlag;  // +0x0022
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT   sizeof=64 (0x40)   id 0x4033
// [mirror]    inverse of WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2  channelId:u4  isPublic:u1  password:str16  maxMember:u2  opGameUserId:u8  member[Read_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member]
class ReadPacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4033;
    static const char* GetName() { return "ReadPacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT"; }
    ReadPacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT();
    ~ReadPacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
    uint32_t                       channelId;  // +0x0010
    uint8_t                        isPublic;  // +0x0014
    wchar_t*                       password;  // +0x0018
    uint16_t                       maxMember;  // +0x0020
    uint64_t                       opGameUserId;  // +0x0028
    _P_VarArray<Read_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member> member;  // +0x0030
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_CREATE_CHANNEL_RESULT   sizeof=20 (0x14)   id 0x400C
// [mirror]    inverse of WritePacket_S2C_CREATE_CHANNEL_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2  channelId:u4
class ReadPacket_S2C_CREATE_CHANNEL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x400C;
    static const char* GetName() { return "ReadPacket_S2C_CREATE_CHANNEL_RESULT"; }
    ReadPacket_S2C_CREATE_CHANNEL_RESULT();
    ~ReadPacket_S2C_CREATE_CHANNEL_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
    uint32_t                       channelId;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_DEACTIVATE_VOICECHAT_RESULT   sizeof=20 (0x14)   id 0x4905
// [mirror]    inverse of WritePacket_S2C_DEACTIVATE_VOICECHAT_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  channelId:u4  result:u4
class ReadPacket_S2C_DEACTIVATE_VOICECHAT_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4905;
    static const char* GetName() { return "ReadPacket_S2C_DEACTIVATE_VOICECHAT_RESULT"; }
    ReadPacket_S2C_DEACTIVATE_VOICECHAT_RESULT();
    ~ReadPacket_S2C_DEACTIVATE_VOICECHAT_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       channelId;  // +0x000c
    uint32_t                       result;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_DESTROY_CHANNEL_RESULT   sizeof=32 (0x20)   id 0x480E
// [mirror]    inverse of WritePacket_S2C_DESTROY_CHANNEL_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  channelName:str16  result:u2
class ReadPacket_S2C_DESTROY_CHANNEL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x480E;
    static const char* GetName() { return "ReadPacket_S2C_DESTROY_CHANNEL_RESULT"; }
    ReadPacket_S2C_DESTROY_CHANNEL_RESULT();
    ~ReadPacket_S2C_DESTROY_CHANNEL_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    wchar_t*                       channelName;  // +0x0010
    uint16_t                       result;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_GET_CHATID_RESULT   sizeof=48 (0x30)   id 0x4806
// [mirror]    inverse of WritePacket_S2C_GET_CHATID_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  chatName:str16  gameServerId:u8  gameUserId:u8  result:u2
class ReadPacket_S2C_GET_CHATID_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4806;
    static const char* GetName() { return "ReadPacket_S2C_GET_CHATID_RESULT"; }
    ReadPacket_S2C_GET_CHATID_RESULT();
    ~ReadPacket_S2C_GET_CHATID_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    wchar_t*                       chatName;  // +0x0010
    uint64_t                       gameServerId;  // +0x0018
    uint64_t                       gameUserId;  // +0x0020
    uint16_t                       result;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT   sizeof=24 (0x18)   id 0x4004
// [mirror]    inverse of WritePacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2  gameUserId:u8
class ReadPacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4004;
    static const char* GetName() { return "ReadPacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT"; }
    ReadPacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT();
    ~ReadPacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
    uint64_t                       gameUserId;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_GET_CHAT_SERVER_ADDR_RESULT   sizeof=32 (0x20)   id 0x402E
// [mirror]    inverse of WritePacket_S2C_GET_CHAT_SERVER_ADDR_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  ip:str16  port:u4  result:u2
class ReadPacket_S2C_GET_CHAT_SERVER_ADDR_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x402E;
    static const char* GetName() { return "ReadPacket_S2C_GET_CHAT_SERVER_ADDR_RESULT"; }
    ReadPacket_S2C_GET_CHAT_SERVER_ADDR_RESULT();
    ~ReadPacket_S2C_GET_CHAT_SERVER_ADDR_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    wchar_t*                       ip;  // +0x0010
    uint32_t                       port;  // +0x0018
    uint16_t                       result;  // +0x001c
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT   sizeof=56 (0x38)   id 0x4816
// [mirror]    inverse of WritePacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  Key:bin  signature:bin  range:u4  result:u2
class ReadPacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4816;
    static const char* GetName() { return "ReadPacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT"; }
    ReadPacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT();
    ~ReadPacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    void*                          Key;  // +0x0010
    int32_t                        KeyLen;  // +0x0018
    void*                          signature;  // +0x0020
    int32_t                        signatureLen;  // +0x0028
    uint32_t                       range;  // +0x002c
    uint16_t                       result;  // +0x0030
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_GET_USER_GAME_INFO_RESULT   sizeof=56 (0x38)   id 0x402B
// [mirror]    inverse of WritePacket_S2C_GET_USER_GAME_INFO_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2  gameID:u4  chClass:u4  chGender:u1  chLevel:u4  chGuild:u4  chIsGMaster:u1  chGDD:bin
class ReadPacket_S2C_GET_USER_GAME_INFO_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x402B;
    static const char* GetName() { return "ReadPacket_S2C_GET_USER_GAME_INFO_RESULT"; }
    ReadPacket_S2C_GET_USER_GAME_INFO_RESULT();
    ~ReadPacket_S2C_GET_USER_GAME_INFO_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
    uint32_t                       gameID;  // +0x0010
    uint32_t                       chClass;  // +0x0014
    uint8_t                        chGender;  // +0x0018
    uint32_t                       chLevel;  // +0x001c
    uint32_t                       chGuild;  // +0x0020
    uint8_t                        chIsGMaster;  // +0x0024
    void*                          chGDD;  // +0x0028
    int32_t                        chGDDLen;  // +0x0030
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_GM_LOGIN_RESULT   sizeof=16 (0x10)   id 0x4802
// [mirror]    inverse of WritePacket_S2C_GM_LOGIN_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  gmUid:u4  result:u2
class ReadPacket_S2C_GM_LOGIN_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4802;
    static const char* GetName() { return "ReadPacket_S2C_GM_LOGIN_RESULT"; }
    ReadPacket_S2C_GM_LOGIN_RESULT();
    ~ReadPacket_S2C_GM_LOGIN_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       gmUid;  // +0x0008
    uint16_t                       result;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_JOINED_CHANNEL   sizeof=56 (0x38)   id 0x000F
// [mirror]    inverse of WritePacket_S2C_JOINED_CHANNEL;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  recvGameUserId:u8  channelId:u4  gameUserId:u8  clientType:u2  chatName:str16  playncName:str16
class ReadPacket_S2C_JOINED_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x000F;
    static const char* GetName() { return "ReadPacket_S2C_JOINED_CHANNEL"; }
    ReadPacket_S2C_JOINED_CHANNEL();
    ~ReadPacket_S2C_JOINED_CHANNEL();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint64_t                       recvGameUserId;  // +0x0008
    uint32_t                       channelId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint16_t                       clientType;  // +0x0020
    wchar_t*                       chatName;  // +0x0028
    wchar_t*                       playncName;  // +0x0030
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_JOIN_CHANNEL_RESULT   sizeof=64 (0x40)   id 0x400E
// [mirror]    inverse of WritePacket_S2C_JOIN_CHANNEL_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2  channelId:u4  isPublic:u1  password:str16  maxMember:u2  opGameUserId:u8  member[Read_S2C_JOIN_CHANNEL_RESULT_S_member]
class ReadPacket_S2C_JOIN_CHANNEL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x400E;
    static const char* GetName() { return "ReadPacket_S2C_JOIN_CHANNEL_RESULT"; }
    ReadPacket_S2C_JOIN_CHANNEL_RESULT();
    ~ReadPacket_S2C_JOIN_CHANNEL_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
    uint32_t                       channelId;  // +0x0010
    uint8_t                        isPublic;  // +0x0014
    wchar_t*                       password;  // +0x0018
    uint16_t                       maxMember;  // +0x0020
    uint64_t                       opGameUserId;  // +0x0028
    _P_VarArray<Read_S2C_JOIN_CHANNEL_RESULT_S_member> member;  // +0x0030
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_JOIN_OPEN_CHANNEL_RESULT   sizeof=20 (0x14)   id 0x4011
// [mirror]    inverse of WritePacket_S2C_JOIN_OPEN_CHANNEL_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2  channelId:u4
class ReadPacket_S2C_JOIN_OPEN_CHANNEL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4011;
    static const char* GetName() { return "ReadPacket_S2C_JOIN_OPEN_CHANNEL_RESULT"; }
    ReadPacket_S2C_JOIN_OPEN_CHANNEL_RESULT();
    ~ReadPacket_S2C_JOIN_OPEN_CHANNEL_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
    uint32_t                       channelId;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_KICK   sizeof=24 (0x18)   id 0x0006
// [mirror]    inverse of WritePacket_S2C_KICK;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  recvGameUserId:u8  cause:u2
class ReadPacket_S2C_KICK
{
public:
    static const uint16_t PACKET_ID = 0x0006;
    static const char* GetName() { return "ReadPacket_S2C_KICK"; }
    ReadPacket_S2C_KICK();
    ~ReadPacket_S2C_KICK();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint64_t                       recvGameUserId;  // +0x0008
    uint16_t                       cause;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_LEFT_CHANNEL   sizeof=56 (0x38)   id 0x0013
// [mirror]    inverse of WritePacket_S2C_LEFT_CHANNEL;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  recvGameUserId:u8  channelId:u4  gameUserId:u8  newOpGameUserId:u8  banned[Read_S2C_LEFT_CHANNEL_S_banned]
class ReadPacket_S2C_LEFT_CHANNEL
{
public:
    static const uint16_t PACKET_ID = 0x0013;
    static const char* GetName() { return "ReadPacket_S2C_LEFT_CHANNEL"; }
    ReadPacket_S2C_LEFT_CHANNEL();
    ~ReadPacket_S2C_LEFT_CHANNEL();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint64_t                       recvGameUserId;  // +0x0008
    uint32_t                       channelId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint64_t                       newOpGameUserId;  // +0x0020
    _P_VarArray<Read_S2C_LEFT_CHANNEL_S_banned> banned;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_LOGIN_RESULT   sizeof=16 (0x10)   id 0x4002
// [mirror]    inverse of WritePacket_S2C_LOGIN_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2  nextSeed:u2
class ReadPacket_S2C_LOGIN_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4002;
    static const char* GetName() { return "ReadPacket_S2C_LOGIN_RESULT"; }
    ReadPacket_S2C_LOGIN_RESULT();
    ~ReadPacket_S2C_LOGIN_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
    uint16_t                       nextSeed;  // +0x000e
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_LOGIN_STATES_BY_CHATID_RESULT   sizeof=48 (0x30)   id 0x4808
// [mirror]    inverse of WritePacket_S2C_LOGIN_STATES_BY_CHATID_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  gameServerId:u8  gameUserId:u8  chatName:str16  result:u2
class ReadPacket_S2C_LOGIN_STATES_BY_CHATID_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4808;
    static const char* GetName() { return "ReadPacket_S2C_LOGIN_STATES_BY_CHATID_RESULT"; }
    ReadPacket_S2C_LOGIN_STATES_BY_CHATID_RESULT();
    ~ReadPacket_S2C_LOGIN_STATES_BY_CHATID_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    wchar_t*                       chatName;  // +0x0020
    uint16_t                       result;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT   sizeof=48 (0x30)   id 0x480A
// [mirror]    inverse of WritePacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  gameServerId:u8  gameUserId:u8  chatName:str16  result:u2
class ReadPacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x480A;
    static const char* GetName() { return "ReadPacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT"; }
    ReadPacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT();
    ~ReadPacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    wchar_t*                       chatName;  // +0x0020
    uint16_t                       result;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_MUTE_USER_RESULT   sizeof=32 (0x20)   id 0x4914
// [mirror]    inverse of WritePacket_S2C_MUTE_USER_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  channelId:u4  gameUserId:u8  result:u4
class ReadPacket_S2C_MUTE_USER_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4914;
    static const char* GetName() { return "ReadPacket_S2C_MUTE_USER_RESULT"; }
    ReadPacket_S2C_MUTE_USER_RESULT();
    ~ReadPacket_S2C_MUTE_USER_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       channelId;  // +0x000c
    uint64_t                       gameUserId;  // +0x0010
    uint32_t                       result;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_READY_CHATID_RESULT   sizeof=40 (0x28)   id 0x4804
// [mirror]    inverse of WritePacket_S2C_READY_CHATID_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  gameServerId:u8  gameUserId:u8  result:u2
class ReadPacket_S2C_READY_CHATID_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4804;
    static const char* GetName() { return "ReadPacket_S2C_READY_CHATID_RESULT"; }
    ReadPacket_S2C_READY_CHATID_RESULT();
    ~ReadPacket_S2C_READY_CHATID_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint16_t                       result;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_REQUEST_KICK_RESULT   sizeof=40 (0x28)   id 0x480C
// [mirror]    inverse of WritePacket_S2C_REQUEST_KICK_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  gameServerId:u8  gameUserId:u8  result:u2
class ReadPacket_S2C_REQUEST_KICK_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x480C;
    static const char* GetName() { return "ReadPacket_S2C_REQUEST_KICK_RESULT"; }
    ReadPacket_S2C_REQUEST_KICK_RESULT();
    ~ReadPacket_S2C_REQUEST_KICK_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint16_t                       result;  // +0x0020
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT   sizeof=40 (0x28)   id 0x4810
// [mirror]    inverse of WritePacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  matchCount:u2  channel[Read_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel]
class ReadPacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4810;
    static const char* GetName() { return "ReadPacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT"; }
    ReadPacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT();
    ~ReadPacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    uint16_t                       matchCount;  // +0x0010
    _P_VarArray<Read_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel> channel;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_SEARCH_CHANNEL_RESULT   sizeof=32 (0x20)   id 0x4023
// [mirror]    inverse of WritePacket_S2C_SEARCH_CHANNEL_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  matchCount:u2  channel[Read_S2C_SEARCH_CHANNEL_RESULT_S_channel]
class ReadPacket_S2C_SEARCH_CHANNEL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4023;
    static const char* GetName() { return "ReadPacket_S2C_SEARCH_CHANNEL_RESULT"; }
    ReadPacket_S2C_SEARCH_CHANNEL_RESULT();
    ~ReadPacket_S2C_SEARCH_CHANNEL_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       matchCount;  // +0x000c
    _P_VarArray<Read_S2C_SEARCH_CHANNEL_RESULT_S_channel> channel;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT   sizeof=56 (0x38)   id 0x4812
// [mirror]    inverse of WritePacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  gameServerId:u8  gameUserId:u8  matchCount:u2  channel[Read_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel]
class ReadPacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4812;
    static const char* GetName() { return "ReadPacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT"; }
    ReadPacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT();
    ~ReadPacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    uint64_t                       gameServerId;  // +0x0010
    uint64_t                       gameUserId;  // +0x0018
    uint16_t                       matchCount;  // +0x0020
    _P_VarArray<Read_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel> channel;  // +0x0028
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT   sizeof=20 (0x14)   id 0x481C
// [mirror]    inverse of WritePacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  gmUid:u4  broadcast:u1  result:u2
class ReadPacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x481C;
    static const char* GetName() { return "ReadPacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT"; }
    ReadPacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT();
    ~ReadPacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       gmUid;  // +0x000c
    uint8_t                        broadcast;  // +0x0010
    uint16_t                       result;  // +0x0012
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_SPAMMER_REGIST_RESULT   sizeof=16 (0x10)   id 0x4035
// [mirror]    inverse of WritePacket_S2C_SPAMMER_REGIST_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2
class ReadPacket_S2C_SPAMMER_REGIST_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4035;
    static const char* GetName() { return "ReadPacket_S2C_SPAMMER_REGIST_RESULT"; }
    ReadPacket_S2C_SPAMMER_REGIST_RESULT();
    ~ReadPacket_S2C_SPAMMER_REGIST_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_START_VOICECHAT_RESULT   sizeof=80 (0x50)   id 0x4908
// [mirror]    inverse of WritePacket_S2C_START_VOICECHAT_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  channelId:u4  result:u4  rendezvousServerAddr:str8  rendezvousServerPort:u2  relayServerAddr:str8  relayServerPort:u2  authKey:str8  roomId:u4  srcId:u4  mute:u1
class ReadPacket_S2C_START_VOICECHAT_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4908;
    static const char* GetName() { return "ReadPacket_S2C_START_VOICECHAT_RESULT"; }
    ReadPacket_S2C_START_VOICECHAT_RESULT();
    ~ReadPacket_S2C_START_VOICECHAT_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       channelId;  // +0x000c
    uint32_t                       result;  // +0x0010
    char*                          rendezvousServerAddr;  // +0x0018
    uint16_t                       rendezvousServerPort;  // +0x0020
    char*                          relayServerAddr;  // +0x0028
    uint16_t                       relayServerPort;  // +0x0030
    char*                          authKey;  // +0x0038
    uint32_t                       roomId;  // +0x0040
    uint32_t                       srcId;  // +0x0044
    uint8_t                        mute;  // +0x0048
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_STOP_VOICECHAT_RESULT   sizeof=20 (0x14)   id 0x4911
// [mirror]    inverse of WritePacket_S2C_STOP_VOICECHAT_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  channelId:u4  result:u4
class ReadPacket_S2C_STOP_VOICECHAT_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4911;
    static const char* GetName() { return "ReadPacket_S2C_STOP_VOICECHAT_RESULT"; }
    ReadPacket_S2C_STOP_VOICECHAT_RESULT();
    ~ReadPacket_S2C_STOP_VOICECHAT_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       channelId;  // +0x000c
    uint32_t                       result;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_UNBAN_FROM_CHANNEL_RESULT   sizeof=16 (0x10)   id 0x4021
// [mirror]    inverse of WritePacket_S2C_UNBAN_FROM_CHANNEL_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2
class ReadPacket_S2C_UNBAN_FROM_CHANNEL_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4021;
    static const char* GetName() { return "ReadPacket_S2C_UNBAN_FROM_CHANNEL_RESULT"; }
    ReadPacket_S2C_UNBAN_FROM_CHANNEL_RESULT();
    ~ReadPacket_S2C_UNBAN_FROM_CHANNEL_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_UNMUTE_USER_RESULT   sizeof=32 (0x20)   id 0x4917
// [mirror]    inverse of WritePacket_S2C_UNMUTE_USER_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  channelId:u4  gameUserId:u8  result:u4
class ReadPacket_S2C_UNMUTE_USER_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4917;
    static const char* GetName() { return "ReadPacket_S2C_UNMUTE_USER_RESULT"; }
    ReadPacket_S2C_UNMUTE_USER_RESULT();
    ~ReadPacket_S2C_UNMUTE_USER_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint32_t                       channelId;  // +0x000c
    uint64_t                       gameUserId;  // +0x0010
    uint32_t                       result;  // +0x0018
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_USER_MUTED   sizeof=24 (0x18)   id 0x0915
// [mirror]    inverse of WritePacket_S2C_USER_MUTED;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  channelId:u4  gameUserId:u8
class ReadPacket_S2C_USER_MUTED
{
public:
    static const uint16_t PACKET_ID = 0x0915;
    static const char* GetName() { return "ReadPacket_S2C_USER_MUTED"; }
    ReadPacket_S2C_USER_MUTED();
    ~ReadPacket_S2C_USER_MUTED();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       channelId;  // +0x0008
    uint64_t                       gameUserId;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_USER_UNMUTED   sizeof=24 (0x18)   id 0x0918
// [mirror]    inverse of WritePacket_S2C_USER_UNMUTED;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  channelId:u4  gameUserId:u8
class ReadPacket_S2C_USER_UNMUTED
{
public:
    static const uint16_t PACKET_ID = 0x0918;
    static const char* GetName() { return "ReadPacket_S2C_USER_UNMUTED"; }
    ReadPacket_S2C_USER_UNMUTED();
    ~ReadPacket_S2C_USER_UNMUTED();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       channelId;  // +0x0008
    uint64_t                       gameUserId;  // +0x0010
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_VERSION_INFO_RESULT   sizeof=16 (0x10)   id 0x4031
// [mirror]    inverse of WritePacket_S2C_VERSION_INFO_RESULT;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  msgIndex:u4  result:u2
class ReadPacket_S2C_VERSION_INFO_RESULT
{
public:
    static const uint16_t PACKET_ID = 0x4031;
    static const char* GetName() { return "ReadPacket_S2C_VERSION_INFO_RESULT"; }
    ReadPacket_S2C_VERSION_INFO_RESULT();
    ~ReadPacket_S2C_VERSION_INFO_RESULT();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       msgIndex;  // +0x0008
    uint16_t                       result;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_VOICECHAT_ACTIVATED   sizeof=24 (0x18)   id 0x0903
// [mirror]    inverse of WritePacket_S2C_VOICECHAT_ACTIVATED;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  channelId:u4  transportType:u1  maxSpeaker:u4  muteType:u1
class ReadPacket_S2C_VOICECHAT_ACTIVATED
{
public:
    static const uint16_t PACKET_ID = 0x0903;
    static const char* GetName() { return "ReadPacket_S2C_VOICECHAT_ACTIVATED"; }
    ReadPacket_S2C_VOICECHAT_ACTIVATED();
    ~ReadPacket_S2C_VOICECHAT_ACTIVATED();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       channelId;  // +0x0008
    uint8_t                        transportType;  // +0x000c
    uint32_t                       maxSpeaker;  // +0x0010
    uint8_t                        muteType;  // +0x0014
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_VOICECHAT_DEACTIVATED   sizeof=16 (0x10)   id 0x0906
// [mirror]    inverse of WritePacket_S2C_VOICECHAT_DEACTIVATED;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  channelId:u4  cause:u2
class ReadPacket_S2C_VOICECHAT_DEACTIVATED
{
public:
    static const uint16_t PACKET_ID = 0x0906;
    static const char* GetName() { return "ReadPacket_S2C_VOICECHAT_DEACTIVATED"; }
    ReadPacket_S2C_VOICECHAT_DEACTIVATED();
    ~ReadPacket_S2C_VOICECHAT_DEACTIVATED();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       channelId;  // +0x0008
    uint16_t                       cause;  // +0x000c
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_VOICECHAT_PROPERTY_CHANGED   sizeof=20 (0x14)   id 0x0921
// [mirror]    inverse of WritePacket_S2C_VOICECHAT_PROPERTY_CHANGED;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  channelId:u4  maxSpeaker:u4  muteType:u1  propertyFlag:u1
class ReadPacket_S2C_VOICECHAT_PROPERTY_CHANGED
{
public:
    static const uint16_t PACKET_ID = 0x0921;
    static const char* GetName() { return "ReadPacket_S2C_VOICECHAT_PROPERTY_CHANGED"; }
    ReadPacket_S2C_VOICECHAT_PROPERTY_CHANGED();
    ~ReadPacket_S2C_VOICECHAT_PROPERTY_CHANGED();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       channelId;  // +0x0008
    uint32_t                       maxSpeaker;  // +0x000c
    uint8_t                        muteType;  // +0x0010
    uint8_t                        propertyFlag;  // +0x0011
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_VOICECHAT_STARTED   sizeof=32 (0x20)   id 0x0909
// [mirror]    inverse of WritePacket_S2C_VOICECHAT_STARTED;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  channelId:u4  gameUserId:u8  srcId:u4  mute:u1
class ReadPacket_S2C_VOICECHAT_STARTED
{
public:
    static const uint16_t PACKET_ID = 0x0909;
    static const char* GetName() { return "ReadPacket_S2C_VOICECHAT_STARTED"; }
    ReadPacket_S2C_VOICECHAT_STARTED();
    ~ReadPacket_S2C_VOICECHAT_STARTED();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       channelId;  // +0x0008
    uint64_t                       gameUserId;  // +0x0010
    uint32_t                       srcId;  // +0x0018
    uint8_t                        mute;  // +0x001c
};

// ----------------------------------------------------------------------------------------------------------
// ReadPacket_S2C_VOICECHAT_STOPPED   sizeof=24 (0x18)   id 0x0912
// [mirror]    inverse of WritePacket_S2C_VOICECHAT_STOPPED;  the original binary links no Read() for this class
// wire: _length:u2  _type:u2  channelId:u4  gameUserId:u8
class ReadPacket_S2C_VOICECHAT_STOPPED
{
public:
    static const uint16_t PACKET_ID = 0x0912;
    static const char* GetName() { return "ReadPacket_S2C_VOICECHAT_STOPPED"; }
    ReadPacket_S2C_VOICECHAT_STOPPED();
    ~ReadPacket_S2C_VOICECHAT_STOPPED();
    bool Read(const unsigned char* buffer);

    int32_t                        _length;  // +0x0000
    int32_t                        _type;  // +0x0004
    uint32_t                       channelId;  // +0x0008
    uint64_t                       gameUserId;  // +0x0010
};

