// ============================================================================================================
// Packets.cpp - generated serializers.  See Packets.h for provenance and rules R1-R8.
// ============================================================================================================
#include "Packets.h"

// ---- WritePacket_S2C_ACTIVATE_VOICECHAT_RESULT  (writes)
WritePacket_S2C_ACTIVATE_VOICECHAT_RESULT::WritePacket_S2C_ACTIVATE_VOICECHAT_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    result = uint32_t(0);
    transportType = uint8_t(0);
    maxSpeaker = uint32_t(0);
    muteType = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_ACTIVATE_VOICECHAT_RESULT::~WritePacket_S2C_ACTIVATE_VOICECHAT_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_ACTIVATE_VOICECHAT_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 4;
    n += 1;
    n += 4;
    n += 1;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_ACTIVATE_VOICECHAT_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU32(p, (uint32_t)result);  p += 4;
    WriteU8(p, (uint8_t)transportType);  p += 1;
    WriteU32(p, (uint32_t)maxSpeaker);  p += 4;
    WriteU8(p, (uint8_t)muteType);  p += 1;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_BANNED_FROM_CHANNEL  (writes)
WritePacket_S2C_BANNED_FROM_CHANNEL::WritePacket_S2C_BANNED_FROM_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    recvGameUserId = uint64_t(0);
    channelId = uint32_t(0);
    bannedGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_BANNED_FROM_CHANNEL::~WritePacket_S2C_BANNED_FROM_CHANNEL()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_BANNED_FROM_CHANNEL::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 8;
    n += 4;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_BANNED_FROM_CHANNEL::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU64(p, (uint64_t)recvGameUserId);  p += 8;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU64(p, (uint64_t)bannedGameUserId);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_BAN_FROM_CHANNEL_RESULT  (writes)
WritePacket_S2C_BAN_FROM_CHANNEL_RESULT::WritePacket_S2C_BAN_FROM_CHANNEL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_BAN_FROM_CHANNEL_RESULT::~WritePacket_S2C_BAN_FROM_CHANNEL_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_BAN_FROM_CHANNEL_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_BAN_FROM_CHANNEL_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_BLOCK_USER_BY_GM_RESULT  (writes)
WritePacket_S2C_BLOCK_USER_BY_GM_RESULT::WritePacket_S2C_BLOCK_USER_BY_GM_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_BLOCK_USER_BY_GM_RESULT::~WritePacket_S2C_BLOCK_USER_BY_GM_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_BLOCK_USER_BY_GM_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_BLOCK_USER_BY_GM_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT  (writes)
WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT::WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    newOpGameServerId = uint64_t(0);
    newOpGameUserId = uint64_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT::~WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 2 + (channelName.getLength()) * 2;
    n += 8;
    n += 8;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    {
        const uint32_t n = channelName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)channelName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU64(p, (uint64_t)newOpGameServerId);  p += 8;
    WriteU64(p, (uint64_t)newOpGameUserId);  p += 8;
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT  (writes)
WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT::WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT::~WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT  (writes)
WritePacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT::WritePacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT::~WritePacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT  (writes)
WritePacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT::WritePacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT::~WritePacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_CHANNEL_BANNED_MEMBER  (writes)
WritePacket_S2C_CHANNEL_BANNED_MEMBER::WritePacket_S2C_CHANNEL_BANNED_MEMBER()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_CHANNEL_BANNED_MEMBER::~WritePacket_S2C_CHANNEL_BANNED_MEMBER()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_CHANNEL_BANNED_MEMBER::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 2;
    for (int i = 0; i < banned.size; ++i) n += banned.buf[i].GetLength();
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_CHANNEL_BANNED_MEMBER::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU16(p, (uint16_t)banned.size);  p += 2;
    for (int i = 0; i < banned.size; ++i) {
        if (!banned.buf[i].Write(p)) return false;
        p += banned.buf[i].GetLength();
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_CHANNEL_CHATTING  (writes)
WritePacket_S2C_CHANNEL_CHATTING::WritePacket_S2C_CHANNEL_CHATTING()
{
    _length = 0;
    _type = PACKET_ID;
    recvGameUserId = uint64_t(0);
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    userType = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_CHANNEL_CHATTING::~WritePacket_S2C_CHANNEL_CHATTING()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_CHANNEL_CHATTING::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 8;
    n += 4;
    n += 8;
    n += 1;
    n += 2 + (chatName.getLength()) * 2;
    n += 2 + (text.getLength()) * 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_CHANNEL_CHATTING::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU64(p, (uint64_t)recvGameUserId);  p += 8;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU8(p, (uint8_t)userType);  p += 1;
    {
        const uint32_t n = chatName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)chatName, (size_t)n * 2);
        p += n * 2;
    }
    {
        const uint32_t n = text.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)text, (size_t)n * 2);
        p += n * 2;
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED  (writes)
WritePacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED::WritePacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED()
{
    _length = 0;
    _type = PACKET_ID;
    gmUid = uint32_t(0);
    cause = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED::~WritePacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2 + (channelName.getLength()) * 2;
    n += 2;
    n += 2 + (text.getLength()) * 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    {
        const uint32_t n = channelName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)channelName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU16(p, (uint16_t)cause);  p += 2;
    {
        const uint32_t n = text.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)text, (size_t)n * 2);
        p += n * 2;
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_CHANNEL_CHATTING_FAILED  (writes)
WritePacket_S2C_CHANNEL_CHATTING_FAILED::WritePacket_S2C_CHANNEL_CHATTING_FAILED()
{
    _length = 0;
    _type = PACKET_ID;
    gameUserID = uint64_t(0);
    channelId = uint32_t(0);
    cause = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_CHANNEL_CHATTING_FAILED::~WritePacket_S2C_CHANNEL_CHATTING_FAILED()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_CHANNEL_CHATTING_FAILED::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 8;
    n += 4;
    n += 2;
    n += 2 + (text.getLength()) * 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_CHANNEL_CHATTING_FAILED::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU64(p, (uint64_t)gameUserID);  p += 8;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU16(p, (uint16_t)cause);  p += 2;
    {
        const uint32_t n = text.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)text, (size_t)n * 2);
        p += n * 2;
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_CHANNEL_MEMBER  (writes)
WritePacket_S2C_CHANNEL_MEMBER::WritePacket_S2C_CHANNEL_MEMBER()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    opGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_CHANNEL_MEMBER::~WritePacket_S2C_CHANNEL_MEMBER()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_CHANNEL_MEMBER::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 8;
    n += 2;
    for (int i = 0; i < member.size; ++i) n += member.buf[i].GetLength();
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_CHANNEL_MEMBER::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU64(p, (uint64_t)opGameUserId);  p += 8;
    WriteU16(p, (uint16_t)member.size);  p += 2;
    for (int i = 0; i < member.size; ++i) {
        if (!member.buf[i].Write(p)) return false;
        p += member.buf[i].GetLength();
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_CHANNEL_OPERATOR_CHANGED  (writes)
WritePacket_S2C_CHANNEL_OPERATOR_CHANGED::WritePacket_S2C_CHANNEL_OPERATOR_CHANGED()
{
    _length = 0;
    _type = PACKET_ID;
    recvGameUserId = uint64_t(0);
    channelId = uint32_t(0);
    newOpGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_CHANNEL_OPERATOR_CHANGED::~WritePacket_S2C_CHANNEL_OPERATOR_CHANGED()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_CHANNEL_OPERATOR_CHANGED::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 8;
    n += 4;
    n += 8;
    n += 2;
    for (int i = 0; i < banned.size; ++i) n += banned.buf[i].GetLength();
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_CHANNEL_OPERATOR_CHANGED::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU64(p, (uint64_t)recvGameUserId);  p += 8;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU64(p, (uint64_t)newOpGameUserId);  p += 8;
    WriteU16(p, (uint16_t)banned.size);  p += 2;
    for (int i = 0; i < banned.size; ++i) {
        if (!banned.buf[i].Write(p)) return false;
        p += banned.buf[i].GetLength();
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_CHANNEL_PROPERTY_CHANGED  (writes)
WritePacket_S2C_CHANNEL_PROPERTY_CHANGED::WritePacket_S2C_CHANNEL_PROPERTY_CHANGED()
{
    _length = 0;
    _type = PACKET_ID;
    recvGameUserId = uint64_t(0);
    channelId = uint32_t(0);
    isPublic = uint8_t(0);
    maxMember = uint16_t(0);
    propertyFlag = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_CHANNEL_PROPERTY_CHANGED::~WritePacket_S2C_CHANNEL_PROPERTY_CHANGED()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_CHANNEL_PROPERTY_CHANGED::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 8;
    n += 4;
    n += 1;
    n += 2 + (password.getLength()) * 2;
    n += 2;
    n += 1;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_CHANNEL_PROPERTY_CHANGED::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU64(p, (uint64_t)recvGameUserId);  p += 8;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU8(p, (uint8_t)isPublic);  p += 1;
    {
        const uint32_t n = password.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)password, (size_t)n * 2);
        p += n * 2;
    }
    WriteU16(p, (uint16_t)maxMember);  p += 2;
    WriteU8(p, (uint8_t)propertyFlag);  p += 1;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT  (writes)
WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT::WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    channelId = uint32_t(0);
    isPublic = uint8_t(0);
    maxMember = uint16_t(0);
    opGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT::~WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2;
    n += 4;
    n += 1;
    n += 2 + (password.getLength()) * 2;
    n += 2;
    n += 8;
    n += 2;
    for (int i = 0; i < member.size; ++i) n += member.buf[i].GetLength();
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU16(p, (uint16_t)result);  p += 2;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU8(p, (uint8_t)isPublic);  p += 1;
    {
        const uint32_t n = password.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)password, (size_t)n * 2);
        p += n * 2;
    }
    WriteU16(p, (uint16_t)maxMember);  p += 2;
    WriteU64(p, (uint64_t)opGameUserId);  p += 8;
    WriteU16(p, (uint16_t)member.size);  p += 2;
    for (int i = 0; i < member.size; ++i) {
        if (!member.buf[i].Write(p)) return false;
        p += member.buf[i].GetLength();
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_CREATE_CHANNEL_RESULT  (writes)
WritePacket_S2C_CREATE_CHANNEL_RESULT::WritePacket_S2C_CREATE_CHANNEL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    channelId = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_CREATE_CHANNEL_RESULT::~WritePacket_S2C_CREATE_CHANNEL_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_CREATE_CHANNEL_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_CREATE_CHANNEL_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU16(p, (uint16_t)result);  p += 2;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_DEACTIVATE_VOICECHAT_RESULT  (writes)
WritePacket_S2C_DEACTIVATE_VOICECHAT_RESULT::WritePacket_S2C_DEACTIVATE_VOICECHAT_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    result = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_DEACTIVATE_VOICECHAT_RESULT::~WritePacket_S2C_DEACTIVATE_VOICECHAT_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_DEACTIVATE_VOICECHAT_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_DEACTIVATE_VOICECHAT_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU32(p, (uint32_t)result);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_DESTROY_CHANNEL_RESULT  (writes)
WritePacket_S2C_DESTROY_CHANNEL_RESULT::WritePacket_S2C_DESTROY_CHANNEL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_DESTROY_CHANNEL_RESULT::~WritePacket_S2C_DESTROY_CHANNEL_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_DESTROY_CHANNEL_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 2 + (channelName.getLength()) * 2;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_DESTROY_CHANNEL_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    {
        const uint32_t n = channelName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)channelName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_GET_CHATID_RESULT  (writes)
WritePacket_S2C_GET_CHATID_RESULT::WritePacket_S2C_GET_CHATID_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_GET_CHATID_RESULT::~WritePacket_S2C_GET_CHATID_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_GET_CHATID_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2 + (chatName.getLength()) * 2;
    n += 8;
    n += 8;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_GET_CHATID_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    {
        const uint32_t n = chatName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)chatName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT  (writes)
WritePacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT::WritePacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT::~WritePacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU16(p, (uint16_t)result);  p += 2;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_GET_CHAT_SERVER_ADDR_RESULT  (writes)
WritePacket_S2C_GET_CHAT_SERVER_ADDR_RESULT::WritePacket_S2C_GET_CHAT_SERVER_ADDR_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    port = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_GET_CHAT_SERVER_ADDR_RESULT::~WritePacket_S2C_GET_CHAT_SERVER_ADDR_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_GET_CHAT_SERVER_ADDR_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2 + (ip.getLength()) * 2;
    n += 4;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_GET_CHAT_SERVER_ADDR_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    {
        const uint32_t n = ip.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)ip, (size_t)n * 2);
        p += n * 2;
    }
    WriteU32(p, (uint32_t)port);  p += 4;
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT  (writes)
WritePacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT::WritePacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    range = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT::~WritePacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 2 + Key.getLength();
    n += 2 + signature.getLength();
    n += 4;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    {
        const uint32_t n = Key.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const void*)Key, (size_t)n * 1);
        p += n * 1;
    }
    {
        const uint32_t n = signature.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const void*)signature, (size_t)n * 1);
        p += n * 1;
    }
    WriteU32(p, (uint32_t)range);  p += 4;
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_GET_USER_GAME_INFO_RESULT  (writes)
WritePacket_S2C_GET_USER_GAME_INFO_RESULT::WritePacket_S2C_GET_USER_GAME_INFO_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    gameID = uint32_t(0);
    chClass = uint32_t(0);
    chGender = uint8_t(0);
    chLevel = uint32_t(0);
    chGuild = uint32_t(0);
    chIsGMaster = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_GET_USER_GAME_INFO_RESULT::~WritePacket_S2C_GET_USER_GAME_INFO_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_GET_USER_GAME_INFO_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2;
    n += 4;
    n += 4;
    n += 1;
    n += 4;
    n += 4;
    n += 1;
    n += 2 + chGDD.getLength();
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_GET_USER_GAME_INFO_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU16(p, (uint16_t)result);  p += 2;
    WriteU32(p, (uint32_t)gameID);  p += 4;
    WriteU32(p, (uint32_t)chClass);  p += 4;
    WriteU8(p, (uint8_t)chGender);  p += 1;
    WriteU32(p, (uint32_t)chLevel);  p += 4;
    WriteU32(p, (uint32_t)chGuild);  p += 4;
    WriteU8(p, (uint8_t)chIsGMaster);  p += 1;
    {
        const uint32_t n = chGDD.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const void*)chGDD, (size_t)n * 1);
        p += n * 1;
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_GM_LOGIN_RESULT  (writes)
WritePacket_S2C_GM_LOGIN_RESULT::WritePacket_S2C_GM_LOGIN_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    gmUid = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_GM_LOGIN_RESULT::~WritePacket_S2C_GM_LOGIN_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_GM_LOGIN_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_GM_LOGIN_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_JOINED_CHANNEL  (writes)
WritePacket_S2C_JOINED_CHANNEL::WritePacket_S2C_JOINED_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    recvGameUserId = uint64_t(0);
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    clientType = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_JOINED_CHANNEL::~WritePacket_S2C_JOINED_CHANNEL()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_JOINED_CHANNEL::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 8;
    n += 4;
    n += 8;
    n += 2;
    n += 2 + (chatName.getLength()) * 2;
    n += 2 + (playncName.getLength()) * 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_JOINED_CHANNEL::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU64(p, (uint64_t)recvGameUserId);  p += 8;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU16(p, (uint16_t)clientType);  p += 2;
    {
        const uint32_t n = chatName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)chatName, (size_t)n * 2);
        p += n * 2;
    }
    {
        const uint32_t n = playncName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)playncName, (size_t)n * 2);
        p += n * 2;
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_JOIN_CHANNEL_RESULT  (writes)
WritePacket_S2C_JOIN_CHANNEL_RESULT::WritePacket_S2C_JOIN_CHANNEL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    channelId = uint32_t(0);
    isPublic = uint8_t(0);
    maxMember = uint16_t(0);
    opGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_JOIN_CHANNEL_RESULT::~WritePacket_S2C_JOIN_CHANNEL_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_JOIN_CHANNEL_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2;
    n += 4;
    n += 1;
    n += 2 + (password.getLength()) * 2;
    n += 2;
    n += 8;
    n += 2;
    for (int i = 0; i < member.size; ++i) n += member.buf[i].GetLength();
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_JOIN_CHANNEL_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU16(p, (uint16_t)result);  p += 2;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU8(p, (uint8_t)isPublic);  p += 1;
    {
        const uint32_t n = password.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)password, (size_t)n * 2);
        p += n * 2;
    }
    WriteU16(p, (uint16_t)maxMember);  p += 2;
    WriteU64(p, (uint64_t)opGameUserId);  p += 8;
    WriteU16(p, (uint16_t)member.size);  p += 2;
    for (int i = 0; i < member.size; ++i) {
        if (!member.buf[i].Write(p)) return false;
        p += member.buf[i].GetLength();
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_JOIN_OPEN_CHANNEL_RESULT  (writes)
WritePacket_S2C_JOIN_OPEN_CHANNEL_RESULT::WritePacket_S2C_JOIN_OPEN_CHANNEL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    channelId = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_JOIN_OPEN_CHANNEL_RESULT::~WritePacket_S2C_JOIN_OPEN_CHANNEL_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_JOIN_OPEN_CHANNEL_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_JOIN_OPEN_CHANNEL_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU16(p, (uint16_t)result);  p += 2;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_KICK  (writes)
WritePacket_S2C_KICK::WritePacket_S2C_KICK()
{
    _length = 0;
    _type = PACKET_ID;
    recvGameUserId = uint64_t(0);
    cause = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_KICK::~WritePacket_S2C_KICK()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_KICK::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 8;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_KICK::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU64(p, (uint64_t)recvGameUserId);  p += 8;
    WriteU16(p, (uint16_t)cause);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_LEFT_CHANNEL  (writes)
WritePacket_S2C_LEFT_CHANNEL::WritePacket_S2C_LEFT_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    recvGameUserId = uint64_t(0);
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    newOpGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_LEFT_CHANNEL::~WritePacket_S2C_LEFT_CHANNEL()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_LEFT_CHANNEL::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 8;
    n += 4;
    n += 8;
    n += 8;
    n += 2;
    for (int i = 0; i < banned.size; ++i) n += banned.buf[i].GetLength();
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_LEFT_CHANNEL::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU64(p, (uint64_t)recvGameUserId);  p += 8;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU64(p, (uint64_t)newOpGameUserId);  p += 8;
    WriteU16(p, (uint16_t)banned.size);  p += 2;
    for (int i = 0; i < banned.size; ++i) {
        if (!banned.buf[i].Write(p)) return false;
        p += banned.buf[i].GetLength();
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_LOGIN_RESULT  (writes)
WritePacket_S2C_LOGIN_RESULT::WritePacket_S2C_LOGIN_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    nextSeed = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_LOGIN_RESULT::~WritePacket_S2C_LOGIN_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_LOGIN_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_LOGIN_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU16(p, (uint16_t)result);  p += 2;
    WriteU16(p, (uint16_t)nextSeed);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_LOGIN_STATES_BY_CHATID_RESULT  (writes)
WritePacket_S2C_LOGIN_STATES_BY_CHATID_RESULT::WritePacket_S2C_LOGIN_STATES_BY_CHATID_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_LOGIN_STATES_BY_CHATID_RESULT::~WritePacket_S2C_LOGIN_STATES_BY_CHATID_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_LOGIN_STATES_BY_CHATID_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 8;
    n += 8;
    n += 2 + (chatName.getLength()) * 2;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_LOGIN_STATES_BY_CHATID_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    {
        const uint32_t n = chatName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)chatName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT  (writes)
WritePacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT::WritePacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT::~WritePacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 8;
    n += 8;
    n += 2 + (chatName.getLength()) * 2;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    {
        const uint32_t n = chatName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)chatName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_MUTE_USER_RESULT  (writes)
WritePacket_S2C_MUTE_USER_RESULT::WritePacket_S2C_MUTE_USER_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    result = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_MUTE_USER_RESULT::~WritePacket_S2C_MUTE_USER_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_MUTE_USER_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 8;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_MUTE_USER_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU32(p, (uint32_t)result);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_READY_CHATID_RESULT  (writes)
WritePacket_S2C_READY_CHATID_RESULT::WritePacket_S2C_READY_CHATID_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_READY_CHATID_RESULT::~WritePacket_S2C_READY_CHATID_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_READY_CHATID_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 8;
    n += 8;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_READY_CHATID_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_REQUEST_KICK_RESULT  (writes)
WritePacket_S2C_REQUEST_KICK_RESULT::WritePacket_S2C_REQUEST_KICK_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_REQUEST_KICK_RESULT::~WritePacket_S2C_REQUEST_KICK_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_REQUEST_KICK_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 8;
    n += 8;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_REQUEST_KICK_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT  (writes)
WritePacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT::WritePacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    matchCount = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT::~WritePacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 2;
    n += 2;
    for (int i = 0; i < channel.size; ++i) n += channel.buf[i].GetLength();
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    WriteU16(p, (uint16_t)matchCount);  p += 2;
    WriteU16(p, (uint16_t)channel.size);  p += 2;
    for (int i = 0; i < channel.size; ++i) {
        if (!channel.buf[i].Write(p)) return false;
        p += channel.buf[i].GetLength();
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_SEARCH_CHANNEL_RESULT  (writes)
WritePacket_S2C_SEARCH_CHANNEL_RESULT::WritePacket_S2C_SEARCH_CHANNEL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    matchCount = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_SEARCH_CHANNEL_RESULT::~WritePacket_S2C_SEARCH_CHANNEL_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_SEARCH_CHANNEL_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2;
    n += 2;
    for (int i = 0; i < channel.size; ++i) n += channel.buf[i].GetLength();
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_SEARCH_CHANNEL_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU16(p, (uint16_t)matchCount);  p += 2;
    WriteU16(p, (uint16_t)channel.size);  p += 2;
    for (int i = 0; i < channel.size; ++i) {
        if (!channel.buf[i].Write(p)) return false;
        p += channel.buf[i].GetLength();
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT  (writes)
WritePacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT::WritePacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    matchCount = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT::~WritePacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 8;
    n += 8;
    n += 2;
    n += 2;
    for (int i = 0; i < channel.size; ++i) n += channel.buf[i].GetLength();
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU16(p, (uint16_t)matchCount);  p += 2;
    WriteU16(p, (uint16_t)channel.size);  p += 2;
    for (int i = 0; i < channel.size; ++i) {
        if (!channel.buf[i].Write(p)) return false;
        p += channel.buf[i].GetLength();
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT  (writes)
WritePacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT::WritePacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    broadcast = uint8_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT::~WritePacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 1;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    WriteU8(p, (uint8_t)broadcast);  p += 1;
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_SPAMMER_REGIST_RESULT  (writes)
WritePacket_S2C_SPAMMER_REGIST_RESULT::WritePacket_S2C_SPAMMER_REGIST_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_SPAMMER_REGIST_RESULT::~WritePacket_S2C_SPAMMER_REGIST_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_SPAMMER_REGIST_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_SPAMMER_REGIST_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_START_VOICECHAT_RESULT  (writes)
WritePacket_S2C_START_VOICECHAT_RESULT::WritePacket_S2C_START_VOICECHAT_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    result = uint32_t(0);
    rendezvousServerPort = uint16_t(0);
    relayServerPort = uint16_t(0);
    roomId = uint32_t(0);
    srcId = uint32_t(0);
    mute = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_START_VOICECHAT_RESULT::~WritePacket_S2C_START_VOICECHAT_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_START_VOICECHAT_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 4;
    n += 2 + rendezvousServerAddr.getLength();
    n += 2;
    n += 2 + relayServerAddr.getLength();
    n += 2;
    n += 2 + authKey.getLength();
    n += 4;
    n += 4;
    n += 1;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_START_VOICECHAT_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU32(p, (uint32_t)result);  p += 4;
    {
        const uint32_t n = rendezvousServerAddr.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const char*)rendezvousServerAddr, (size_t)n * 1);
        p += n * 1;
    }
    WriteU16(p, (uint16_t)rendezvousServerPort);  p += 2;
    {
        const uint32_t n = relayServerAddr.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const char*)relayServerAddr, (size_t)n * 1);
        p += n * 1;
    }
    WriteU16(p, (uint16_t)relayServerPort);  p += 2;
    {
        const uint32_t n = authKey.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const char*)authKey, (size_t)n * 1);
        p += n * 1;
    }
    WriteU32(p, (uint32_t)roomId);  p += 4;
    WriteU32(p, (uint32_t)srcId);  p += 4;
    WriteU8(p, (uint8_t)mute);  p += 1;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_STOP_VOICECHAT_RESULT  (writes)
WritePacket_S2C_STOP_VOICECHAT_RESULT::WritePacket_S2C_STOP_VOICECHAT_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    result = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_STOP_VOICECHAT_RESULT::~WritePacket_S2C_STOP_VOICECHAT_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_STOP_VOICECHAT_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_STOP_VOICECHAT_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU32(p, (uint32_t)result);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_UNBAN_FROM_CHANNEL_RESULT  (writes)
WritePacket_S2C_UNBAN_FROM_CHANNEL_RESULT::WritePacket_S2C_UNBAN_FROM_CHANNEL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_UNBAN_FROM_CHANNEL_RESULT::~WritePacket_S2C_UNBAN_FROM_CHANNEL_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_UNBAN_FROM_CHANNEL_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_UNBAN_FROM_CHANNEL_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_UNMUTE_USER_RESULT  (writes)
WritePacket_S2C_UNMUTE_USER_RESULT::WritePacket_S2C_UNMUTE_USER_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    result = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_UNMUTE_USER_RESULT::~WritePacket_S2C_UNMUTE_USER_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_UNMUTE_USER_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 8;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_UNMUTE_USER_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU32(p, (uint32_t)result);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_USER_MUTED  (writes)
WritePacket_S2C_USER_MUTED::WritePacket_S2C_USER_MUTED()
{
    _length = 0;
    _type = PACKET_ID;
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_USER_MUTED::~WritePacket_S2C_USER_MUTED()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_USER_MUTED::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_USER_MUTED::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_USER_UNMUTED  (writes)
WritePacket_S2C_USER_UNMUTED::WritePacket_S2C_USER_UNMUTED()
{
    _length = 0;
    _type = PACKET_ID;
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_USER_UNMUTED::~WritePacket_S2C_USER_UNMUTED()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_USER_UNMUTED::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_USER_UNMUTED::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_VERSION_INFO_RESULT  (writes)
WritePacket_S2C_VERSION_INFO_RESULT::WritePacket_S2C_VERSION_INFO_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_VERSION_INFO_RESULT::~WritePacket_S2C_VERSION_INFO_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_VERSION_INFO_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_VERSION_INFO_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU16(p, (uint16_t)result);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_VOICECHAT_ACTIVATED  (writes)
WritePacket_S2C_VOICECHAT_ACTIVATED::WritePacket_S2C_VOICECHAT_ACTIVATED()
{
    _length = 0;
    _type = PACKET_ID;
    channelId = uint32_t(0);
    transportType = uint8_t(0);
    maxSpeaker = uint32_t(0);
    muteType = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_VOICECHAT_ACTIVATED::~WritePacket_S2C_VOICECHAT_ACTIVATED()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_VOICECHAT_ACTIVATED::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 1;
    n += 4;
    n += 1;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_VOICECHAT_ACTIVATED::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU8(p, (uint8_t)transportType);  p += 1;
    WriteU32(p, (uint32_t)maxSpeaker);  p += 4;
    WriteU8(p, (uint8_t)muteType);  p += 1;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_VOICECHAT_DEACTIVATED  (writes)
WritePacket_S2C_VOICECHAT_DEACTIVATED::WritePacket_S2C_VOICECHAT_DEACTIVATED()
{
    _length = 0;
    _type = PACKET_ID;
    channelId = uint32_t(0);
    cause = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_VOICECHAT_DEACTIVATED::~WritePacket_S2C_VOICECHAT_DEACTIVATED()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_VOICECHAT_DEACTIVATED::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_VOICECHAT_DEACTIVATED::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU16(p, (uint16_t)cause);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_VOICECHAT_PROPERTY_CHANGED  (writes)
WritePacket_S2C_VOICECHAT_PROPERTY_CHANGED::WritePacket_S2C_VOICECHAT_PROPERTY_CHANGED()
{
    _length = 0;
    _type = PACKET_ID;
    channelId = uint32_t(0);
    maxSpeaker = uint32_t(0);
    muteType = uint8_t(0);
    propertyFlag = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_VOICECHAT_PROPERTY_CHANGED::~WritePacket_S2C_VOICECHAT_PROPERTY_CHANGED()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_VOICECHAT_PROPERTY_CHANGED::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    n += 1;
    n += 1;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_VOICECHAT_PROPERTY_CHANGED::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU32(p, (uint32_t)maxSpeaker);  p += 4;
    WriteU8(p, (uint8_t)muteType);  p += 1;
    WriteU8(p, (uint8_t)propertyFlag);  p += 1;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_VOICECHAT_STARTED  (writes)
WritePacket_S2C_VOICECHAT_STARTED::WritePacket_S2C_VOICECHAT_STARTED()
{
    _length = 0;
    _type = PACKET_ID;
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    srcId = uint32_t(0);
    mute = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_VOICECHAT_STARTED::~WritePacket_S2C_VOICECHAT_STARTED()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_VOICECHAT_STARTED::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 8;
    n += 4;
    n += 1;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_VOICECHAT_STARTED::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU32(p, (uint32_t)srcId);  p += 4;
    WriteU8(p, (uint8_t)mute);  p += 1;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_S2C_VOICECHAT_STOPPED  (writes)
WritePacket_S2C_VOICECHAT_STOPPED::WritePacket_S2C_VOICECHAT_STOPPED()
{
    _length = 0;
    _type = PACKET_ID;
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_S2C_VOICECHAT_STOPPED::~WritePacket_S2C_VOICECHAT_STOPPED()
{
    // raw pointer fields are not owned
}

int WritePacket_S2C_VOICECHAT_STOPPED::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_S2C_VOICECHAT_STOPPED::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_A2G_AUTHENTICATE_GUILD  (writes)
WritePacket_A2G_AUTHENTICATE_GUILD::WritePacket_A2G_AUTHENTICATE_GUILD()
{
    _length = 0;
    _type = PACKET_ID;
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    cause = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_A2G_AUTHENTICATE_GUILD::~WritePacket_A2G_AUTHENTICATE_GUILD()
{
    // raw pointer fields are not owned
}

int WritePacket_A2G_AUTHENTICATE_GUILD::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2 + (channelName.getLength()) * 2;
    n += 8;
    n += 8;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_A2G_AUTHENTICATE_GUILD::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    {
        const uint32_t n = channelName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)channelName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU32(p, (uint32_t)cause);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_A2G_AUTHENTICATE_USER  (writes)
WritePacket_A2G_AUTHENTICATE_USER::WritePacket_A2G_AUTHENTICATE_USER()
{
    _length = 0;
    _type = PACKET_ID;
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    cause = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_A2G_AUTHENTICATE_USER::~WritePacket_A2G_AUTHENTICATE_USER()
{
    // raw pointer fields are not owned
}

int WritePacket_A2G_AUTHENTICATE_USER::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2 + (characterName.getLength()) * 2;
    n += 8;
    n += 8;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_A2G_AUTHENTICATE_USER::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    {
        const uint32_t n = characterName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)characterName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU32(p, (uint32_t)cause);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_A2G_PROTOCOL_VERSION  (writes)
WritePacket_A2G_PROTOCOL_VERSION::WritePacket_A2G_PROTOCOL_VERSION()
{
    _length = 0;
    _type = PACKET_ID;
    protocolVersion = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_A2G_PROTOCOL_VERSION::~WritePacket_A2G_PROTOCOL_VERSION()
{
    // raw pointer fields are not owned
}

int WritePacket_A2G_PROTOCOL_VERSION::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_A2G_PROTOCOL_VERSION::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)protocolVersion);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_A2M_GET_RUN_TIME_INFO_RESULT  (writes)
WritePacket_A2M_GET_RUN_TIME_INFO_RESULT::WritePacket_A2M_GET_RUN_TIME_INFO_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint16_t(0);
    result = uint16_t(0);
    subWCRev = uint32_t(0);
    tickCount = uint32_t(0);
    time = int64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_A2M_GET_RUN_TIME_INFO_RESULT::~WritePacket_A2M_GET_RUN_TIME_INFO_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_A2M_GET_RUN_TIME_INFO_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 2;
    n += 4;
    n += 4;
    n += 8;
    n += 2;
    for (int i = 0; i < info.size; ++i) n += info.buf[i].GetLength();
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_A2M_GET_RUN_TIME_INFO_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)msgIndex);  p += 2;
    WriteU16(p, (uint16_t)result);  p += 2;
    WriteU32(p, (uint32_t)subWCRev);  p += 4;
    WriteU32(p, (uint32_t)tickCount);  p += 4;
    WriteU64(p, (uint64_t)time);  p += 8;
    WriteU16(p, (uint16_t)info.size);  p += 2;
    for (int i = 0; i < info.size; ++i) {
        if (!info.buf[i].Write(p)) return false;
        p += info.buf[i].GetLength();
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- ReadPacket_C2S_ACTIVATE_VOICECHAT  (reads)
ReadPacket_C2S_ACTIVATE_VOICECHAT::ReadPacket_C2S_ACTIVATE_VOICECHAT()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    transportType = uint8_t(0);
    maxSpeaker = uint32_t(0);
    muteType = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_ACTIVATE_VOICECHAT::~ReadPacket_C2S_ACTIVATE_VOICECHAT()
{
}

bool ReadPacket_C2S_ACTIVATE_VOICECHAT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    transportType = (uint8_t)ReadU8(p);  p += 1;
    if (p + 4 > end) return false;
    maxSpeaker = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    muteType = (uint8_t)ReadU8(p);  p += 1;
    return true;
}

// ---- ReadPacket_C2S_BAN_FROM_CHANNEL  (reads)
ReadPacket_C2S_BAN_FROM_CHANNEL::ReadPacket_C2S_BAN_FROM_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelId = uint32_t(0);
    bannedGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_BAN_FROM_CHANNEL::~ReadPacket_C2S_BAN_FROM_CHANNEL()
{
}

bool ReadPacket_C2S_BAN_FROM_CHANNEL::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    bannedGameUserId = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ---- ReadPacket_C2S_BLOCK_USER_BY_GM  (reads)
ReadPacket_C2S_BLOCK_USER_BY_GM::ReadPacket_C2S_BLOCK_USER_BY_GM()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelName = nullptr;
    blockingTime = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_BLOCK_USER_BY_GM::~ReadPacket_C2S_BLOCK_USER_BY_GM()
{
    delete[] channelName;
    channelName = nullptr;
}

bool ReadPacket_C2S_BLOCK_USER_BY_GM::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_channelName = ReadU16(p);  p += 2;
        if ((size_t)n_channelName * 2 > (size_t)(end - p)) return false;
        delete[] channelName;  channelName = nullptr;
        channelName = new wchar_t[(size_t)n_channelName + 1];
        if (!channelName) return false;
        wmemset(channelName, 0, (size_t)n_channelName + 1);
        if (n_channelName) memcpy(channelName, p, (size_t)n_channelName * 2);
        p += (size_t)n_channelName * 2;
    }
    if (p + 4 > end) return false;
    blockingTime = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR  (reads)
ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR::ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelId = uint32_t(0);
    newOpGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR::~ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR()
{
}

bool ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    newOpGameUserId = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ---- ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM  (reads)
ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM::ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    channelName = nullptr;
    newOpGameServerId = uint64_t(0);
    newOpGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM::~ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM()
{
    delete[] channelName;
    channelName = nullptr;
}

bool ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    {
        if (p + 2 > end) return false;
        const uint16_t n_channelName = ReadU16(p);  p += 2;
        if ((size_t)n_channelName * 2 > (size_t)(end - p)) return false;
        delete[] channelName;  channelName = nullptr;
        channelName = new wchar_t[(size_t)n_channelName + 1];
        if (!channelName) return false;
        wmemset(channelName, 0, (size_t)n_channelName + 1);
        if (n_channelName) memcpy(channelName, p, (size_t)n_channelName * 2);
        p += (size_t)n_channelName * 2;
    }
    if (p + 8 > end) return false;
    newOpGameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    newOpGameUserId = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ---- ReadPacket_C2S_CHANGE_CHANNEL_PROPERTY  (reads)
ReadPacket_C2S_CHANGE_CHANNEL_PROPERTY::ReadPacket_C2S_CHANGE_CHANNEL_PROPERTY()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelId = uint32_t(0);
    isPublic = uint8_t(0);
    password = nullptr;
    maxMember = uint16_t(0);
    propertyFlag = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_CHANGE_CHANNEL_PROPERTY::~ReadPacket_C2S_CHANGE_CHANNEL_PROPERTY()
{
    delete[] password;
    password = nullptr;
}

bool ReadPacket_C2S_CHANGE_CHANNEL_PROPERTY::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    isPublic = (uint8_t)ReadU8(p);  p += 1;
    {
        if (p + 2 > end) return false;
        const uint16_t n_password = ReadU16(p);  p += 2;
        if ((size_t)n_password * 2 > (size_t)(end - p)) return false;
        delete[] password;  password = nullptr;
        password = new wchar_t[(size_t)n_password + 1];
        if (!password) return false;
        wmemset(password, 0, (size_t)n_password + 1);
        if (n_password) memcpy(password, p, (size_t)n_password * 2);
        p += (size_t)n_password * 2;
    }
    if (p + 2 > end) return false;
    maxMember = (uint16_t)ReadU16(p);  p += 2;
    if (p + 1 > end) return false;
    propertyFlag = (uint8_t)ReadU8(p);  p += 1;
    return true;
}

// ---- ReadPacket_C2S_CHANGE_VOICECHAT_PROPERTY  (reads)
ReadPacket_C2S_CHANGE_VOICECHAT_PROPERTY::ReadPacket_C2S_CHANGE_VOICECHAT_PROPERTY()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    maxSpeaker = uint32_t(0);
    muteType = uint8_t(0);
    propertyFlag = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_CHANGE_VOICECHAT_PROPERTY::~ReadPacket_C2S_CHANGE_VOICECHAT_PROPERTY()
{
}

bool ReadPacket_C2S_CHANGE_VOICECHAT_PROPERTY::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    maxSpeaker = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    muteType = (uint8_t)ReadU8(p);  p += 1;
    if (p + 1 > end) return false;
    propertyFlag = (uint8_t)ReadU8(p);  p += 1;
    return true;
}

// ---- ReadPacket_C2S_CHANNEL_CHATTING  (reads)
ReadPacket_C2S_CHANNEL_CHATTING::ReadPacket_C2S_CHANNEL_CHATTING()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelId = uint32_t(0);
    messageType = uint8_t(0);
    text = nullptr;
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_CHANNEL_CHATTING::~ReadPacket_C2S_CHANNEL_CHATTING()
{
    delete[] text;
    text = nullptr;
}

bool ReadPacket_C2S_CHANNEL_CHATTING::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    messageType = (uint8_t)ReadU8(p);  p += 1;
    {
        if (p + 2 > end) return false;
        const uint16_t n_text = ReadU16(p);  p += 2;
        if ((size_t)n_text * 2 > (size_t)(end - p)) return false;
        delete[] text;  text = nullptr;
        text = new wchar_t[(size_t)n_text + 1];
        if (!text) return false;
        wmemset(text, 0, (size_t)n_text + 1);
        if (n_text) memcpy(text, p, (size_t)n_text * 2);
        p += (size_t)n_text * 2;
    }
    return true;
}

// ---- ReadPacket_C2S_CHANNEL_CHATTING_BY_GM  (reads)
ReadPacket_C2S_CHANNEL_CHATTING_BY_GM::ReadPacket_C2S_CHANNEL_CHATTING_BY_GM()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    gmUid = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelName = nullptr;
    text = nullptr;
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_CHANNEL_CHATTING_BY_GM::~ReadPacket_C2S_CHANNEL_CHATTING_BY_GM()
{
    delete[] channelName;
    channelName = nullptr;
    delete[] text;
    text = nullptr;
}

bool ReadPacket_C2S_CHANNEL_CHATTING_BY_GM::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_channelName = ReadU16(p);  p += 2;
        if ((size_t)n_channelName * 2 > (size_t)(end - p)) return false;
        delete[] channelName;  channelName = nullptr;
        channelName = new wchar_t[(size_t)n_channelName + 1];
        if (!channelName) return false;
        wmemset(channelName, 0, (size_t)n_channelName + 1);
        if (n_channelName) memcpy(channelName, p, (size_t)n_channelName * 2);
        p += (size_t)n_channelName * 2;
    }
    {
        if (p + 2 > end) return false;
        const uint16_t n_text = ReadU16(p);  p += 2;
        if ((size_t)n_text * 2 > (size_t)(end - p)) return false;
        delete[] text;  text = nullptr;
        text = new wchar_t[(size_t)n_text + 1];
        if (!text) return false;
        wmemset(text, 0, (size_t)n_text + 1);
        if (n_text) memcpy(text, p, (size_t)n_text * 2);
        p += (size_t)n_text * 2;
    }
    return true;
}

// ---- ReadPacket_C2S_CHANNEL_CHATTING_EX  (reads)
ReadPacket_C2S_CHANNEL_CHATTING_EX::ReadPacket_C2S_CHANNEL_CHATTING_EX()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelId = uint32_t(0);
    messageType = uint8_t(0);
    actorZoneId = uint64_t(0);
    actorZoneUid = uint64_t(0);
    actorLocationXYZ = nullptr;
    text = nullptr;
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_CHANNEL_CHATTING_EX::~ReadPacket_C2S_CHANNEL_CHATTING_EX()
{
    delete[] actorLocationXYZ;
    actorLocationXYZ = nullptr;
    delete[] text;
    text = nullptr;
}

bool ReadPacket_C2S_CHANNEL_CHATTING_EX::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    messageType = (uint8_t)ReadU8(p);  p += 1;
    if (p + 8 > end) return false;
    actorZoneId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    actorZoneUid = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_actorLocationXYZ = ReadU16(p);  p += 2;
        if ((size_t)n_actorLocationXYZ * 2 > (size_t)(end - p)) return false;
        delete[] actorLocationXYZ;  actorLocationXYZ = nullptr;
        actorLocationXYZ = new wchar_t[(size_t)n_actorLocationXYZ + 1];
        if (!actorLocationXYZ) return false;
        wmemset(actorLocationXYZ, 0, (size_t)n_actorLocationXYZ + 1);
        if (n_actorLocationXYZ) memcpy(actorLocationXYZ, p, (size_t)n_actorLocationXYZ * 2);
        p += (size_t)n_actorLocationXYZ * 2;
    }
    {
        if (p + 2 > end) return false;
        const uint16_t n_text = ReadU16(p);  p += 2;
        if ((size_t)n_text * 2 > (size_t)(end - p)) return false;
        delete[] text;  text = nullptr;
        text = new wchar_t[(size_t)n_text + 1];
        if (!text) return false;
        wmemset(text, 0, (size_t)n_text + 1);
        if (n_text) memcpy(text, p, (size_t)n_text * 2);
        p += (size_t)n_text * 2;
    }
    return true;
}

// ---- ReadPacket_C2S_CREATE_AND_JOIN_CHANNEL  (reads)
ReadPacket_C2S_CREATE_AND_JOIN_CHANNEL::ReadPacket_C2S_CREATE_AND_JOIN_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelName = nullptr;
    isPublic = uint8_t(0);
    isVoice = uint8_t(0);
    isGuild = uint8_t(0);
    race = uint32_t(0);
    password = nullptr;
    maxMember = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_CREATE_AND_JOIN_CHANNEL::~ReadPacket_C2S_CREATE_AND_JOIN_CHANNEL()
{
    delete[] channelName;
    channelName = nullptr;
    delete[] password;
    password = nullptr;
}

bool ReadPacket_C2S_CREATE_AND_JOIN_CHANNEL::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_channelName = ReadU16(p);  p += 2;
        if ((size_t)n_channelName * 2 > (size_t)(end - p)) return false;
        delete[] channelName;  channelName = nullptr;
        channelName = new wchar_t[(size_t)n_channelName + 1];
        if (!channelName) return false;
        wmemset(channelName, 0, (size_t)n_channelName + 1);
        if (n_channelName) memcpy(channelName, p, (size_t)n_channelName * 2);
        p += (size_t)n_channelName * 2;
    }
    if (p + 1 > end) return false;
    isPublic = (uint8_t)ReadU8(p);  p += 1;
    if (p + 1 > end) return false;
    isVoice = (uint8_t)ReadU8(p);  p += 1;
    if (p + 1 > end) return false;
    isGuild = (uint8_t)ReadU8(p);  p += 1;
    if (p + 4 > end) return false;
    race = (uint32_t)ReadU32(p);  p += 4;
    {
        if (p + 2 > end) return false;
        const uint16_t n_password = ReadU16(p);  p += 2;
        if ((size_t)n_password * 2 > (size_t)(end - p)) return false;
        delete[] password;  password = nullptr;
        password = new wchar_t[(size_t)n_password + 1];
        if (!password) return false;
        wmemset(password, 0, (size_t)n_password + 1);
        if (n_password) memcpy(password, p, (size_t)n_password * 2);
        p += (size_t)n_password * 2;
    }
    if (p + 2 > end) return false;
    maxMember = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_C2S_CREATE_CHANNEL  (reads)
ReadPacket_C2S_CREATE_CHANNEL::ReadPacket_C2S_CREATE_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelName = nullptr;
    isPublic = uint8_t(0);
    isVoice = uint8_t(0);
    isGuild = uint8_t(0);
    race = uint32_t(0);
    password = nullptr;
    maxMember = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_CREATE_CHANNEL::~ReadPacket_C2S_CREATE_CHANNEL()
{
    delete[] channelName;
    channelName = nullptr;
    delete[] password;
    password = nullptr;
}

bool ReadPacket_C2S_CREATE_CHANNEL::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_channelName = ReadU16(p);  p += 2;
        if ((size_t)n_channelName * 2 > (size_t)(end - p)) return false;
        delete[] channelName;  channelName = nullptr;
        channelName = new wchar_t[(size_t)n_channelName + 1];
        if (!channelName) return false;
        wmemset(channelName, 0, (size_t)n_channelName + 1);
        if (n_channelName) memcpy(channelName, p, (size_t)n_channelName * 2);
        p += (size_t)n_channelName * 2;
    }
    if (p + 1 > end) return false;
    isPublic = (uint8_t)ReadU8(p);  p += 1;
    if (p + 1 > end) return false;
    isVoice = (uint8_t)ReadU8(p);  p += 1;
    if (p + 1 > end) return false;
    isGuild = (uint8_t)ReadU8(p);  p += 1;
    if (p + 4 > end) return false;
    race = (uint32_t)ReadU32(p);  p += 4;
    {
        if (p + 2 > end) return false;
        const uint16_t n_password = ReadU16(p);  p += 2;
        if ((size_t)n_password * 2 > (size_t)(end - p)) return false;
        delete[] password;  password = nullptr;
        password = new wchar_t[(size_t)n_password + 1];
        if (!password) return false;
        wmemset(password, 0, (size_t)n_password + 1);
        if (n_password) memcpy(password, p, (size_t)n_password * 2);
        p += (size_t)n_password * 2;
    }
    if (p + 2 > end) return false;
    maxMember = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_C2S_DEACTIVATE_VOICECHAT  (reads)
ReadPacket_C2S_DEACTIVATE_VOICECHAT::ReadPacket_C2S_DEACTIVATE_VOICECHAT()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_DEACTIVATE_VOICECHAT::~ReadPacket_C2S_DEACTIVATE_VOICECHAT()
{
}

bool ReadPacket_C2S_DEACTIVATE_VOICECHAT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_C2S_DESTROY_CHANNEL  (reads)
ReadPacket_C2S_DESTROY_CHANNEL::ReadPacket_C2S_DESTROY_CHANNEL()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    channelName = nullptr;
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_DESTROY_CHANNEL::~ReadPacket_C2S_DESTROY_CHANNEL()
{
    delete[] channelName;
    channelName = nullptr;
}

bool ReadPacket_C2S_DESTROY_CHANNEL::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    {
        if (p + 2 > end) return false;
        const uint16_t n_channelName = ReadU16(p);  p += 2;
        if ((size_t)n_channelName * 2 > (size_t)(end - p)) return false;
        delete[] channelName;  channelName = nullptr;
        channelName = new wchar_t[(size_t)n_channelName + 1];
        if (!channelName) return false;
        wmemset(channelName, 0, (size_t)n_channelName + 1);
        if (n_channelName) memcpy(channelName, p, (size_t)n_channelName * 2);
        p += (size_t)n_channelName * 2;
    }
    return true;
}

// ---- ReadPacket_C2S_GET_CHANNEL_BANNED_MEMBER  (reads)
ReadPacket_C2S_GET_CHANNEL_BANNED_MEMBER::ReadPacket_C2S_GET_CHANNEL_BANNED_MEMBER()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelId = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_GET_CHANNEL_BANNED_MEMBER::~ReadPacket_C2S_GET_CHANNEL_BANNED_MEMBER()
{
}

bool ReadPacket_C2S_GET_CHANNEL_BANNED_MEMBER::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_C2S_GET_CHANNEL_MEMBER  (reads)
ReadPacket_C2S_GET_CHANNEL_MEMBER::ReadPacket_C2S_GET_CHANNEL_MEMBER()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelId = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_GET_CHANNEL_MEMBER::~ReadPacket_C2S_GET_CHANNEL_MEMBER()
{
}

bool ReadPacket_C2S_GET_CHANNEL_MEMBER::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_C2S_GET_CHATID  (reads)
ReadPacket_C2S_GET_CHATID::ReadPacket_C2S_GET_CHATID()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    chatName = nullptr;
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_GET_CHATID::~ReadPacket_C2S_GET_CHATID()
{
    delete[] chatName;
    chatName = nullptr;
}

bool ReadPacket_C2S_GET_CHATID::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        delete[] chatName;  chatName = nullptr;
        chatName = new wchar_t[(size_t)n_chatName + 1];
        if (!chatName) return false;
        wmemset(chatName, 0, (size_t)n_chatName + 1);
        if (n_chatName) memcpy(chatName, p, (size_t)n_chatName * 2);
        p += (size_t)n_chatName * 2;
    }
    return true;
}

// ---- ReadPacket_C2S_GET_CHAT_ID_FROM_GLOBAL  (reads)
ReadPacket_C2S_GET_CHAT_ID_FROM_GLOBAL::ReadPacket_C2S_GET_CHAT_ID_FROM_GLOBAL()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerID = uint64_t(0);
    gameUserID = uint64_t(0);
    chatName = nullptr;
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_GET_CHAT_ID_FROM_GLOBAL::~ReadPacket_C2S_GET_CHAT_ID_FROM_GLOBAL()
{
    delete[] chatName;
    chatName = nullptr;
}

bool ReadPacket_C2S_GET_CHAT_ID_FROM_GLOBAL::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerID = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserID = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        delete[] chatName;  chatName = nullptr;
        chatName = new wchar_t[(size_t)n_chatName + 1];
        if (!chatName) return false;
        wmemset(chatName, 0, (size_t)n_chatName + 1);
        if (n_chatName) memcpy(chatName, p, (size_t)n_chatName * 2);
        p += (size_t)n_chatName * 2;
    }
    return true;
}

// ---- ReadPacket_C2S_GET_CHAT_SERVER_ADDR  (reads)
ReadPacket_C2S_GET_CHAT_SERVER_ADDR::ReadPacket_C2S_GET_CHAT_SERVER_ADDR()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameID = uint32_t(0);
    gameServerID = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_GET_CHAT_SERVER_ADDR::~ReadPacket_C2S_GET_CHAT_SERVER_ADDR()
{
}

bool ReadPacket_C2S_GET_CHAT_SERVER_ADDR::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gameID = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerID = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ---- ReadPacket_C2S_GET_SIGNATURE_KEY_RANGE  (reads)
ReadPacket_C2S_GET_SIGNATURE_KEY_RANGE::ReadPacket_C2S_GET_SIGNATURE_KEY_RANGE()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_GET_SIGNATURE_KEY_RANGE::~ReadPacket_C2S_GET_SIGNATURE_KEY_RANGE()
{
}

bool ReadPacket_C2S_GET_SIGNATURE_KEY_RANGE::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_C2S_GET_USER_GAME_INFO  (reads)
ReadPacket_C2S_GET_USER_GAME_INFO::ReadPacket_C2S_GET_USER_GAME_INFO()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_GET_USER_GAME_INFO::~ReadPacket_C2S_GET_USER_GAME_INFO()
{
}

bool ReadPacket_C2S_GET_USER_GAME_INFO::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ---- ReadPacket_C2S_GM_LOGIN  (reads)
ReadPacket_C2S_GM_LOGIN::ReadPacket_C2S_GM_LOGIN()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_GM_LOGIN::~ReadPacket_C2S_GM_LOGIN()
{
}

bool ReadPacket_C2S_GM_LOGIN::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_C2S_JOIN_CHANNEL  (reads)
ReadPacket_C2S_JOIN_CHANNEL::ReadPacket_C2S_JOIN_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelName = nullptr;
    password = nullptr;
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_JOIN_CHANNEL::~ReadPacket_C2S_JOIN_CHANNEL()
{
    delete[] channelName;
    channelName = nullptr;
    delete[] password;
    password = nullptr;
}

bool ReadPacket_C2S_JOIN_CHANNEL::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_channelName = ReadU16(p);  p += 2;
        if ((size_t)n_channelName * 2 > (size_t)(end - p)) return false;
        delete[] channelName;  channelName = nullptr;
        channelName = new wchar_t[(size_t)n_channelName + 1];
        if (!channelName) return false;
        wmemset(channelName, 0, (size_t)n_channelName + 1);
        if (n_channelName) memcpy(channelName, p, (size_t)n_channelName * 2);
        p += (size_t)n_channelName * 2;
    }
    {
        if (p + 2 > end) return false;
        const uint16_t n_password = ReadU16(p);  p += 2;
        if ((size_t)n_password * 2 > (size_t)(end - p)) return false;
        delete[] password;  password = nullptr;
        password = new wchar_t[(size_t)n_password + 1];
        if (!password) return false;
        wmemset(password, 0, (size_t)n_password + 1);
        if (n_password) memcpy(password, p, (size_t)n_password * 2);
        p += (size_t)n_password * 2;
    }
    return true;
}

// ---- ReadPacket_C2S_JOIN_OPEN_CHANNEL  (reads)
ReadPacket_C2S_JOIN_OPEN_CHANNEL::ReadPacket_C2S_JOIN_OPEN_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelName = nullptr;
    race = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_JOIN_OPEN_CHANNEL::~ReadPacket_C2S_JOIN_OPEN_CHANNEL()
{
    delete[] channelName;
    channelName = nullptr;
}

bool ReadPacket_C2S_JOIN_OPEN_CHANNEL::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_channelName = ReadU16(p);  p += 2;
        if ((size_t)n_channelName * 2 > (size_t)(end - p)) return false;
        delete[] channelName;  channelName = nullptr;
        channelName = new wchar_t[(size_t)n_channelName + 1];
        if (!channelName) return false;
        wmemset(channelName, 0, (size_t)n_channelName + 1);
        if (n_channelName) memcpy(channelName, p, (size_t)n_channelName * 2);
        p += (size_t)n_channelName * 2;
    }
    if (p + 4 > end) return false;
    race = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_C2S_KEEP_ALIVE  (reads)
ReadPacket_C2S_KEEP_ALIVE::ReadPacket_C2S_KEEP_ALIVE()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_KEEP_ALIVE::~ReadPacket_C2S_KEEP_ALIVE()
{
}

bool ReadPacket_C2S_KEEP_ALIVE::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ---- ReadPacket_C2S_LEAVE_CHANNEL  (reads)
ReadPacket_C2S_LEAVE_CHANNEL::ReadPacket_C2S_LEAVE_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelId = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_LEAVE_CHANNEL::~ReadPacket_C2S_LEAVE_CHANNEL()
{
}

bool ReadPacket_C2S_LEAVE_CHANNEL::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_C2S_LOGIN_STATES_BY_CHATID  (reads)
ReadPacket_C2S_LOGIN_STATES_BY_CHATID::ReadPacket_C2S_LOGIN_STATES_BY_CHATID()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_LOGIN_STATES_BY_CHATID::~ReadPacket_C2S_LOGIN_STATES_BY_CHATID()
{
}

bool ReadPacket_C2S_LOGIN_STATES_BY_CHATID::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ---- ReadPacket_C2S_LOGIN_STATES_BY_CHATNAME  (reads)
ReadPacket_C2S_LOGIN_STATES_BY_CHATNAME::ReadPacket_C2S_LOGIN_STATES_BY_CHATNAME()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    chatName = nullptr;
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_LOGIN_STATES_BY_CHATNAME::~ReadPacket_C2S_LOGIN_STATES_BY_CHATNAME()
{
    delete[] chatName;
    chatName = nullptr;
}

bool ReadPacket_C2S_LOGIN_STATES_BY_CHATNAME::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        delete[] chatName;  chatName = nullptr;
        chatName = new wchar_t[(size_t)n_chatName + 1];
        if (!chatName) return false;
        wmemset(chatName, 0, (size_t)n_chatName + 1);
        if (n_chatName) memcpy(chatName, p, (size_t)n_chatName * 2);
        p += (size_t)n_chatName * 2;
    }
    return true;
}

// ---- ReadPacket_C2S_MUTE_USER  (reads)
ReadPacket_C2S_MUTE_USER::ReadPacket_C2S_MUTE_USER()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_MUTE_USER::~ReadPacket_C2S_MUTE_USER()
{
}

bool ReadPacket_C2S_MUTE_USER::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ---- ReadPacket_C2S_NP_LOGIN  (reads)
ReadPacket_C2S_NP_LOGIN::ReadPacket_C2S_NP_LOGIN()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameName = nullptr;
    gameID = uint32_t(0);
    gameServerID = uint64_t(0);
    gameUserID = uint64_t(0);
    chatName = nullptr;
    playncName = nullptr;
    clientType = uint16_t(0);
    authnToken = nullptr;
    clientIp = nullptr;
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_NP_LOGIN::~ReadPacket_C2S_NP_LOGIN()
{
    delete[] gameName;
    gameName = nullptr;
    delete[] chatName;
    chatName = nullptr;
    delete[] playncName;
    playncName = nullptr;
    delete[] authnToken;
    authnToken = nullptr;
    delete[] clientIp;
    clientIp = nullptr;
}

bool ReadPacket_C2S_NP_LOGIN::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    {
        if (p + 2 > end) return false;
        const uint16_t n_gameName = ReadU16(p);  p += 2;
        if ((size_t)n_gameName * 2 > (size_t)(end - p)) return false;
        delete[] gameName;  gameName = nullptr;
        gameName = new wchar_t[(size_t)n_gameName + 1];
        if (!gameName) return false;
        wmemset(gameName, 0, (size_t)n_gameName + 1);
        if (n_gameName) memcpy(gameName, p, (size_t)n_gameName * 2);
        p += (size_t)n_gameName * 2;
    }
    if (p + 4 > end) return false;
    gameID = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerID = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserID = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        delete[] chatName;  chatName = nullptr;
        chatName = new wchar_t[(size_t)n_chatName + 1];
        if (!chatName) return false;
        wmemset(chatName, 0, (size_t)n_chatName + 1);
        if (n_chatName) memcpy(chatName, p, (size_t)n_chatName * 2);
        p += (size_t)n_chatName * 2;
    }
    {
        if (p + 2 > end) return false;
        const uint16_t n_playncName = ReadU16(p);  p += 2;
        if ((size_t)n_playncName * 2 > (size_t)(end - p)) return false;
        delete[] playncName;  playncName = nullptr;
        playncName = new wchar_t[(size_t)n_playncName + 1];
        if (!playncName) return false;
        wmemset(playncName, 0, (size_t)n_playncName + 1);
        if (n_playncName) memcpy(playncName, p, (size_t)n_playncName * 2);
        p += (size_t)n_playncName * 2;
    }
    if (p + 2 > end) return false;
    clientType = (uint16_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_authnToken = ReadU16(p);  p += 2;
        if ((size_t)n_authnToken * 1 > (size_t)(end - p)) return false;
        delete[] authnToken;  authnToken = nullptr;
        authnToken = new char[(size_t)n_authnToken + 1];
        if (!authnToken) return false;
        memset(authnToken, 0, (size_t)n_authnToken + 1);
        if (n_authnToken) memcpy(authnToken, p, (size_t)n_authnToken * 1);
        p += (size_t)n_authnToken * 1;
    }
    {
        if (p + 2 > end) return false;
        const uint16_t n_clientIp = ReadU16(p);  p += 2;
        if ((size_t)n_clientIp * 1 > (size_t)(end - p)) return false;
        delete[] clientIp;  clientIp = nullptr;
        clientIp = new char[(size_t)n_clientIp + 1];
        if (!clientIp) return false;
        memset(clientIp, 0, (size_t)n_clientIp + 1);
        if (n_clientIp) memcpy(clientIp, p, (size_t)n_clientIp * 1);
        p += (size_t)n_clientIp * 1;
    }
    return true;
}

// ---- ReadPacket_C2S_READY_CHATID  (reads)
ReadPacket_C2S_READY_CHATID::ReadPacket_C2S_READY_CHATID()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_READY_CHATID::~ReadPacket_C2S_READY_CHATID()
{
}

bool ReadPacket_C2S_READY_CHATID::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ---- ReadPacket_C2S_REQUEST_KICK  (reads)
ReadPacket_C2S_REQUEST_KICK::ReadPacket_C2S_REQUEST_KICK()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_REQUEST_KICK::~ReadPacket_C2S_REQUEST_KICK()
{
}

bool ReadPacket_C2S_REQUEST_KICK::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ---- ReadPacket_C2S_SEARCH_CHANNEL  (reads)
ReadPacket_C2S_SEARCH_CHANNEL::ReadPacket_C2S_SEARCH_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    pattern = nullptr;
    skipCount = uint16_t(0);
    searchCount = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_SEARCH_CHANNEL::~ReadPacket_C2S_SEARCH_CHANNEL()
{
    delete[] pattern;
    pattern = nullptr;
}

bool ReadPacket_C2S_SEARCH_CHANNEL::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_pattern = ReadU16(p);  p += 2;
        if ((size_t)n_pattern * 2 > (size_t)(end - p)) return false;
        delete[] pattern;  pattern = nullptr;
        pattern = new wchar_t[(size_t)n_pattern + 1];
        if (!pattern) return false;
        wmemset(pattern, 0, (size_t)n_pattern + 1);
        if (n_pattern) memcpy(pattern, p, (size_t)n_pattern * 2);
        p += (size_t)n_pattern * 2;
    }
    if (p + 2 > end) return false;
    skipCount = (uint16_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    searchCount = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_C2S_SEARCH_CHANNEL_BY_GM  (reads)
ReadPacket_C2S_SEARCH_CHANNEL_BY_GM::ReadPacket_C2S_SEARCH_CHANNEL_BY_GM()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    pattern = nullptr;
    skipCount = uint16_t(0);
    searchCount = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_SEARCH_CHANNEL_BY_GM::~ReadPacket_C2S_SEARCH_CHANNEL_BY_GM()
{
    delete[] pattern;
    pattern = nullptr;
}

bool ReadPacket_C2S_SEARCH_CHANNEL_BY_GM::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    {
        if (p + 2 > end) return false;
        const uint16_t n_pattern = ReadU16(p);  p += 2;
        if ((size_t)n_pattern * 2 > (size_t)(end - p)) return false;
        delete[] pattern;  pattern = nullptr;
        pattern = new wchar_t[(size_t)n_pattern + 1];
        if (!pattern) return false;
        wmemset(pattern, 0, (size_t)n_pattern + 1);
        if (n_pattern) memcpy(pattern, p, (size_t)n_pattern * 2);
        p += (size_t)n_pattern * 2;
    }
    if (p + 2 > end) return false;
    skipCount = (uint16_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    searchCount = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_C2S_SEARCH_JOINNED_CHANNEL  (reads)
ReadPacket_C2S_SEARCH_JOINNED_CHANNEL::ReadPacket_C2S_SEARCH_JOINNED_CHANNEL()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_SEARCH_JOINNED_CHANNEL::~ReadPacket_C2S_SEARCH_JOINNED_CHANNEL()
{
}

bool ReadPacket_C2S_SEARCH_JOINNED_CHANNEL::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ---- ReadPacket_C2S_SET_OPEN_CHANNEL_BROADCAST  (reads)
ReadPacket_C2S_SET_OPEN_CHANNEL_BROADCAST::ReadPacket_C2S_SET_OPEN_CHANNEL_BROADCAST()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    broadcast = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_SET_OPEN_CHANNEL_BROADCAST::~ReadPacket_C2S_SET_OPEN_CHANNEL_BROADCAST()
{
}

bool ReadPacket_C2S_SET_OPEN_CHANNEL_BROADCAST::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    broadcast = (uint8_t)ReadU8(p);  p += 1;
    return true;
}

// ---- ReadPacket_C2S_SET_USER_GAME_INFO  (reads)
ReadPacket_C2S_SET_USER_GAME_INFO::ReadPacket_C2S_SET_USER_GAME_INFO()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    chClass = uint32_t(0);
    chGender = uint8_t(0);
    chLevel = uint32_t(0);
    chGuild = uint32_t(0);
    chIsGMaster = uint8_t(0);
    chGDD = nullptr;
    chGDDLen = int32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_SET_USER_GAME_INFO::~ReadPacket_C2S_SET_USER_GAME_INFO()
{
    delete[] chGDD;
    chGDD = nullptr;
}

bool ReadPacket_C2S_SET_USER_GAME_INFO::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    chClass = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    chGender = (uint8_t)ReadU8(p);  p += 1;
    if (p + 4 > end) return false;
    chLevel = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    chGuild = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    chIsGMaster = (uint8_t)ReadU8(p);  p += 1;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chGDD = ReadU16(p);  p += 2;
        if ((size_t)n_chGDD * 1 > (size_t)(end - p)) return false;
        chGDDLen = n_chGDD;
        delete[] (unsigned char*)chGDD;  chGDD = nullptr;
        chGDD = (unsigned char*)new unsigned char[(size_t)n_chGDD + 1];
        if (!chGDD) return false;
        memset(chGDD, 0, (size_t)n_chGDD + 1);
        if (n_chGDD) memcpy(chGDD, p, (size_t)n_chGDD * 1);
        p += (size_t)n_chGDD * 1;
    }
    return true;
}

// ---- ReadPacket_C2S_SIGNATURE_LOGIN  (reads)
ReadPacket_C2S_SIGNATURE_LOGIN::ReadPacket_C2S_SIGNATURE_LOGIN()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameName = nullptr;
    gameID = uint32_t(0);
    gameServerID = uint64_t(0);
    gameUserID = uint64_t(0);
    macAddress = uint64_t(0);
    chatName = nullptr;
    playncName = nullptr;
    encryptedData = nullptr;
    encryptedDataLen = int32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_SIGNATURE_LOGIN::~ReadPacket_C2S_SIGNATURE_LOGIN()
{
    delete[] gameName;
    gameName = nullptr;
    delete[] chatName;
    chatName = nullptr;
    delete[] playncName;
    playncName = nullptr;
    delete[] encryptedData;
    encryptedData = nullptr;
}

bool ReadPacket_C2S_SIGNATURE_LOGIN::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    {
        if (p + 2 > end) return false;
        const uint16_t n_gameName = ReadU16(p);  p += 2;
        if ((size_t)n_gameName * 2 > (size_t)(end - p)) return false;
        delete[] gameName;  gameName = nullptr;
        gameName = new wchar_t[(size_t)n_gameName + 1];
        if (!gameName) return false;
        wmemset(gameName, 0, (size_t)n_gameName + 1);
        if (n_gameName) memcpy(gameName, p, (size_t)n_gameName * 2);
        p += (size_t)n_gameName * 2;
    }
    if (p + 4 > end) return false;
    gameID = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerID = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserID = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    macAddress = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        delete[] chatName;  chatName = nullptr;
        chatName = new wchar_t[(size_t)n_chatName + 1];
        if (!chatName) return false;
        wmemset(chatName, 0, (size_t)n_chatName + 1);
        if (n_chatName) memcpy(chatName, p, (size_t)n_chatName * 2);
        p += (size_t)n_chatName * 2;
    }
    {
        if (p + 2 > end) return false;
        const uint16_t n_playncName = ReadU16(p);  p += 2;
        if ((size_t)n_playncName * 2 > (size_t)(end - p)) return false;
        delete[] playncName;  playncName = nullptr;
        playncName = new wchar_t[(size_t)n_playncName + 1];
        if (!playncName) return false;
        wmemset(playncName, 0, (size_t)n_playncName + 1);
        if (n_playncName) memcpy(playncName, p, (size_t)n_playncName * 2);
        p += (size_t)n_playncName * 2;
    }
    {
        if (p + 2 > end) return false;
        const uint16_t n_encryptedData = ReadU16(p);  p += 2;
        if ((size_t)n_encryptedData * 1 > (size_t)(end - p)) return false;
        encryptedDataLen = n_encryptedData;
        delete[] (unsigned char*)encryptedData;  encryptedData = nullptr;
        encryptedData = (unsigned char*)new unsigned char[(size_t)n_encryptedData + 1];
        if (!encryptedData) return false;
        memset(encryptedData, 0, (size_t)n_encryptedData + 1);
        if (n_encryptedData) memcpy(encryptedData, p, (size_t)n_encryptedData * 1);
        p += (size_t)n_encryptedData * 1;
    }
    return true;
}

// ---- ReadPacket_C2S_SPAMMER_REGIST  (reads)
ReadPacket_C2S_SPAMMER_REGIST::ReadPacket_C2S_SPAMMER_REGIST()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    spammerChatName = nullptr;
    reason = nullptr;
    message = nullptr;
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_SPAMMER_REGIST::~ReadPacket_C2S_SPAMMER_REGIST()
{
    delete[] spammerChatName;
    spammerChatName = nullptr;
    delete[] reason;
    reason = nullptr;
    delete[] message;
    message = nullptr;
}

bool ReadPacket_C2S_SPAMMER_REGIST::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_spammerChatName = ReadU16(p);  p += 2;
        if ((size_t)n_spammerChatName * 2 > (size_t)(end - p)) return false;
        delete[] spammerChatName;  spammerChatName = nullptr;
        spammerChatName = new wchar_t[(size_t)n_spammerChatName + 1];
        if (!spammerChatName) return false;
        wmemset(spammerChatName, 0, (size_t)n_spammerChatName + 1);
        if (n_spammerChatName) memcpy(spammerChatName, p, (size_t)n_spammerChatName * 2);
        p += (size_t)n_spammerChatName * 2;
    }
    {
        if (p + 2 > end) return false;
        const uint16_t n_reason = ReadU16(p);  p += 2;
        if ((size_t)n_reason * 2 > (size_t)(end - p)) return false;
        delete[] reason;  reason = nullptr;
        reason = new wchar_t[(size_t)n_reason + 1];
        if (!reason) return false;
        wmemset(reason, 0, (size_t)n_reason + 1);
        if (n_reason) memcpy(reason, p, (size_t)n_reason * 2);
        p += (size_t)n_reason * 2;
    }
    {
        if (p + 2 > end) return false;
        const uint16_t n_message = ReadU16(p);  p += 2;
        if ((size_t)n_message * 2 > (size_t)(end - p)) return false;
        delete[] message;  message = nullptr;
        message = new wchar_t[(size_t)n_message + 1];
        if (!message) return false;
        wmemset(message, 0, (size_t)n_message + 1);
        if (n_message) memcpy(message, p, (size_t)n_message * 2);
        p += (size_t)n_message * 2;
    }
    return true;
}

// ---- ReadPacket_C2S_START_VOICECHAT  (reads)
ReadPacket_C2S_START_VOICECHAT::ReadPacket_C2S_START_VOICECHAT()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_START_VOICECHAT::~ReadPacket_C2S_START_VOICECHAT()
{
}

bool ReadPacket_C2S_START_VOICECHAT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_C2S_STOP_VOICECHAT  (reads)
ReadPacket_C2S_STOP_VOICECHAT::ReadPacket_C2S_STOP_VOICECHAT()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_STOP_VOICECHAT::~ReadPacket_C2S_STOP_VOICECHAT()
{
}

bool ReadPacket_C2S_STOP_VOICECHAT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_C2S_UNBAN_FROM_CHANNEL  (reads)
ReadPacket_C2S_UNBAN_FROM_CHANNEL::ReadPacket_C2S_UNBAN_FROM_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelId = uint32_t(0);
    unbannedGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_UNBAN_FROM_CHANNEL::~ReadPacket_C2S_UNBAN_FROM_CHANNEL()
{
}

bool ReadPacket_C2S_UNBAN_FROM_CHANNEL::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    unbannedGameUserId = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ---- ReadPacket_C2S_UNMUTE_USER  (reads)
ReadPacket_C2S_UNMUTE_USER::ReadPacket_C2S_UNMUTE_USER()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_UNMUTE_USER::~ReadPacket_C2S_UNMUTE_USER()
{
}

bool ReadPacket_C2S_UNMUTE_USER::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ---- ReadPacket_C2S_VERSION_INFO  (reads)
ReadPacket_C2S_VERSION_INFO::ReadPacket_C2S_VERSION_INFO()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    major = uint32_t(0);
    minor = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_VERSION_INFO::~ReadPacket_C2S_VERSION_INFO()
{
}

bool ReadPacket_C2S_VERSION_INFO::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    major = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    minor = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_C2S_WEB_LOGOUT  (reads)
ReadPacket_C2S_WEB_LOGOUT::ReadPacket_C2S_WEB_LOGOUT()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_C2S_WEB_LOGOUT::~ReadPacket_C2S_WEB_LOGOUT()
{
}

bool ReadPacket_C2S_WEB_LOGOUT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    _seq = (int32_t)ReadU16(p);  p += 2;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ---- ReadPacket_G2A_AUTHENTICATE_GUILD_RESULT  (reads)
ReadPacket_G2A_AUTHENTICATE_GUILD_RESULT::ReadPacket_G2A_AUTHENTICATE_GUILD_RESULT()
{
    _length = 0;
    _type = 0;
    channelName = nullptr;
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    cause = uint32_t(0);
    result = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_G2A_AUTHENTICATE_GUILD_RESULT::~ReadPacket_G2A_AUTHENTICATE_GUILD_RESULT()
{
    delete[] channelName;
    channelName = nullptr;
}

bool ReadPacket_G2A_AUTHENTICATE_GUILD_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_channelName = ReadU16(p);  p += 2;
        if ((size_t)n_channelName * 2 > (size_t)(end - p)) return false;
        delete[] channelName;  channelName = nullptr;
        channelName = new wchar_t[(size_t)n_channelName + 1];
        if (!channelName) return false;
        wmemset(channelName, 0, (size_t)n_channelName + 1);
        if (n_channelName) memcpy(channelName, p, (size_t)n_channelName * 2);
        p += (size_t)n_channelName * 2;
    }
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    cause = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    result = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_G2A_AUTHENTICATE_USER_RESULT  (reads)
ReadPacket_G2A_AUTHENTICATE_USER_RESULT::ReadPacket_G2A_AUTHENTICATE_USER_RESULT()
{
    _length = 0;
    _type = 0;
    characterName = nullptr;
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    dbCharacterId = uint64_t(0);
    externalAccountId = uint64_t(0);
    cause = uint32_t(0);
    result = uint32_t(0);
    available = uint32_t(0);
    race = uint32_t(0);
    reserved1 = uint32_t(0);
    reserved2 = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_G2A_AUTHENTICATE_USER_RESULT::~ReadPacket_G2A_AUTHENTICATE_USER_RESULT()
{
    delete[] characterName;
    characterName = nullptr;
}

bool ReadPacket_G2A_AUTHENTICATE_USER_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_characterName = ReadU16(p);  p += 2;
        if ((size_t)n_characterName * 2 > (size_t)(end - p)) return false;
        delete[] characterName;  characterName = nullptr;
        characterName = new wchar_t[(size_t)n_characterName + 1];
        if (!characterName) return false;
        wmemset(characterName, 0, (size_t)n_characterName + 1);
        if (n_characterName) memcpy(characterName, p, (size_t)n_characterName * 2);
        p += (size_t)n_characterName * 2;
    }
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    dbCharacterId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    externalAccountId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    cause = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    result = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    available = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    race = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    reserved1 = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    reserved2 = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_G2A_CHATTING_AVAILABLE  (reads)
ReadPacket_G2A_CHATTING_AVAILABLE::ReadPacket_G2A_CHATTING_AVAILABLE()
{
    _length = 0;
    _type = 0;
    characterName = nullptr;
    available = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_G2A_CHATTING_AVAILABLE::~ReadPacket_G2A_CHATTING_AVAILABLE()
{
    delete[] characterName;
    characterName = nullptr;
}

bool ReadPacket_G2A_CHATTING_AVAILABLE::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_characterName = ReadU16(p);  p += 2;
        if ((size_t)n_characterName * 2 > (size_t)(end - p)) return false;
        delete[] characterName;  characterName = nullptr;
        characterName = new wchar_t[(size_t)n_characterName + 1];
        if (!characterName) return false;
        wmemset(characterName, 0, (size_t)n_characterName + 1);
        if (n_characterName) memcpy(characterName, p, (size_t)n_characterName * 2);
        p += (size_t)n_characterName * 2;
    }
    if (p + 4 > end) return false;
    available = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_G2A_GAME_SERVER_ID  (reads)
ReadPacket_G2A_GAME_SERVER_ID::ReadPacket_G2A_GAME_SERVER_ID()
{
    _length = 0;
    _type = 0;
    gameID = uint32_t(0);
    gameServerID = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_G2A_GAME_SERVER_ID::~ReadPacket_G2A_GAME_SERVER_ID()
{
}

bool ReadPacket_G2A_GAME_SERVER_ID::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    gameID = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gameServerID = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_G2A_KEEP_ALIVE  (reads)
ReadPacket_G2A_KEEP_ALIVE::ReadPacket_G2A_KEEP_ALIVE()
{
    _length = 0;
    _type = 0;
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_G2A_KEEP_ALIVE::~ReadPacket_G2A_KEEP_ALIVE()
{
}

bool ReadPacket_G2A_KEEP_ALIVE::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_G2A_LOGOUT_NOTIFY  (reads)
ReadPacket_G2A_LOGOUT_NOTIFY::ReadPacket_G2A_LOGOUT_NOTIFY()
{
    _length = 0;
    _type = 0;
    characterName = nullptr;
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_G2A_LOGOUT_NOTIFY::~ReadPacket_G2A_LOGOUT_NOTIFY()
{
    delete[] characterName;
    characterName = nullptr;
}

bool ReadPacket_G2A_LOGOUT_NOTIFY::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_characterName = ReadU16(p);  p += 2;
        if ((size_t)n_characterName * 2 > (size_t)(end - p)) return false;
        delete[] characterName;  characterName = nullptr;
        characterName = new wchar_t[(size_t)n_characterName + 1];
        if (!characterName) return false;
        wmemset(characterName, 0, (size_t)n_characterName + 1);
        if (n_characterName) memcpy(characterName, p, (size_t)n_characterName * 2);
        p += (size_t)n_characterName * 2;
    }
    return true;
}

// ---- ReadPacket_M2A_GET_RUN_TIME_INFO  (reads)
ReadPacket_M2A_GET_RUN_TIME_INFO::ReadPacket_M2A_GET_RUN_TIME_INFO()
{
    _length = 0;
    _type = 0;
    msgIndex = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_M2A_GET_RUN_TIME_INFO::~ReadPacket_M2A_GET_RUN_TIME_INFO()
{
}

bool ReadPacket_M2A_GET_RUN_TIME_INFO::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    msgIndex = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- WritePacket_C2S_ACTIVATE_VOICECHAT  (writes)
WritePacket_C2S_ACTIVATE_VOICECHAT::WritePacket_C2S_ACTIVATE_VOICECHAT()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    transportType = uint8_t(0);
    maxSpeaker = uint32_t(0);
    muteType = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_ACTIVATE_VOICECHAT::~WritePacket_C2S_ACTIVATE_VOICECHAT()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_ACTIVATE_VOICECHAT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    n += 1;
    n += 4;
    n += 1;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_ACTIVATE_VOICECHAT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU8(p, (uint8_t)transportType);  p += 1;
    WriteU32(p, (uint32_t)maxSpeaker);  p += 4;
    WriteU8(p, (uint8_t)muteType);  p += 1;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_BAN_FROM_CHANNEL  (writes)
WritePacket_C2S_BAN_FROM_CHANNEL::WritePacket_C2S_BAN_FROM_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelId = uint32_t(0);
    bannedGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_BAN_FROM_CHANNEL::~WritePacket_C2S_BAN_FROM_CHANNEL()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_BAN_FROM_CHANNEL::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 8;
    n += 8;
    n += 4;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_BAN_FROM_CHANNEL::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU64(p, (uint64_t)bannedGameUserId);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_BLOCK_USER_BY_GM  (writes)
WritePacket_C2S_BLOCK_USER_BY_GM::WritePacket_C2S_BLOCK_USER_BY_GM()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    blockingTime = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_BLOCK_USER_BY_GM::~WritePacket_C2S_BLOCK_USER_BY_GM()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_BLOCK_USER_BY_GM::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    n += 8;
    n += 8;
    n += 2 + (channelName.getLength()) * 2;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_BLOCK_USER_BY_GM::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    {
        const uint32_t n = channelName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)channelName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU32(p, (uint32_t)blockingTime);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_CHANGE_CHANNEL_OPERATOR  (writes)
WritePacket_C2S_CHANGE_CHANNEL_OPERATOR::WritePacket_C2S_CHANGE_CHANNEL_OPERATOR()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelId = uint32_t(0);
    newOpGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_CHANGE_CHANNEL_OPERATOR::~WritePacket_C2S_CHANGE_CHANNEL_OPERATOR()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_CHANGE_CHANNEL_OPERATOR::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 8;
    n += 8;
    n += 4;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_CHANGE_CHANNEL_OPERATOR::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU64(p, (uint64_t)newOpGameUserId);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM  (writes)
WritePacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM::WritePacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    newOpGameServerId = uint64_t(0);
    newOpGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM::~WritePacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    n += 2 + (channelName.getLength()) * 2;
    n += 8;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    {
        const uint32_t n = channelName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)channelName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU64(p, (uint64_t)newOpGameServerId);  p += 8;
    WriteU64(p, (uint64_t)newOpGameUserId);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_CHANGE_CHANNEL_PROPERTY  (writes)
WritePacket_C2S_CHANGE_CHANNEL_PROPERTY::WritePacket_C2S_CHANGE_CHANNEL_PROPERTY()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelId = uint32_t(0);
    isPublic = uint8_t(0);
    maxMember = uint16_t(0);
    propertyFlag = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_CHANGE_CHANNEL_PROPERTY::~WritePacket_C2S_CHANGE_CHANNEL_PROPERTY()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_CHANGE_CHANNEL_PROPERTY::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 8;
    n += 8;
    n += 4;
    n += 1;
    n += 2 + (password.getLength()) * 2;
    n += 2;
    n += 1;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_CHANGE_CHANNEL_PROPERTY::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU8(p, (uint8_t)isPublic);  p += 1;
    {
        const uint32_t n = password.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)password, (size_t)n * 2);
        p += n * 2;
    }
    WriteU16(p, (uint16_t)maxMember);  p += 2;
    WriteU8(p, (uint8_t)propertyFlag);  p += 1;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_CHANGE_VOICECHAT_PROPERTY  (writes)
WritePacket_C2S_CHANGE_VOICECHAT_PROPERTY::WritePacket_C2S_CHANGE_VOICECHAT_PROPERTY()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    maxSpeaker = uint32_t(0);
    muteType = uint8_t(0);
    propertyFlag = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_CHANGE_VOICECHAT_PROPERTY::~WritePacket_C2S_CHANGE_VOICECHAT_PROPERTY()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_CHANGE_VOICECHAT_PROPERTY::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    n += 4;
    n += 1;
    n += 1;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_CHANGE_VOICECHAT_PROPERTY::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU32(p, (uint32_t)maxSpeaker);  p += 4;
    WriteU8(p, (uint8_t)muteType);  p += 1;
    WriteU8(p, (uint8_t)propertyFlag);  p += 1;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_CHANNEL_CHATTING  (writes)
WritePacket_C2S_CHANNEL_CHATTING::WritePacket_C2S_CHANNEL_CHATTING()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelId = uint32_t(0);
    messageType = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_CHANNEL_CHATTING::~WritePacket_C2S_CHANNEL_CHATTING()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_CHANNEL_CHATTING::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 8;
    n += 8;
    n += 4;
    n += 1;
    n += 2 + (text.getLength()) * 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_CHANNEL_CHATTING::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU8(p, (uint8_t)messageType);  p += 1;
    {
        const uint32_t n = text.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)text, (size_t)n * 2);
        p += n * 2;
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_CHANNEL_CHATTING_BY_GM  (writes)
WritePacket_C2S_CHANNEL_CHATTING_BY_GM::WritePacket_C2S_CHANNEL_CHATTING_BY_GM()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    gmUid = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_CHANNEL_CHATTING_BY_GM::~WritePacket_C2S_CHANNEL_CHATTING_BY_GM()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_CHANNEL_CHATTING_BY_GM::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 8;
    n += 8;
    n += 2 + (channelName.getLength()) * 2;
    n += 2 + (text.getLength()) * 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_CHANNEL_CHATTING_BY_GM::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    {
        const uint32_t n = channelName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)channelName, (size_t)n * 2);
        p += n * 2;
    }
    {
        const uint32_t n = text.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)text, (size_t)n * 2);
        p += n * 2;
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_CHANNEL_CHATTING_EX  (writes)
WritePacket_C2S_CHANNEL_CHATTING_EX::WritePacket_C2S_CHANNEL_CHATTING_EX()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelId = uint32_t(0);
    messageType = uint8_t(0);
    actorZoneId = uint64_t(0);
    actorZoneUid = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_CHANNEL_CHATTING_EX::~WritePacket_C2S_CHANNEL_CHATTING_EX()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_CHANNEL_CHATTING_EX::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 8;
    n += 8;
    n += 4;
    n += 1;
    n += 8;
    n += 8;
    n += 2 + (actorLocationXYZ.getLength()) * 2;
    n += 2 + (text.getLength()) * 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_CHANNEL_CHATTING_EX::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU8(p, (uint8_t)messageType);  p += 1;
    WriteU64(p, (uint64_t)actorZoneId);  p += 8;
    WriteU64(p, (uint64_t)actorZoneUid);  p += 8;
    {
        const uint32_t n = actorLocationXYZ.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)actorLocationXYZ, (size_t)n * 2);
        p += n * 2;
    }
    {
        const uint32_t n = text.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)text, (size_t)n * 2);
        p += n * 2;
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_CREATE_AND_JOIN_CHANNEL  (writes)
WritePacket_C2S_CREATE_AND_JOIN_CHANNEL::WritePacket_C2S_CREATE_AND_JOIN_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    isPublic = uint8_t(0);
    isVoice = uint8_t(0);
    isGuild = uint8_t(0);
    race = uint32_t(0);
    maxMember = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_CREATE_AND_JOIN_CHANNEL::~WritePacket_C2S_CREATE_AND_JOIN_CHANNEL()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_CREATE_AND_JOIN_CHANNEL::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 8;
    n += 8;
    n += 2 + (channelName.getLength()) * 2;
    n += 1;
    n += 1;
    n += 1;
    n += 4;
    n += 2 + (password.getLength()) * 2;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_CREATE_AND_JOIN_CHANNEL::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    {
        const uint32_t n = channelName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)channelName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU8(p, (uint8_t)isPublic);  p += 1;
    WriteU8(p, (uint8_t)isVoice);  p += 1;
    WriteU8(p, (uint8_t)isGuild);  p += 1;
    WriteU32(p, (uint32_t)race);  p += 4;
    {
        const uint32_t n = password.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)password, (size_t)n * 2);
        p += n * 2;
    }
    WriteU16(p, (uint16_t)maxMember);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_CREATE_CHANNEL  (writes)
WritePacket_C2S_CREATE_CHANNEL::WritePacket_C2S_CREATE_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    isPublic = uint8_t(0);
    isVoice = uint8_t(0);
    isGuild = uint8_t(0);
    race = uint32_t(0);
    maxMember = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_CREATE_CHANNEL::~WritePacket_C2S_CREATE_CHANNEL()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_CREATE_CHANNEL::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 8;
    n += 8;
    n += 2 + (channelName.getLength()) * 2;
    n += 1;
    n += 1;
    n += 1;
    n += 4;
    n += 2 + (password.getLength()) * 2;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_CREATE_CHANNEL::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    {
        const uint32_t n = channelName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)channelName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU8(p, (uint8_t)isPublic);  p += 1;
    WriteU8(p, (uint8_t)isVoice);  p += 1;
    WriteU8(p, (uint8_t)isGuild);  p += 1;
    WriteU32(p, (uint32_t)race);  p += 4;
    {
        const uint32_t n = password.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)password, (size_t)n * 2);
        p += n * 2;
    }
    WriteU16(p, (uint16_t)maxMember);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_DEACTIVATE_VOICECHAT  (writes)
WritePacket_C2S_DEACTIVATE_VOICECHAT::WritePacket_C2S_DEACTIVATE_VOICECHAT()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_DEACTIVATE_VOICECHAT::~WritePacket_C2S_DEACTIVATE_VOICECHAT()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_DEACTIVATE_VOICECHAT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_DEACTIVATE_VOICECHAT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_DESTROY_CHANNEL  (writes)
WritePacket_C2S_DESTROY_CHANNEL::WritePacket_C2S_DESTROY_CHANNEL()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_DESTROY_CHANNEL::~WritePacket_C2S_DESTROY_CHANNEL()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_DESTROY_CHANNEL::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    n += 2 + (channelName.getLength()) * 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_DESTROY_CHANNEL::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    {
        const uint32_t n = channelName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)channelName, (size_t)n * 2);
        p += n * 2;
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_GET_CHANNEL_BANNED_MEMBER  (writes)
WritePacket_C2S_GET_CHANNEL_BANNED_MEMBER::WritePacket_C2S_GET_CHANNEL_BANNED_MEMBER()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelId = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_GET_CHANNEL_BANNED_MEMBER::~WritePacket_C2S_GET_CHANNEL_BANNED_MEMBER()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_GET_CHANNEL_BANNED_MEMBER::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 8;
    n += 8;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_GET_CHANNEL_BANNED_MEMBER::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_GET_CHANNEL_MEMBER  (writes)
WritePacket_C2S_GET_CHANNEL_MEMBER::WritePacket_C2S_GET_CHANNEL_MEMBER()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelId = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_GET_CHANNEL_MEMBER::~WritePacket_C2S_GET_CHANNEL_MEMBER()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_GET_CHANNEL_MEMBER::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 8;
    n += 8;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_GET_CHANNEL_MEMBER::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_GET_CHATID  (writes)
WritePacket_C2S_GET_CHATID::WritePacket_C2S_GET_CHATID()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_GET_CHATID::~WritePacket_C2S_GET_CHATID()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_GET_CHATID::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 2 + (chatName.getLength()) * 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_GET_CHATID::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    {
        const uint32_t n = chatName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)chatName, (size_t)n * 2);
        p += n * 2;
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_GET_CHAT_ID_FROM_GLOBAL  (writes)
WritePacket_C2S_GET_CHAT_ID_FROM_GLOBAL::WritePacket_C2S_GET_CHAT_ID_FROM_GLOBAL()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerID = uint64_t(0);
    gameUserID = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_GET_CHAT_ID_FROM_GLOBAL::~WritePacket_C2S_GET_CHAT_ID_FROM_GLOBAL()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_GET_CHAT_ID_FROM_GLOBAL::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 8;
    n += 8;
    n += 2 + (chatName.getLength()) * 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_GET_CHAT_ID_FROM_GLOBAL::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU64(p, (uint64_t)gameServerID);  p += 8;
    WriteU64(p, (uint64_t)gameUserID);  p += 8;
    {
        const uint32_t n = chatName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)chatName, (size_t)n * 2);
        p += n * 2;
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_GET_CHAT_SERVER_ADDR  (writes)
WritePacket_C2S_GET_CHAT_SERVER_ADDR::WritePacket_C2S_GET_CHAT_SERVER_ADDR()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameID = uint32_t(0);
    gameServerID = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_GET_CHAT_SERVER_ADDR::~WritePacket_C2S_GET_CHAT_SERVER_ADDR()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_GET_CHAT_SERVER_ADDR::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_GET_CHAT_SERVER_ADDR::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gameID);  p += 4;
    WriteU64(p, (uint64_t)gameServerID);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_GET_SIGNATURE_KEY_RANGE  (writes)
WritePacket_C2S_GET_SIGNATURE_KEY_RANGE::WritePacket_C2S_GET_SIGNATURE_KEY_RANGE()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_GET_SIGNATURE_KEY_RANGE::~WritePacket_C2S_GET_SIGNATURE_KEY_RANGE()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_GET_SIGNATURE_KEY_RANGE::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_GET_SIGNATURE_KEY_RANGE::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_GET_USER_GAME_INFO  (writes)
WritePacket_C2S_GET_USER_GAME_INFO::WritePacket_C2S_GET_USER_GAME_INFO()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_GET_USER_GAME_INFO::~WritePacket_C2S_GET_USER_GAME_INFO()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_GET_USER_GAME_INFO::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_GET_USER_GAME_INFO::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_GM_LOGIN  (writes)
WritePacket_C2S_GM_LOGIN::WritePacket_C2S_GM_LOGIN()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_GM_LOGIN::~WritePacket_C2S_GM_LOGIN()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_GM_LOGIN::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_GM_LOGIN::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_JOIN_CHANNEL  (writes)
WritePacket_C2S_JOIN_CHANNEL::WritePacket_C2S_JOIN_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_JOIN_CHANNEL::~WritePacket_C2S_JOIN_CHANNEL()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_JOIN_CHANNEL::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 8;
    n += 8;
    n += 2 + (channelName.getLength()) * 2;
    n += 2 + (password.getLength()) * 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_JOIN_CHANNEL::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    {
        const uint32_t n = channelName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)channelName, (size_t)n * 2);
        p += n * 2;
    }
    {
        const uint32_t n = password.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)password, (size_t)n * 2);
        p += n * 2;
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_JOIN_OPEN_CHANNEL  (writes)
WritePacket_C2S_JOIN_OPEN_CHANNEL::WritePacket_C2S_JOIN_OPEN_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    race = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_JOIN_OPEN_CHANNEL::~WritePacket_C2S_JOIN_OPEN_CHANNEL()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_JOIN_OPEN_CHANNEL::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 8;
    n += 8;
    n += 2 + (channelName.getLength()) * 2;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_JOIN_OPEN_CHANNEL::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    {
        const uint32_t n = channelName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)channelName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU32(p, (uint32_t)race);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_KEEP_ALIVE  (writes)
WritePacket_C2S_KEEP_ALIVE::WritePacket_C2S_KEEP_ALIVE()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_KEEP_ALIVE::~WritePacket_C2S_KEEP_ALIVE()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_KEEP_ALIVE::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 8;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_KEEP_ALIVE::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_LEAVE_CHANNEL  (writes)
WritePacket_C2S_LEAVE_CHANNEL::WritePacket_C2S_LEAVE_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelId = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_LEAVE_CHANNEL::~WritePacket_C2S_LEAVE_CHANNEL()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_LEAVE_CHANNEL::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 8;
    n += 8;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_LEAVE_CHANNEL::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_LOGIN_STATES_BY_CHATID  (writes)
WritePacket_C2S_LOGIN_STATES_BY_CHATID::WritePacket_C2S_LOGIN_STATES_BY_CHATID()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_LOGIN_STATES_BY_CHATID::~WritePacket_C2S_LOGIN_STATES_BY_CHATID()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_LOGIN_STATES_BY_CHATID::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    n += 8;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_LOGIN_STATES_BY_CHATID::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_LOGIN_STATES_BY_CHATNAME  (writes)
WritePacket_C2S_LOGIN_STATES_BY_CHATNAME::WritePacket_C2S_LOGIN_STATES_BY_CHATNAME()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_LOGIN_STATES_BY_CHATNAME::~WritePacket_C2S_LOGIN_STATES_BY_CHATNAME()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_LOGIN_STATES_BY_CHATNAME::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    n += 2 + (chatName.getLength()) * 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_LOGIN_STATES_BY_CHATNAME::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    {
        const uint32_t n = chatName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)chatName, (size_t)n * 2);
        p += n * 2;
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_MUTE_USER  (writes)
WritePacket_C2S_MUTE_USER::WritePacket_C2S_MUTE_USER()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_MUTE_USER::~WritePacket_C2S_MUTE_USER()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_MUTE_USER::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_MUTE_USER::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_NP_LOGIN  (writes)
WritePacket_C2S_NP_LOGIN::WritePacket_C2S_NP_LOGIN()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameID = uint32_t(0);
    gameServerID = uint64_t(0);
    gameUserID = uint64_t(0);
    clientType = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_NP_LOGIN::~WritePacket_C2S_NP_LOGIN()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_NP_LOGIN::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 2 + (gameName.getLength()) * 2;
    n += 4;
    n += 8;
    n += 8;
    n += 2 + (chatName.getLength()) * 2;
    n += 2 + (playncName.getLength()) * 2;
    n += 2;
    n += 2 + authnToken.getLength();
    n += 2 + clientIp.getLength();
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_NP_LOGIN::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    {
        const uint32_t n = gameName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)gameName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU32(p, (uint32_t)gameID);  p += 4;
    WriteU64(p, (uint64_t)gameServerID);  p += 8;
    WriteU64(p, (uint64_t)gameUserID);  p += 8;
    {
        const uint32_t n = chatName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)chatName, (size_t)n * 2);
        p += n * 2;
    }
    {
        const uint32_t n = playncName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)playncName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU16(p, (uint16_t)clientType);  p += 2;
    {
        const uint32_t n = authnToken.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const char*)authnToken, (size_t)n * 1);
        p += n * 1;
    }
    {
        const uint32_t n = clientIp.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const char*)clientIp, (size_t)n * 1);
        p += n * 1;
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_READY_CHATID  (writes)
WritePacket_C2S_READY_CHATID::WritePacket_C2S_READY_CHATID()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_READY_CHATID::~WritePacket_C2S_READY_CHATID()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_READY_CHATID::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 8;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_READY_CHATID::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_REQUEST_KICK  (writes)
WritePacket_C2S_REQUEST_KICK::WritePacket_C2S_REQUEST_KICK()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_REQUEST_KICK::~WritePacket_C2S_REQUEST_KICK()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_REQUEST_KICK::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    n += 8;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_REQUEST_KICK::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_SEARCH_CHANNEL  (writes)
WritePacket_C2S_SEARCH_CHANNEL::WritePacket_C2S_SEARCH_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    skipCount = uint16_t(0);
    searchCount = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_SEARCH_CHANNEL::~WritePacket_C2S_SEARCH_CHANNEL()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_SEARCH_CHANNEL::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 8;
    n += 8;
    n += 2 + (pattern.getLength()) * 2;
    n += 2;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_SEARCH_CHANNEL::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    {
        const uint32_t n = pattern.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)pattern, (size_t)n * 2);
        p += n * 2;
    }
    WriteU16(p, (uint16_t)skipCount);  p += 2;
    WriteU16(p, (uint16_t)searchCount);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_SEARCH_CHANNEL_BY_GM  (writes)
WritePacket_C2S_SEARCH_CHANNEL_BY_GM::WritePacket_C2S_SEARCH_CHANNEL_BY_GM()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    skipCount = uint16_t(0);
    searchCount = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_SEARCH_CHANNEL_BY_GM::~WritePacket_C2S_SEARCH_CHANNEL_BY_GM()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_SEARCH_CHANNEL_BY_GM::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    n += 2 + (pattern.getLength()) * 2;
    n += 2;
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_SEARCH_CHANNEL_BY_GM::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    {
        const uint32_t n = pattern.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)pattern, (size_t)n * 2);
        p += n * 2;
    }
    WriteU16(p, (uint16_t)skipCount);  p += 2;
    WriteU16(p, (uint16_t)searchCount);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_SEARCH_JOINNED_CHANNEL  (writes)
WritePacket_C2S_SEARCH_JOINNED_CHANNEL::WritePacket_C2S_SEARCH_JOINNED_CHANNEL()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_SEARCH_JOINNED_CHANNEL::~WritePacket_C2S_SEARCH_JOINNED_CHANNEL()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_SEARCH_JOINNED_CHANNEL::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    n += 8;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_SEARCH_JOINNED_CHANNEL::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_SET_OPEN_CHANNEL_BROADCAST  (writes)
WritePacket_C2S_SET_OPEN_CHANNEL_BROADCAST::WritePacket_C2S_SET_OPEN_CHANNEL_BROADCAST()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    broadcast = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_SET_OPEN_CHANNEL_BROADCAST::~WritePacket_C2S_SET_OPEN_CHANNEL_BROADCAST()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_SET_OPEN_CHANNEL_BROADCAST::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    n += 1;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_SET_OPEN_CHANNEL_BROADCAST::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)gmUid);  p += 4;
    WriteU8(p, (uint8_t)broadcast);  p += 1;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_SET_USER_GAME_INFO  (writes)
WritePacket_C2S_SET_USER_GAME_INFO::WritePacket_C2S_SET_USER_GAME_INFO()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    chClass = uint32_t(0);
    chGender = uint8_t(0);
    chLevel = uint32_t(0);
    chGuild = uint32_t(0);
    chIsGMaster = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_SET_USER_GAME_INFO::~WritePacket_C2S_SET_USER_GAME_INFO()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_SET_USER_GAME_INFO::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 1;
    n += 4;
    n += 4;
    n += 1;
    n += 2 + chGDD.getLength();
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_SET_USER_GAME_INFO::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)chClass);  p += 4;
    WriteU8(p, (uint8_t)chGender);  p += 1;
    WriteU32(p, (uint32_t)chLevel);  p += 4;
    WriteU32(p, (uint32_t)chGuild);  p += 4;
    WriteU8(p, (uint8_t)chIsGMaster);  p += 1;
    {
        const uint32_t n = chGDD.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const void*)chGDD, (size_t)n * 1);
        p += n * 1;
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_SIGNATURE_LOGIN  (writes)
WritePacket_C2S_SIGNATURE_LOGIN::WritePacket_C2S_SIGNATURE_LOGIN()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameID = uint32_t(0);
    gameServerID = uint64_t(0);
    gameUserID = uint64_t(0);
    macAddress = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_SIGNATURE_LOGIN::~WritePacket_C2S_SIGNATURE_LOGIN()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_SIGNATURE_LOGIN::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 2 + (gameName.getLength()) * 2;
    n += 4;
    n += 8;
    n += 8;
    n += 8;
    n += 2 + (chatName.getLength()) * 2;
    n += 2 + (playncName.getLength()) * 2;
    n += 2 + encryptedData.getLength();
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_SIGNATURE_LOGIN::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    {
        const uint32_t n = gameName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)gameName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU32(p, (uint32_t)gameID);  p += 4;
    WriteU64(p, (uint64_t)gameServerID);  p += 8;
    WriteU64(p, (uint64_t)gameUserID);  p += 8;
    WriteU64(p, (uint64_t)macAddress);  p += 8;
    {
        const uint32_t n = chatName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)chatName, (size_t)n * 2);
        p += n * 2;
    }
    {
        const uint32_t n = playncName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)playncName, (size_t)n * 2);
        p += n * 2;
    }
    {
        const uint32_t n = encryptedData.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const void*)encryptedData, (size_t)n * 1);
        p += n * 1;
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_SPAMMER_REGIST  (writes)
WritePacket_C2S_SPAMMER_REGIST::WritePacket_C2S_SPAMMER_REGIST()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_SPAMMER_REGIST::~WritePacket_C2S_SPAMMER_REGIST()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_SPAMMER_REGIST::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 8;
    n += 8;
    n += 2 + (spammerChatName.getLength()) * 2;
    n += 2 + (reason.getLength()) * 2;
    n += 2 + (message.getLength()) * 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_SPAMMER_REGIST::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    {
        const uint32_t n = spammerChatName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)spammerChatName, (size_t)n * 2);
        p += n * 2;
    }
    {
        const uint32_t n = reason.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)reason, (size_t)n * 2);
        p += n * 2;
    }
    {
        const uint32_t n = message.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)message, (size_t)n * 2);
        p += n * 2;
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_START_VOICECHAT  (writes)
WritePacket_C2S_START_VOICECHAT::WritePacket_C2S_START_VOICECHAT()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_START_VOICECHAT::~WritePacket_C2S_START_VOICECHAT()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_START_VOICECHAT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_START_VOICECHAT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_STOP_VOICECHAT  (writes)
WritePacket_C2S_STOP_VOICECHAT::WritePacket_C2S_STOP_VOICECHAT()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_STOP_VOICECHAT::~WritePacket_C2S_STOP_VOICECHAT()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_STOP_VOICECHAT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_STOP_VOICECHAT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_UNBAN_FROM_CHANNEL  (writes)
WritePacket_C2S_UNBAN_FROM_CHANNEL::WritePacket_C2S_UNBAN_FROM_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    channelId = uint32_t(0);
    unbannedGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_UNBAN_FROM_CHANNEL::~WritePacket_C2S_UNBAN_FROM_CHANNEL()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_UNBAN_FROM_CHANNEL::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 8;
    n += 8;
    n += 4;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_UNBAN_FROM_CHANNEL::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU64(p, (uint64_t)unbannedGameUserId);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_UNMUTE_USER  (writes)
WritePacket_C2S_UNMUTE_USER::WritePacket_C2S_UNMUTE_USER()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_UNMUTE_USER::~WritePacket_C2S_UNMUTE_USER()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_UNMUTE_USER::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_UNMUTE_USER::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)channelId);  p += 4;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_VERSION_INFO  (writes)
WritePacket_C2S_VERSION_INFO::WritePacket_C2S_VERSION_INFO()
{
    _length = 0;
    _type = 0;
    _seq = int32_t(0);
    msgIndex = uint32_t(0);
    major = uint32_t(0);
    minor = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_VERSION_INFO::~WritePacket_C2S_VERSION_INFO()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_VERSION_INFO::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 4;
    n += 4;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_VERSION_INFO::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU32(p, (uint32_t)msgIndex);  p += 4;
    WriteU32(p, (uint32_t)major);  p += 4;
    WriteU32(p, (uint32_t)minor);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_C2S_WEB_LOGOUT  (writes)
WritePacket_C2S_WEB_LOGOUT::WritePacket_C2S_WEB_LOGOUT()
{
    _length = 0;
    _type = PACKET_ID;
    _seq = int32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_C2S_WEB_LOGOUT::~WritePacket_C2S_WEB_LOGOUT()
{
    // raw pointer fields are not owned
}

int WritePacket_C2S_WEB_LOGOUT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    n += 8;
    n += 8;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_C2S_WEB_LOGOUT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)_seq);  p += 2;
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_G2A_AUTHENTICATE_GUILD_RESULT  (writes)
WritePacket_G2A_AUTHENTICATE_GUILD_RESULT::WritePacket_G2A_AUTHENTICATE_GUILD_RESULT()
{
    _length = 0;
    _type = 0;
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    cause = uint32_t(0);
    result = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_G2A_AUTHENTICATE_GUILD_RESULT::~WritePacket_G2A_AUTHENTICATE_GUILD_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_G2A_AUTHENTICATE_GUILD_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2 + (channelName.getLength()) * 2;
    n += 8;
    n += 8;
    n += 4;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_G2A_AUTHENTICATE_GUILD_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    {
        const uint32_t n = channelName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)channelName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU32(p, (uint32_t)cause);  p += 4;
    WriteU32(p, (uint32_t)result);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_G2A_AUTHENTICATE_USER_RESULT  (writes)
WritePacket_G2A_AUTHENTICATE_USER_RESULT::WritePacket_G2A_AUTHENTICATE_USER_RESULT()
{
    _length = 0;
    _type = 0;
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    dbCharacterId = uint64_t(0);
    externalAccountId = uint64_t(0);
    cause = uint32_t(0);
    result = uint32_t(0);
    available = uint32_t(0);
    race = uint32_t(0);
    reserved1 = uint32_t(0);
    reserved2 = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_G2A_AUTHENTICATE_USER_RESULT::~WritePacket_G2A_AUTHENTICATE_USER_RESULT()
{
    // raw pointer fields are not owned
}

int WritePacket_G2A_AUTHENTICATE_USER_RESULT::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2 + (characterName.getLength()) * 2;
    n += 8;
    n += 8;
    n += 8;
    n += 8;
    n += 4;
    n += 4;
    n += 4;
    n += 4;
    n += 4;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_G2A_AUTHENTICATE_USER_RESULT::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    {
        const uint32_t n = characterName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)characterName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU64(p, (uint64_t)gameServerId);  p += 8;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU64(p, (uint64_t)dbCharacterId);  p += 8;
    WriteU64(p, (uint64_t)externalAccountId);  p += 8;
    WriteU32(p, (uint32_t)cause);  p += 4;
    WriteU32(p, (uint32_t)result);  p += 4;
    WriteU32(p, (uint32_t)available);  p += 4;
    WriteU32(p, (uint32_t)race);  p += 4;
    WriteU32(p, (uint32_t)reserved1);  p += 4;
    WriteU32(p, (uint32_t)reserved2);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_G2A_CHATTING_AVAILABLE  (writes)
WritePacket_G2A_CHATTING_AVAILABLE::WritePacket_G2A_CHATTING_AVAILABLE()
{
    _length = 0;
    _type = 0;
    available = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_G2A_CHATTING_AVAILABLE::~WritePacket_G2A_CHATTING_AVAILABLE()
{
    // raw pointer fields are not owned
}

int WritePacket_G2A_CHATTING_AVAILABLE::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2 + (characterName.getLength()) * 2;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_G2A_CHATTING_AVAILABLE::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    {
        const uint32_t n = characterName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)characterName, (size_t)n * 2);
        p += n * 2;
    }
    WriteU32(p, (uint32_t)available);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_G2A_GAME_SERVER_ID  (writes)
WritePacket_G2A_GAME_SERVER_ID::WritePacket_G2A_GAME_SERVER_ID()
{
    _length = 0;
    _type = 0;
    gameID = uint32_t(0);
    gameServerID = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_G2A_GAME_SERVER_ID::~WritePacket_G2A_GAME_SERVER_ID()
{
    // raw pointer fields are not owned
}

int WritePacket_G2A_GAME_SERVER_ID::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 4;
    n += 4;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_G2A_GAME_SERVER_ID::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU32(p, (uint32_t)gameID);  p += 4;
    WriteU32(p, (uint32_t)gameServerID);  p += 4;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_G2A_KEEP_ALIVE  (writes)
WritePacket_G2A_KEEP_ALIVE::WritePacket_G2A_KEEP_ALIVE()
{
    _length = 0;
    _type = 0;
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_G2A_KEEP_ALIVE::~WritePacket_G2A_KEEP_ALIVE()
{
    // raw pointer fields are not owned
}

int WritePacket_G2A_KEEP_ALIVE::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_G2A_KEEP_ALIVE::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_G2A_LOGOUT_NOTIFY  (writes)
WritePacket_G2A_LOGOUT_NOTIFY::WritePacket_G2A_LOGOUT_NOTIFY()
{
    _length = 0;
    _type = 0;
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_G2A_LOGOUT_NOTIFY::~WritePacket_G2A_LOGOUT_NOTIFY()
{
    // raw pointer fields are not owned
}

int WritePacket_G2A_LOGOUT_NOTIFY::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2 + (characterName.getLength()) * 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_G2A_LOGOUT_NOTIFY::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    {
        const uint32_t n = characterName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)characterName, (size_t)n * 2);
        p += n * 2;
    }
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- WritePacket_M2A_GET_RUN_TIME_INFO  (writes)
WritePacket_M2A_GET_RUN_TIME_INFO::WritePacket_M2A_GET_RUN_TIME_INFO()
{
    _length = 0;
    _type = 0;
    msgIndex = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

WritePacket_M2A_GET_RUN_TIME_INFO::~WritePacket_M2A_GET_RUN_TIME_INFO()
{
    // raw pointer fields are not owned
}

int WritePacket_M2A_GET_RUN_TIME_INFO::GetLength()
{
    uint32_t n = 4;   // uint16 length + uint16 type
    n += 2;
    _length = (int32_t)n;
    return (int)n;
}

bool WritePacket_M2A_GET_RUN_TIME_INFO::Write(unsigned char* buffer)
{
    if (!buffer) return false;
    unsigned char* p = buffer;
    WriteU16(p, (uint16_t)_length);  p += 2;
    WriteU16(p, (uint16_t)_type);    p += 2;
    WriteU16(p, (uint16_t)msgIndex);  p += 2;
    // The original ends with: return p == start + (int64)_length;
    return p == buffer + (ptrdiff_t)_length;
}

// ---- ReadPacket_S2C_ACTIVATE_VOICECHAT_RESULT  (reads)
ReadPacket_S2C_ACTIVATE_VOICECHAT_RESULT::ReadPacket_S2C_ACTIVATE_VOICECHAT_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    result = uint32_t(0);
    transportType = uint8_t(0);
    maxSpeaker = uint32_t(0);
    muteType = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_ACTIVATE_VOICECHAT_RESULT::~ReadPacket_S2C_ACTIVATE_VOICECHAT_RESULT()
{
}

bool ReadPacket_S2C_ACTIVATE_VOICECHAT_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    result = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    transportType = (uint8_t)ReadU8(p);  p += 1;
    if (p + 4 > end) return false;
    maxSpeaker = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    muteType = (uint8_t)ReadU8(p);  p += 1;
    return true;
}

// ---- ReadPacket_S2C_BANNED_FROM_CHANNEL  (reads)
ReadPacket_S2C_BANNED_FROM_CHANNEL::ReadPacket_S2C_BANNED_FROM_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    recvGameUserId = uint64_t(0);
    channelId = uint32_t(0);
    bannedGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_BANNED_FROM_CHANNEL::~ReadPacket_S2C_BANNED_FROM_CHANNEL()
{
}

bool ReadPacket_S2C_BANNED_FROM_CHANNEL::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 8 > end) return false;
    recvGameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    bannedGameUserId = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ---- ReadPacket_S2C_BAN_FROM_CHANNEL_RESULT  (reads)
ReadPacket_S2C_BAN_FROM_CHANNEL_RESULT::ReadPacket_S2C_BAN_FROM_CHANNEL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_BAN_FROM_CHANNEL_RESULT::~ReadPacket_S2C_BAN_FROM_CHANNEL_RESULT()
{
}

bool ReadPacket_S2C_BAN_FROM_CHANNEL_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_BLOCK_USER_BY_GM_RESULT  (reads)
ReadPacket_S2C_BLOCK_USER_BY_GM_RESULT::ReadPacket_S2C_BLOCK_USER_BY_GM_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_BLOCK_USER_BY_GM_RESULT::~ReadPacket_S2C_BLOCK_USER_BY_GM_RESULT()
{
}

bool ReadPacket_S2C_BLOCK_USER_BY_GM_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT  (reads)
ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT::ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    channelName = nullptr;
    newOpGameServerId = uint64_t(0);
    newOpGameUserId = uint64_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT::~ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT()
{
    delete[] channelName;
    channelName = nullptr;
}

bool ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    {
        if (p + 2 > end) return false;
        const uint16_t n_channelName = ReadU16(p);  p += 2;
        if ((size_t)n_channelName * 2 > (size_t)(end - p)) return false;
        delete[] channelName;  channelName = nullptr;
        channelName = new wchar_t[(size_t)n_channelName + 1];
        if (!channelName) return false;
        wmemset(channelName, 0, (size_t)n_channelName + 1);
        if (n_channelName) memcpy(channelName, p, (size_t)n_channelName * 2);
        p += (size_t)n_channelName * 2;
    }
    if (p + 8 > end) return false;
    newOpGameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    newOpGameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT  (reads)
ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT::ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT::~ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT()
{
}

bool ReadPacket_S2C_CHANGE_CHANNEL_OPERATOR_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT  (reads)
ReadPacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT::ReadPacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT::~ReadPacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT()
{
}

bool ReadPacket_S2C_CHANGE_CHANNEL_PROPERTY_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT  (reads)
ReadPacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT::ReadPacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT::~ReadPacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT()
{
}

bool ReadPacket_S2C_CHANGE_VOICECHAT_PROPERTY_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_CHANNEL_BANNED_MEMBER  (reads)
ReadPacket_S2C_CHANNEL_BANNED_MEMBER::ReadPacket_S2C_CHANNEL_BANNED_MEMBER()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_CHANNEL_BANNED_MEMBER::~ReadPacket_S2C_CHANNEL_BANNED_MEMBER()
{
}

bool ReadPacket_S2C_CHANNEL_BANNED_MEMBER::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    {
        if (p + 2 > end) return false;
        const uint16_t n_banned = ReadU16(p);  p += 2;
        banned.Release();
        if (!banned.alloc(n_banned)) return false;
        for (int i = 0; i < n_banned; ++i) {
            if (!banned.buf[i].Read(p, end)) return false;
            p = banned.buf[i].End;
        }
    }
    return true;
}

// ---- ReadPacket_S2C_CHANNEL_CHATTING  (reads)
ReadPacket_S2C_CHANNEL_CHATTING::ReadPacket_S2C_CHANNEL_CHATTING()
{
    _length = 0;
    _type = PACKET_ID;
    recvGameUserId = uint64_t(0);
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    userType = uint8_t(0);
    chatName = nullptr;
    text = nullptr;
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_CHANNEL_CHATTING::~ReadPacket_S2C_CHANNEL_CHATTING()
{
    delete[] chatName;
    chatName = nullptr;
    delete[] text;
    text = nullptr;
}

bool ReadPacket_S2C_CHANNEL_CHATTING::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 8 > end) return false;
    recvGameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 1 > end) return false;
    userType = (uint8_t)ReadU8(p);  p += 1;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        delete[] chatName;  chatName = nullptr;
        chatName = new wchar_t[(size_t)n_chatName + 1];
        if (!chatName) return false;
        wmemset(chatName, 0, (size_t)n_chatName + 1);
        if (n_chatName) memcpy(chatName, p, (size_t)n_chatName * 2);
        p += (size_t)n_chatName * 2;
    }
    {
        if (p + 2 > end) return false;
        const uint16_t n_text = ReadU16(p);  p += 2;
        if ((size_t)n_text * 2 > (size_t)(end - p)) return false;
        delete[] text;  text = nullptr;
        text = new wchar_t[(size_t)n_text + 1];
        if (!text) return false;
        wmemset(text, 0, (size_t)n_text + 1);
        if (n_text) memcpy(text, p, (size_t)n_text * 2);
        p += (size_t)n_text * 2;
    }
    return true;
}

// ---- ReadPacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED  (reads)
ReadPacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED::ReadPacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED()
{
    _length = 0;
    _type = PACKET_ID;
    gmUid = uint32_t(0);
    channelName = nullptr;
    cause = uint16_t(0);
    text = nullptr;
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED::~ReadPacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED()
{
    delete[] channelName;
    channelName = nullptr;
    delete[] text;
    text = nullptr;
}

bool ReadPacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    {
        if (p + 2 > end) return false;
        const uint16_t n_channelName = ReadU16(p);  p += 2;
        if ((size_t)n_channelName * 2 > (size_t)(end - p)) return false;
        delete[] channelName;  channelName = nullptr;
        channelName = new wchar_t[(size_t)n_channelName + 1];
        if (!channelName) return false;
        wmemset(channelName, 0, (size_t)n_channelName + 1);
        if (n_channelName) memcpy(channelName, p, (size_t)n_channelName * 2);
        p += (size_t)n_channelName * 2;
    }
    if (p + 2 > end) return false;
    cause = (uint16_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_text = ReadU16(p);  p += 2;
        if ((size_t)n_text * 2 > (size_t)(end - p)) return false;
        delete[] text;  text = nullptr;
        text = new wchar_t[(size_t)n_text + 1];
        if (!text) return false;
        wmemset(text, 0, (size_t)n_text + 1);
        if (n_text) memcpy(text, p, (size_t)n_text * 2);
        p += (size_t)n_text * 2;
    }
    return true;
}

// ---- ReadPacket_S2C_CHANNEL_CHATTING_FAILED  (reads)
ReadPacket_S2C_CHANNEL_CHATTING_FAILED::ReadPacket_S2C_CHANNEL_CHATTING_FAILED()
{
    _length = 0;
    _type = PACKET_ID;
    gameUserID = uint64_t(0);
    channelId = uint32_t(0);
    cause = uint16_t(0);
    text = nullptr;
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_CHANNEL_CHATTING_FAILED::~ReadPacket_S2C_CHANNEL_CHATTING_FAILED()
{
    delete[] text;
    text = nullptr;
}

bool ReadPacket_S2C_CHANNEL_CHATTING_FAILED::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 8 > end) return false;
    gameUserID = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    cause = (uint16_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_text = ReadU16(p);  p += 2;
        if ((size_t)n_text * 2 > (size_t)(end - p)) return false;
        delete[] text;  text = nullptr;
        text = new wchar_t[(size_t)n_text + 1];
        if (!text) return false;
        wmemset(text, 0, (size_t)n_text + 1);
        if (n_text) memcpy(text, p, (size_t)n_text * 2);
        p += (size_t)n_text * 2;
    }
    return true;
}

// ---- ReadPacket_S2C_CHANNEL_MEMBER  (reads)
ReadPacket_S2C_CHANNEL_MEMBER::ReadPacket_S2C_CHANNEL_MEMBER()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    opGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_CHANNEL_MEMBER::~ReadPacket_S2C_CHANNEL_MEMBER()
{
}

bool ReadPacket_S2C_CHANNEL_MEMBER::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    opGameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_member = ReadU16(p);  p += 2;
        member.Release();
        if (!member.alloc(n_member)) return false;
        for (int i = 0; i < n_member; ++i) {
            if (!member.buf[i].Read(p, end)) return false;
            p = member.buf[i].End;
        }
    }
    return true;
}

// ---- ReadPacket_S2C_CHANNEL_OPERATOR_CHANGED  (reads)
ReadPacket_S2C_CHANNEL_OPERATOR_CHANGED::ReadPacket_S2C_CHANNEL_OPERATOR_CHANGED()
{
    _length = 0;
    _type = PACKET_ID;
    recvGameUserId = uint64_t(0);
    channelId = uint32_t(0);
    newOpGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_CHANNEL_OPERATOR_CHANGED::~ReadPacket_S2C_CHANNEL_OPERATOR_CHANGED()
{
}

bool ReadPacket_S2C_CHANNEL_OPERATOR_CHANGED::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 8 > end) return false;
    recvGameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    newOpGameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_banned = ReadU16(p);  p += 2;
        banned.Release();
        if (!banned.alloc(n_banned)) return false;
        for (int i = 0; i < n_banned; ++i) {
            if (!banned.buf[i].Read(p, end)) return false;
            p = banned.buf[i].End;
        }
    }
    return true;
}

// ---- ReadPacket_S2C_CHANNEL_PROPERTY_CHANGED  (reads)
ReadPacket_S2C_CHANNEL_PROPERTY_CHANGED::ReadPacket_S2C_CHANNEL_PROPERTY_CHANGED()
{
    _length = 0;
    _type = PACKET_ID;
    recvGameUserId = uint64_t(0);
    channelId = uint32_t(0);
    isPublic = uint8_t(0);
    password = nullptr;
    maxMember = uint16_t(0);
    propertyFlag = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_CHANNEL_PROPERTY_CHANGED::~ReadPacket_S2C_CHANNEL_PROPERTY_CHANGED()
{
    delete[] password;
    password = nullptr;
}

bool ReadPacket_S2C_CHANNEL_PROPERTY_CHANGED::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 8 > end) return false;
    recvGameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    isPublic = (uint8_t)ReadU8(p);  p += 1;
    {
        if (p + 2 > end) return false;
        const uint16_t n_password = ReadU16(p);  p += 2;
        if ((size_t)n_password * 2 > (size_t)(end - p)) return false;
        delete[] password;  password = nullptr;
        password = new wchar_t[(size_t)n_password + 1];
        if (!password) return false;
        wmemset(password, 0, (size_t)n_password + 1);
        if (n_password) memcpy(password, p, (size_t)n_password * 2);
        p += (size_t)n_password * 2;
    }
    if (p + 2 > end) return false;
    maxMember = (uint16_t)ReadU16(p);  p += 2;
    if (p + 1 > end) return false;
    propertyFlag = (uint8_t)ReadU8(p);  p += 1;
    return true;
}

// ---- ReadPacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT  (reads)
ReadPacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT::ReadPacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    channelId = uint32_t(0);
    isPublic = uint8_t(0);
    password = nullptr;
    maxMember = uint16_t(0);
    opGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT::~ReadPacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT()
{
    delete[] password;
    password = nullptr;
}

bool ReadPacket_S2C_CREATE_AND_JOIN_CHANNEL_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    isPublic = (uint8_t)ReadU8(p);  p += 1;
    {
        if (p + 2 > end) return false;
        const uint16_t n_password = ReadU16(p);  p += 2;
        if ((size_t)n_password * 2 > (size_t)(end - p)) return false;
        delete[] password;  password = nullptr;
        password = new wchar_t[(size_t)n_password + 1];
        if (!password) return false;
        wmemset(password, 0, (size_t)n_password + 1);
        if (n_password) memcpy(password, p, (size_t)n_password * 2);
        p += (size_t)n_password * 2;
    }
    if (p + 2 > end) return false;
    maxMember = (uint16_t)ReadU16(p);  p += 2;
    if (p + 8 > end) return false;
    opGameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_member = ReadU16(p);  p += 2;
        member.Release();
        if (!member.alloc(n_member)) return false;
        for (int i = 0; i < n_member; ++i) {
            if (!member.buf[i].Read(p, end)) return false;
            p = member.buf[i].End;
        }
    }
    return true;
}

// ---- ReadPacket_S2C_CREATE_CHANNEL_RESULT  (reads)
ReadPacket_S2C_CREATE_CHANNEL_RESULT::ReadPacket_S2C_CREATE_CHANNEL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    channelId = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_CREATE_CHANNEL_RESULT::~ReadPacket_S2C_CREATE_CHANNEL_RESULT()
{
}

bool ReadPacket_S2C_CREATE_CHANNEL_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_S2C_DEACTIVATE_VOICECHAT_RESULT  (reads)
ReadPacket_S2C_DEACTIVATE_VOICECHAT_RESULT::ReadPacket_S2C_DEACTIVATE_VOICECHAT_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    result = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_DEACTIVATE_VOICECHAT_RESULT::~ReadPacket_S2C_DEACTIVATE_VOICECHAT_RESULT()
{
}

bool ReadPacket_S2C_DEACTIVATE_VOICECHAT_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    result = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_S2C_DESTROY_CHANNEL_RESULT  (reads)
ReadPacket_S2C_DESTROY_CHANNEL_RESULT::ReadPacket_S2C_DESTROY_CHANNEL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    channelName = nullptr;
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_DESTROY_CHANNEL_RESULT::~ReadPacket_S2C_DESTROY_CHANNEL_RESULT()
{
    delete[] channelName;
    channelName = nullptr;
}

bool ReadPacket_S2C_DESTROY_CHANNEL_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    {
        if (p + 2 > end) return false;
        const uint16_t n_channelName = ReadU16(p);  p += 2;
        if ((size_t)n_channelName * 2 > (size_t)(end - p)) return false;
        delete[] channelName;  channelName = nullptr;
        channelName = new wchar_t[(size_t)n_channelName + 1];
        if (!channelName) return false;
        wmemset(channelName, 0, (size_t)n_channelName + 1);
        if (n_channelName) memcpy(channelName, p, (size_t)n_channelName * 2);
        p += (size_t)n_channelName * 2;
    }
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_GET_CHATID_RESULT  (reads)
ReadPacket_S2C_GET_CHATID_RESULT::ReadPacket_S2C_GET_CHATID_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    chatName = nullptr;
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_GET_CHATID_RESULT::~ReadPacket_S2C_GET_CHATID_RESULT()
{
    delete[] chatName;
    chatName = nullptr;
}

bool ReadPacket_S2C_GET_CHATID_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        delete[] chatName;  chatName = nullptr;
        chatName = new wchar_t[(size_t)n_chatName + 1];
        if (!chatName) return false;
        wmemset(chatName, 0, (size_t)n_chatName + 1);
        if (n_chatName) memcpy(chatName, p, (size_t)n_chatName * 2);
        p += (size_t)n_chatName * 2;
    }
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT  (reads)
ReadPacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT::ReadPacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT::~ReadPacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT()
{
}

bool ReadPacket_S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ---- ReadPacket_S2C_GET_CHAT_SERVER_ADDR_RESULT  (reads)
ReadPacket_S2C_GET_CHAT_SERVER_ADDR_RESULT::ReadPacket_S2C_GET_CHAT_SERVER_ADDR_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    ip = nullptr;
    port = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_GET_CHAT_SERVER_ADDR_RESULT::~ReadPacket_S2C_GET_CHAT_SERVER_ADDR_RESULT()
{
    delete[] ip;
    ip = nullptr;
}

bool ReadPacket_S2C_GET_CHAT_SERVER_ADDR_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    {
        if (p + 2 > end) return false;
        const uint16_t n_ip = ReadU16(p);  p += 2;
        if ((size_t)n_ip * 2 > (size_t)(end - p)) return false;
        delete[] ip;  ip = nullptr;
        ip = new wchar_t[(size_t)n_ip + 1];
        if (!ip) return false;
        wmemset(ip, 0, (size_t)n_ip + 1);
        if (n_ip) memcpy(ip, p, (size_t)n_ip * 2);
        p += (size_t)n_ip * 2;
    }
    if (p + 4 > end) return false;
    port = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT  (reads)
ReadPacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT::ReadPacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    Key = nullptr;
    KeyLen = int32_t(0);
    signature = nullptr;
    signatureLen = int32_t(0);
    range = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT::~ReadPacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT()
{
    delete[] Key;
    Key = nullptr;
    delete[] signature;
    signature = nullptr;
}

bool ReadPacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    {
        if (p + 2 > end) return false;
        const uint16_t n_Key = ReadU16(p);  p += 2;
        if ((size_t)n_Key * 1 > (size_t)(end - p)) return false;
        KeyLen = n_Key;
        delete[] (unsigned char*)Key;  Key = nullptr;
        Key = (unsigned char*)new unsigned char[(size_t)n_Key + 1];
        if (!Key) return false;
        memset(Key, 0, (size_t)n_Key + 1);
        if (n_Key) memcpy(Key, p, (size_t)n_Key * 1);
        p += (size_t)n_Key * 1;
    }
    {
        if (p + 2 > end) return false;
        const uint16_t n_signature = ReadU16(p);  p += 2;
        if ((size_t)n_signature * 1 > (size_t)(end - p)) return false;
        signatureLen = n_signature;
        delete[] (unsigned char*)signature;  signature = nullptr;
        signature = (unsigned char*)new unsigned char[(size_t)n_signature + 1];
        if (!signature) return false;
        memset(signature, 0, (size_t)n_signature + 1);
        if (n_signature) memcpy(signature, p, (size_t)n_signature * 1);
        p += (size_t)n_signature * 1;
    }
    if (p + 4 > end) return false;
    range = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_GET_USER_GAME_INFO_RESULT  (reads)
ReadPacket_S2C_GET_USER_GAME_INFO_RESULT::ReadPacket_S2C_GET_USER_GAME_INFO_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    gameID = uint32_t(0);
    chClass = uint32_t(0);
    chGender = uint8_t(0);
    chLevel = uint32_t(0);
    chGuild = uint32_t(0);
    chIsGMaster = uint8_t(0);
    chGDD = nullptr;
    chGDDLen = int32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_GET_USER_GAME_INFO_RESULT::~ReadPacket_S2C_GET_USER_GAME_INFO_RESULT()
{
    delete[] chGDD;
    chGDD = nullptr;
}

bool ReadPacket_S2C_GET_USER_GAME_INFO_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    gameID = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    chClass = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    chGender = (uint8_t)ReadU8(p);  p += 1;
    if (p + 4 > end) return false;
    chLevel = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    chGuild = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    chIsGMaster = (uint8_t)ReadU8(p);  p += 1;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chGDD = ReadU16(p);  p += 2;
        if ((size_t)n_chGDD * 1 > (size_t)(end - p)) return false;
        chGDDLen = n_chGDD;
        delete[] (unsigned char*)chGDD;  chGDD = nullptr;
        chGDD = (unsigned char*)new unsigned char[(size_t)n_chGDD + 1];
        if (!chGDD) return false;
        memset(chGDD, 0, (size_t)n_chGDD + 1);
        if (n_chGDD) memcpy(chGDD, p, (size_t)n_chGDD * 1);
        p += (size_t)n_chGDD * 1;
    }
    return true;
}

// ---- ReadPacket_S2C_GM_LOGIN_RESULT  (reads)
ReadPacket_S2C_GM_LOGIN_RESULT::ReadPacket_S2C_GM_LOGIN_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    gmUid = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_GM_LOGIN_RESULT::~ReadPacket_S2C_GM_LOGIN_RESULT()
{
}

bool ReadPacket_S2C_GM_LOGIN_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_JOINED_CHANNEL  (reads)
ReadPacket_S2C_JOINED_CHANNEL::ReadPacket_S2C_JOINED_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    recvGameUserId = uint64_t(0);
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    clientType = uint16_t(0);
    chatName = nullptr;
    playncName = nullptr;
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_JOINED_CHANNEL::~ReadPacket_S2C_JOINED_CHANNEL()
{
    delete[] chatName;
    chatName = nullptr;
    delete[] playncName;
    playncName = nullptr;
}

bool ReadPacket_S2C_JOINED_CHANNEL::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 8 > end) return false;
    recvGameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 2 > end) return false;
    clientType = (uint16_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        delete[] chatName;  chatName = nullptr;
        chatName = new wchar_t[(size_t)n_chatName + 1];
        if (!chatName) return false;
        wmemset(chatName, 0, (size_t)n_chatName + 1);
        if (n_chatName) memcpy(chatName, p, (size_t)n_chatName * 2);
        p += (size_t)n_chatName * 2;
    }
    {
        if (p + 2 > end) return false;
        const uint16_t n_playncName = ReadU16(p);  p += 2;
        if ((size_t)n_playncName * 2 > (size_t)(end - p)) return false;
        delete[] playncName;  playncName = nullptr;
        playncName = new wchar_t[(size_t)n_playncName + 1];
        if (!playncName) return false;
        wmemset(playncName, 0, (size_t)n_playncName + 1);
        if (n_playncName) memcpy(playncName, p, (size_t)n_playncName * 2);
        p += (size_t)n_playncName * 2;
    }
    return true;
}

// ---- ReadPacket_S2C_JOIN_CHANNEL_RESULT  (reads)
ReadPacket_S2C_JOIN_CHANNEL_RESULT::ReadPacket_S2C_JOIN_CHANNEL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    channelId = uint32_t(0);
    isPublic = uint8_t(0);
    password = nullptr;
    maxMember = uint16_t(0);
    opGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_JOIN_CHANNEL_RESULT::~ReadPacket_S2C_JOIN_CHANNEL_RESULT()
{
    delete[] password;
    password = nullptr;
}

bool ReadPacket_S2C_JOIN_CHANNEL_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    isPublic = (uint8_t)ReadU8(p);  p += 1;
    {
        if (p + 2 > end) return false;
        const uint16_t n_password = ReadU16(p);  p += 2;
        if ((size_t)n_password * 2 > (size_t)(end - p)) return false;
        delete[] password;  password = nullptr;
        password = new wchar_t[(size_t)n_password + 1];
        if (!password) return false;
        wmemset(password, 0, (size_t)n_password + 1);
        if (n_password) memcpy(password, p, (size_t)n_password * 2);
        p += (size_t)n_password * 2;
    }
    if (p + 2 > end) return false;
    maxMember = (uint16_t)ReadU16(p);  p += 2;
    if (p + 8 > end) return false;
    opGameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_member = ReadU16(p);  p += 2;
        member.Release();
        if (!member.alloc(n_member)) return false;
        for (int i = 0; i < n_member; ++i) {
            if (!member.buf[i].Read(p, end)) return false;
            p = member.buf[i].End;
        }
    }
    return true;
}

// ---- ReadPacket_S2C_JOIN_OPEN_CHANNEL_RESULT  (reads)
ReadPacket_S2C_JOIN_OPEN_CHANNEL_RESULT::ReadPacket_S2C_JOIN_OPEN_CHANNEL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    channelId = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_JOIN_OPEN_CHANNEL_RESULT::~ReadPacket_S2C_JOIN_OPEN_CHANNEL_RESULT()
{
}

bool ReadPacket_S2C_JOIN_OPEN_CHANNEL_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_S2C_KICK  (reads)
ReadPacket_S2C_KICK::ReadPacket_S2C_KICK()
{
    _length = 0;
    _type = PACKET_ID;
    recvGameUserId = uint64_t(0);
    cause = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_KICK::~ReadPacket_S2C_KICK()
{
}

bool ReadPacket_S2C_KICK::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 8 > end) return false;
    recvGameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 2 > end) return false;
    cause = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_LEFT_CHANNEL  (reads)
ReadPacket_S2C_LEFT_CHANNEL::ReadPacket_S2C_LEFT_CHANNEL()
{
    _length = 0;
    _type = PACKET_ID;
    recvGameUserId = uint64_t(0);
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    newOpGameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_LEFT_CHANNEL::~ReadPacket_S2C_LEFT_CHANNEL()
{
}

bool ReadPacket_S2C_LEFT_CHANNEL::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 8 > end) return false;
    recvGameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    newOpGameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_banned = ReadU16(p);  p += 2;
        banned.Release();
        if (!banned.alloc(n_banned)) return false;
        for (int i = 0; i < n_banned; ++i) {
            if (!banned.buf[i].Read(p, end)) return false;
            p = banned.buf[i].End;
        }
    }
    return true;
}

// ---- ReadPacket_S2C_LOGIN_RESULT  (reads)
ReadPacket_S2C_LOGIN_RESULT::ReadPacket_S2C_LOGIN_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    nextSeed = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_LOGIN_RESULT::~ReadPacket_S2C_LOGIN_RESULT()
{
}

bool ReadPacket_S2C_LOGIN_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    if (p + 2 > end) return false;
    nextSeed = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_LOGIN_STATES_BY_CHATID_RESULT  (reads)
ReadPacket_S2C_LOGIN_STATES_BY_CHATID_RESULT::ReadPacket_S2C_LOGIN_STATES_BY_CHATID_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    chatName = nullptr;
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_LOGIN_STATES_BY_CHATID_RESULT::~ReadPacket_S2C_LOGIN_STATES_BY_CHATID_RESULT()
{
    delete[] chatName;
    chatName = nullptr;
}

bool ReadPacket_S2C_LOGIN_STATES_BY_CHATID_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        delete[] chatName;  chatName = nullptr;
        chatName = new wchar_t[(size_t)n_chatName + 1];
        if (!chatName) return false;
        wmemset(chatName, 0, (size_t)n_chatName + 1);
        if (n_chatName) memcpy(chatName, p, (size_t)n_chatName * 2);
        p += (size_t)n_chatName * 2;
    }
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT  (reads)
ReadPacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT::ReadPacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    chatName = nullptr;
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT::~ReadPacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT()
{
    delete[] chatName;
    chatName = nullptr;
}

bool ReadPacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        delete[] chatName;  chatName = nullptr;
        chatName = new wchar_t[(size_t)n_chatName + 1];
        if (!chatName) return false;
        wmemset(chatName, 0, (size_t)n_chatName + 1);
        if (n_chatName) memcpy(chatName, p, (size_t)n_chatName * 2);
        p += (size_t)n_chatName * 2;
    }
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_MUTE_USER_RESULT  (reads)
ReadPacket_S2C_MUTE_USER_RESULT::ReadPacket_S2C_MUTE_USER_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    result = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_MUTE_USER_RESULT::~ReadPacket_S2C_MUTE_USER_RESULT()
{
}

bool ReadPacket_S2C_MUTE_USER_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    result = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_S2C_READY_CHATID_RESULT  (reads)
ReadPacket_S2C_READY_CHATID_RESULT::ReadPacket_S2C_READY_CHATID_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_READY_CHATID_RESULT::~ReadPacket_S2C_READY_CHATID_RESULT()
{
}

bool ReadPacket_S2C_READY_CHATID_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_REQUEST_KICK_RESULT  (reads)
ReadPacket_S2C_REQUEST_KICK_RESULT::ReadPacket_S2C_REQUEST_KICK_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_REQUEST_KICK_RESULT::~ReadPacket_S2C_REQUEST_KICK_RESULT()
{
}

bool ReadPacket_S2C_REQUEST_KICK_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT  (reads)
ReadPacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT::ReadPacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    matchCount = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT::~ReadPacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT()
{
}

bool ReadPacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    matchCount = (uint16_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_channel = ReadU16(p);  p += 2;
        channel.Release();
        if (!channel.alloc(n_channel)) return false;
        for (int i = 0; i < n_channel; ++i) {
            if (!channel.buf[i].Read(p, end)) return false;
            p = channel.buf[i].End;
        }
    }
    return true;
}

// ---- ReadPacket_S2C_SEARCH_CHANNEL_RESULT  (reads)
ReadPacket_S2C_SEARCH_CHANNEL_RESULT::ReadPacket_S2C_SEARCH_CHANNEL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    matchCount = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_SEARCH_CHANNEL_RESULT::~ReadPacket_S2C_SEARCH_CHANNEL_RESULT()
{
}

bool ReadPacket_S2C_SEARCH_CHANNEL_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    matchCount = (uint16_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_channel = ReadU16(p);  p += 2;
        channel.Release();
        if (!channel.alloc(n_channel)) return false;
        for (int i = 0; i < n_channel; ++i) {
            if (!channel.buf[i].Read(p, end)) return false;
            p = channel.buf[i].End;
        }
    }
    return true;
}

// ---- ReadPacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT  (reads)
ReadPacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT::ReadPacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    gameServerId = uint64_t(0);
    gameUserId = uint64_t(0);
    matchCount = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT::~ReadPacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT()
{
}

bool ReadPacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameServerId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 2 > end) return false;
    matchCount = (uint16_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_channel = ReadU16(p);  p += 2;
        channel.Release();
        if (!channel.alloc(n_channel)) return false;
        for (int i = 0; i < n_channel; ++i) {
            if (!channel.buf[i].Read(p, end)) return false;
            p = channel.buf[i].End;
        }
    }
    return true;
}

// ---- ReadPacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT  (reads)
ReadPacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT::ReadPacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    gmUid = uint32_t(0);
    broadcast = uint8_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT::~ReadPacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT()
{
}

bool ReadPacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    gmUid = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    broadcast = (uint8_t)ReadU8(p);  p += 1;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_SPAMMER_REGIST_RESULT  (reads)
ReadPacket_S2C_SPAMMER_REGIST_RESULT::ReadPacket_S2C_SPAMMER_REGIST_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_SPAMMER_REGIST_RESULT::~ReadPacket_S2C_SPAMMER_REGIST_RESULT()
{
}

bool ReadPacket_S2C_SPAMMER_REGIST_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_START_VOICECHAT_RESULT  (reads)
ReadPacket_S2C_START_VOICECHAT_RESULT::ReadPacket_S2C_START_VOICECHAT_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    result = uint32_t(0);
    rendezvousServerAddr = nullptr;
    rendezvousServerPort = uint16_t(0);
    relayServerAddr = nullptr;
    relayServerPort = uint16_t(0);
    authKey = nullptr;
    roomId = uint32_t(0);
    srcId = uint32_t(0);
    mute = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_START_VOICECHAT_RESULT::~ReadPacket_S2C_START_VOICECHAT_RESULT()
{
    delete[] rendezvousServerAddr;
    rendezvousServerAddr = nullptr;
    delete[] relayServerAddr;
    relayServerAddr = nullptr;
    delete[] authKey;
    authKey = nullptr;
}

bool ReadPacket_S2C_START_VOICECHAT_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    result = (uint32_t)ReadU32(p);  p += 4;
    {
        if (p + 2 > end) return false;
        const uint16_t n_rendezvousServerAddr = ReadU16(p);  p += 2;
        if ((size_t)n_rendezvousServerAddr * 1 > (size_t)(end - p)) return false;
        delete[] rendezvousServerAddr;  rendezvousServerAddr = nullptr;
        rendezvousServerAddr = new char[(size_t)n_rendezvousServerAddr + 1];
        if (!rendezvousServerAddr) return false;
        memset(rendezvousServerAddr, 0, (size_t)n_rendezvousServerAddr + 1);
        if (n_rendezvousServerAddr) memcpy(rendezvousServerAddr, p, (size_t)n_rendezvousServerAddr * 1);
        p += (size_t)n_rendezvousServerAddr * 1;
    }
    if (p + 2 > end) return false;
    rendezvousServerPort = (uint16_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_relayServerAddr = ReadU16(p);  p += 2;
        if ((size_t)n_relayServerAddr * 1 > (size_t)(end - p)) return false;
        delete[] relayServerAddr;  relayServerAddr = nullptr;
        relayServerAddr = new char[(size_t)n_relayServerAddr + 1];
        if (!relayServerAddr) return false;
        memset(relayServerAddr, 0, (size_t)n_relayServerAddr + 1);
        if (n_relayServerAddr) memcpy(relayServerAddr, p, (size_t)n_relayServerAddr * 1);
        p += (size_t)n_relayServerAddr * 1;
    }
    if (p + 2 > end) return false;
    relayServerPort = (uint16_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_authKey = ReadU16(p);  p += 2;
        if ((size_t)n_authKey * 1 > (size_t)(end - p)) return false;
        delete[] authKey;  authKey = nullptr;
        authKey = new char[(size_t)n_authKey + 1];
        if (!authKey) return false;
        memset(authKey, 0, (size_t)n_authKey + 1);
        if (n_authKey) memcpy(authKey, p, (size_t)n_authKey * 1);
        p += (size_t)n_authKey * 1;
    }
    if (p + 4 > end) return false;
    roomId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    srcId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    mute = (uint8_t)ReadU8(p);  p += 1;
    return true;
}

// ---- ReadPacket_S2C_STOP_VOICECHAT_RESULT  (reads)
ReadPacket_S2C_STOP_VOICECHAT_RESULT::ReadPacket_S2C_STOP_VOICECHAT_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    result = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_STOP_VOICECHAT_RESULT::~ReadPacket_S2C_STOP_VOICECHAT_RESULT()
{
}

bool ReadPacket_S2C_STOP_VOICECHAT_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    result = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_S2C_UNBAN_FROM_CHANNEL_RESULT  (reads)
ReadPacket_S2C_UNBAN_FROM_CHANNEL_RESULT::ReadPacket_S2C_UNBAN_FROM_CHANNEL_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_UNBAN_FROM_CHANNEL_RESULT::~ReadPacket_S2C_UNBAN_FROM_CHANNEL_RESULT()
{
}

bool ReadPacket_S2C_UNBAN_FROM_CHANNEL_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_UNMUTE_USER_RESULT  (reads)
ReadPacket_S2C_UNMUTE_USER_RESULT::ReadPacket_S2C_UNMUTE_USER_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    result = uint32_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_UNMUTE_USER_RESULT::~ReadPacket_S2C_UNMUTE_USER_RESULT()
{
}

bool ReadPacket_S2C_UNMUTE_USER_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    result = (uint32_t)ReadU32(p);  p += 4;
    return true;
}

// ---- ReadPacket_S2C_USER_MUTED  (reads)
ReadPacket_S2C_USER_MUTED::ReadPacket_S2C_USER_MUTED()
{
    _length = 0;
    _type = PACKET_ID;
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_USER_MUTED::~ReadPacket_S2C_USER_MUTED()
{
}

bool ReadPacket_S2C_USER_MUTED::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ---- ReadPacket_S2C_USER_UNMUTED  (reads)
ReadPacket_S2C_USER_UNMUTED::ReadPacket_S2C_USER_UNMUTED()
{
    _length = 0;
    _type = PACKET_ID;
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_USER_UNMUTED::~ReadPacket_S2C_USER_UNMUTED()
{
}

bool ReadPacket_S2C_USER_UNMUTED::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ---- ReadPacket_S2C_VERSION_INFO_RESULT  (reads)
ReadPacket_S2C_VERSION_INFO_RESULT::ReadPacket_S2C_VERSION_INFO_RESULT()
{
    _length = 0;
    _type = PACKET_ID;
    msgIndex = uint32_t(0);
    result = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_VERSION_INFO_RESULT::~ReadPacket_S2C_VERSION_INFO_RESULT()
{
}

bool ReadPacket_S2C_VERSION_INFO_RESULT::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    msgIndex = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    result = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_VOICECHAT_ACTIVATED  (reads)
ReadPacket_S2C_VOICECHAT_ACTIVATED::ReadPacket_S2C_VOICECHAT_ACTIVATED()
{
    _length = 0;
    _type = PACKET_ID;
    channelId = uint32_t(0);
    transportType = uint8_t(0);
    maxSpeaker = uint32_t(0);
    muteType = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_VOICECHAT_ACTIVATED::~ReadPacket_S2C_VOICECHAT_ACTIVATED()
{
}

bool ReadPacket_S2C_VOICECHAT_ACTIVATED::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    transportType = (uint8_t)ReadU8(p);  p += 1;
    if (p + 4 > end) return false;
    maxSpeaker = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    muteType = (uint8_t)ReadU8(p);  p += 1;
    return true;
}

// ---- ReadPacket_S2C_VOICECHAT_DEACTIVATED  (reads)
ReadPacket_S2C_VOICECHAT_DEACTIVATED::ReadPacket_S2C_VOICECHAT_DEACTIVATED()
{
    _length = 0;
    _type = PACKET_ID;
    channelId = uint32_t(0);
    cause = uint16_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_VOICECHAT_DEACTIVATED::~ReadPacket_S2C_VOICECHAT_DEACTIVATED()
{
}

bool ReadPacket_S2C_VOICECHAT_DEACTIVATED::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 2 > end) return false;
    cause = (uint16_t)ReadU16(p);  p += 2;
    return true;
}

// ---- ReadPacket_S2C_VOICECHAT_PROPERTY_CHANGED  (reads)
ReadPacket_S2C_VOICECHAT_PROPERTY_CHANGED::ReadPacket_S2C_VOICECHAT_PROPERTY_CHANGED()
{
    _length = 0;
    _type = PACKET_ID;
    channelId = uint32_t(0);
    maxSpeaker = uint32_t(0);
    muteType = uint8_t(0);
    propertyFlag = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_VOICECHAT_PROPERTY_CHANGED::~ReadPacket_S2C_VOICECHAT_PROPERTY_CHANGED()
{
}

bool ReadPacket_S2C_VOICECHAT_PROPERTY_CHANGED::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 4 > end) return false;
    maxSpeaker = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    muteType = (uint8_t)ReadU8(p);  p += 1;
    if (p + 1 > end) return false;
    propertyFlag = (uint8_t)ReadU8(p);  p += 1;
    return true;
}

// ---- ReadPacket_S2C_VOICECHAT_STARTED  (reads)
ReadPacket_S2C_VOICECHAT_STARTED::ReadPacket_S2C_VOICECHAT_STARTED()
{
    _length = 0;
    _type = PACKET_ID;
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    srcId = uint32_t(0);
    mute = uint8_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_VOICECHAT_STARTED::~ReadPacket_S2C_VOICECHAT_STARTED()
{
}

bool ReadPacket_S2C_VOICECHAT_STARTED::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 4 > end) return false;
    srcId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 1 > end) return false;
    mute = (uint8_t)ReadU8(p);  p += 1;
    return true;
}

// ---- ReadPacket_S2C_VOICECHAT_STOPPED  (reads)
ReadPacket_S2C_VOICECHAT_STOPPED::ReadPacket_S2C_VOICECHAT_STOPPED()
{
    _length = 0;
    _type = PACKET_ID;
    channelId = uint32_t(0);
    gameUserId = uint64_t(0);
    // _P_String / _P_StringA / _P_Binary / _P_VarArray / ncUuid members: own default constructors
}

ReadPacket_S2C_VOICECHAT_STOPPED::~ReadPacket_S2C_VOICECHAT_STOPPED()
{
}

bool ReadPacket_S2C_VOICECHAT_STOPPED::Read(const unsigned char* buffer)
{
    if (!buffer) return false;
    const unsigned char* p = buffer;
    _length = (int32_t)ReadU16(p);  p += 2;
    if (_length < 4) return false;
    const unsigned char* end = buffer + _length;
    if (p + 2 > end) return false;
    _type = (int32_t)ReadU16(p);  p += 2;
    if (p + 4 > end) return false;
    channelId = (uint32_t)ReadU32(p);  p += 4;
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    return true;
}

// ============================================================================================================
// Element structs
// ============================================================================================================

Read_S2C_CHANNEL_BANNED_MEMBER_S_banned::Read_S2C_CHANNEL_BANNED_MEMBER_S_banned()
{
    gameUserId = uint64_t(0);
    chatName = nullptr;
    End = nullptr;
    // _P_* members: own default constructors
}

Read_S2C_CHANNEL_BANNED_MEMBER_S_banned::~Read_S2C_CHANNEL_BANNED_MEMBER_S_banned()
{
    delete[] chatName;
}

int Read_S2C_CHANNEL_BANNED_MEMBER_S_banned::GetLength() const
{
    uint32_t n = 0;
    n += 8;
    n += 2 + ((chatName ? (uint32_t)wcslen(chatName) : 0u)) * 2;
    return (int)n;
}

bool Read_S2C_CHANNEL_BANNED_MEMBER_S_banned::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    {
        const uint32_t n = (chatName ? (uint32_t)wcslen(chatName) : 0u);
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(chatName), (size_t)n * 2);
        p += n * 2;
    }
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Read_S2C_CHANNEL_BANNED_MEMBER_S_banned::Read(const unsigned char* p, const unsigned char* end)
{
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        delete[] chatName;  chatName = nullptr;
        chatName = new wchar_t[(size_t)n_chatName + 1];
        if (!chatName) return false;
        wmemset(chatName, 0, (size_t)n_chatName + 1);
        if (n_chatName) memcpy(chatName, p, (size_t)n_chatName * 2);
        p += (size_t)n_chatName * 2;
    }
    End = p;
    return true;
}

Write_S2C_SEARCH_CHANNEL_RESULT_S_channel::Write_S2C_SEARCH_CHANNEL_RESULT_S_channel()
{
    End = nullptr;
    // _P_* members: own default constructors
}

Write_S2C_SEARCH_CHANNEL_RESULT_S_channel::~Write_S2C_SEARCH_CHANNEL_RESULT_S_channel()
{
}

int Write_S2C_SEARCH_CHANNEL_RESULT_S_channel::GetLength() const
{
    uint32_t n = 0;
    n += 2 + (name.getLength()) * 2;
    return (int)n;
}

bool Write_S2C_SEARCH_CHANNEL_RESULT_S_channel::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    {
        const uint32_t n = name.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)name, (size_t)n * 2);
        p += n * 2;
    }
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Write_S2C_SEARCH_CHANNEL_RESULT_S_channel::Read(const unsigned char* p, const unsigned char* end)
{
    {
        if (p + 2 > end) return false;
        const uint16_t n_name = ReadU16(p);  p += 2;
        if ((size_t)n_name * 2 > (size_t)(end - p)) return false;
        if (!name.assign(p, n_name)) return false;
        p += (size_t)n_name * 2;
    }
    End = p;
    return true;
}

Read_S2C_JOIN_CHANNEL_RESULT_S_member::Read_S2C_JOIN_CHANNEL_RESULT_S_member()
{
    gameUserId = uint64_t(0);
    clientType = uint16_t(0);
    chatName = nullptr;
    playncName = nullptr;
    End = nullptr;
    // _P_* members: own default constructors
}

Read_S2C_JOIN_CHANNEL_RESULT_S_member::~Read_S2C_JOIN_CHANNEL_RESULT_S_member()
{
    delete[] chatName;
    delete[] playncName;
}

int Read_S2C_JOIN_CHANNEL_RESULT_S_member::GetLength() const
{
    uint32_t n = 0;
    n += 8;
    n += 2;
    n += 2 + ((chatName ? (uint32_t)wcslen(chatName) : 0u)) * 2;
    n += 2 + ((playncName ? (uint32_t)wcslen(playncName) : 0u)) * 2;
    return (int)n;
}

bool Read_S2C_JOIN_CHANNEL_RESULT_S_member::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU16(p, (uint16_t)clientType);  p += 2;
    {
        const uint32_t n = (chatName ? (uint32_t)wcslen(chatName) : 0u);
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(chatName), (size_t)n * 2);
        p += n * 2;
    }
    {
        const uint32_t n = (playncName ? (uint32_t)wcslen(playncName) : 0u);
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(playncName), (size_t)n * 2);
        p += n * 2;
    }
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Read_S2C_JOIN_CHANNEL_RESULT_S_member::Read(const unsigned char* p, const unsigned char* end)
{
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 2 > end) return false;
    clientType = (uint16_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        delete[] chatName;  chatName = nullptr;
        chatName = new wchar_t[(size_t)n_chatName + 1];
        if (!chatName) return false;
        wmemset(chatName, 0, (size_t)n_chatName + 1);
        if (n_chatName) memcpy(chatName, p, (size_t)n_chatName * 2);
        p += (size_t)n_chatName * 2;
    }
    {
        if (p + 2 > end) return false;
        const uint16_t n_playncName = ReadU16(p);  p += 2;
        if ((size_t)n_playncName * 2 > (size_t)(end - p)) return false;
        delete[] playncName;  playncName = nullptr;
        playncName = new wchar_t[(size_t)n_playncName + 1];
        if (!playncName) return false;
        wmemset(playncName, 0, (size_t)n_playncName + 1);
        if (n_playncName) memcpy(playncName, p, (size_t)n_playncName * 2);
        p += (size_t)n_playncName * 2;
    }
    End = p;
    return true;
}

Read_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel::Read_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel()
{
    name = nullptr;
    End = nullptr;
    // _P_* members: own default constructors
}

Read_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel::~Read_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel()
{
    delete[] name;
}

int Read_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel::GetLength() const
{
    uint32_t n = 0;
    n += 2 + ((name ? (uint32_t)wcslen(name) : 0u)) * 2;
    return (int)n;
}

bool Read_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    {
        const uint32_t n = (name ? (uint32_t)wcslen(name) : 0u);
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(name), (size_t)n * 2);
        p += n * 2;
    }
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Read_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel::Read(const unsigned char* p, const unsigned char* end)
{
    {
        if (p + 2 > end) return false;
        const uint16_t n_name = ReadU16(p);  p += 2;
        if ((size_t)n_name * 2 > (size_t)(end - p)) return false;
        delete[] name;  name = nullptr;
        name = new wchar_t[(size_t)n_name + 1];
        if (!name) return false;
        wmemset(name, 0, (size_t)n_name + 1);
        if (n_name) memcpy(name, p, (size_t)n_name * 2);
        p += (size_t)n_name * 2;
    }
    End = p;
    return true;
}

Write_S2C_CHANNEL_MEMBER_S_member::Write_S2C_CHANNEL_MEMBER_S_member()
{
    gameUserId = uint64_t(0);
    clientType = uint16_t(0);
    End = nullptr;
    // _P_* members: own default constructors
}

Write_S2C_CHANNEL_MEMBER_S_member::~Write_S2C_CHANNEL_MEMBER_S_member()
{
}

int Write_S2C_CHANNEL_MEMBER_S_member::GetLength() const
{
    uint32_t n = 0;
    n += 8;
    n += 2;
    n += 2 + (chatName.getLength()) * 2;
    n += 2 + (playncName.getLength()) * 2;
    return (int)n;
}

bool Write_S2C_CHANNEL_MEMBER_S_member::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU16(p, (uint16_t)clientType);  p += 2;
    {
        const uint32_t n = chatName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)chatName, (size_t)n * 2);
        p += n * 2;
    }
    {
        const uint32_t n = playncName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)playncName, (size_t)n * 2);
        p += n * 2;
    }
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Write_S2C_CHANNEL_MEMBER_S_member::Read(const unsigned char* p, const unsigned char* end)
{
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 2 > end) return false;
    clientType = (uint16_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        if (!chatName.assign(p, n_chatName)) return false;
        p += (size_t)n_chatName * 2;
    }
    {
        if (p + 2 > end) return false;
        const uint16_t n_playncName = ReadU16(p);  p += 2;
        if ((size_t)n_playncName * 2 > (size_t)(end - p)) return false;
        if (!playncName.assign(p, n_playncName)) return false;
        p += (size_t)n_playncName * 2;
    }
    End = p;
    return true;
}

Write_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member::Write_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member()
{
    gameUserId = uint64_t(0);
    clientType = uint16_t(0);
    End = nullptr;
    // _P_* members: own default constructors
}

Write_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member::~Write_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member()
{
}

int Write_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member::GetLength() const
{
    uint32_t n = 0;
    n += 8;
    n += 2;
    n += 2 + (chatName.getLength()) * 2;
    n += 2 + (playncName.getLength()) * 2;
    return (int)n;
}

bool Write_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU16(p, (uint16_t)clientType);  p += 2;
    {
        const uint32_t n = chatName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)chatName, (size_t)n * 2);
        p += n * 2;
    }
    {
        const uint32_t n = playncName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)playncName, (size_t)n * 2);
        p += n * 2;
    }
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Write_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member::Read(const unsigned char* p, const unsigned char* end)
{
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 2 > end) return false;
    clientType = (uint16_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        if (!chatName.assign(p, n_chatName)) return false;
        p += (size_t)n_chatName * 2;
    }
    {
        if (p + 2 > end) return false;
        const uint16_t n_playncName = ReadU16(p);  p += 2;
        if ((size_t)n_playncName * 2 > (size_t)(end - p)) return false;
        if (!playncName.assign(p, n_playncName)) return false;
        p += (size_t)n_playncName * 2;
    }
    End = p;
    return true;
}

Write_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel::Write_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel()
{
    End = nullptr;
    // _P_* members: own default constructors
}

Write_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel::~Write_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel()
{
}

int Write_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel::GetLength() const
{
    uint32_t n = 0;
    n += 2 + (name.getLength()) * 2;
    return (int)n;
}

bool Write_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    {
        const uint32_t n = name.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)name, (size_t)n * 2);
        p += n * 2;
    }
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Write_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel::Read(const unsigned char* p, const unsigned char* end)
{
    {
        if (p + 2 > end) return false;
        const uint16_t n_name = ReadU16(p);  p += 2;
        if ((size_t)n_name * 2 > (size_t)(end - p)) return false;
        if (!name.assign(p, n_name)) return false;
        p += (size_t)n_name * 2;
    }
    End = p;
    return true;
}

Read_S2C_CHANNEL_OPERATOR_CHANGED_S_banned::Read_S2C_CHANNEL_OPERATOR_CHANGED_S_banned()
{
    gameUserId = uint64_t(0);
    chatName = nullptr;
    End = nullptr;
    // _P_* members: own default constructors
}

Read_S2C_CHANNEL_OPERATOR_CHANGED_S_banned::~Read_S2C_CHANNEL_OPERATOR_CHANGED_S_banned()
{
    delete[] chatName;
}

int Read_S2C_CHANNEL_OPERATOR_CHANGED_S_banned::GetLength() const
{
    uint32_t n = 0;
    n += 8;
    n += 2 + ((chatName ? (uint32_t)wcslen(chatName) : 0u)) * 2;
    return (int)n;
}

bool Read_S2C_CHANNEL_OPERATOR_CHANGED_S_banned::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    {
        const uint32_t n = (chatName ? (uint32_t)wcslen(chatName) : 0u);
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(chatName), (size_t)n * 2);
        p += n * 2;
    }
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Read_S2C_CHANNEL_OPERATOR_CHANGED_S_banned::Read(const unsigned char* p, const unsigned char* end)
{
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        delete[] chatName;  chatName = nullptr;
        chatName = new wchar_t[(size_t)n_chatName + 1];
        if (!chatName) return false;
        wmemset(chatName, 0, (size_t)n_chatName + 1);
        if (n_chatName) memcpy(chatName, p, (size_t)n_chatName * 2);
        p += (size_t)n_chatName * 2;
    }
    End = p;
    return true;
}

Write_S2C_JOIN_CHANNEL_RESULT_S_member::Write_S2C_JOIN_CHANNEL_RESULT_S_member()
{
    gameUserId = uint64_t(0);
    clientType = uint16_t(0);
    End = nullptr;
    // _P_* members: own default constructors
}

Write_S2C_JOIN_CHANNEL_RESULT_S_member::~Write_S2C_JOIN_CHANNEL_RESULT_S_member()
{
}

int Write_S2C_JOIN_CHANNEL_RESULT_S_member::GetLength() const
{
    uint32_t n = 0;
    n += 8;
    n += 2;
    n += 2 + (chatName.getLength()) * 2;
    n += 2 + (playncName.getLength()) * 2;
    return (int)n;
}

bool Write_S2C_JOIN_CHANNEL_RESULT_S_member::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU16(p, (uint16_t)clientType);  p += 2;
    {
        const uint32_t n = chatName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)chatName, (size_t)n * 2);
        p += n * 2;
    }
    {
        const uint32_t n = playncName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)playncName, (size_t)n * 2);
        p += n * 2;
    }
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Write_S2C_JOIN_CHANNEL_RESULT_S_member::Read(const unsigned char* p, const unsigned char* end)
{
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 2 > end) return false;
    clientType = (uint16_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        if (!chatName.assign(p, n_chatName)) return false;
        p += (size_t)n_chatName * 2;
    }
    {
        if (p + 2 > end) return false;
        const uint16_t n_playncName = ReadU16(p);  p += 2;
        if ((size_t)n_playncName * 2 > (size_t)(end - p)) return false;
        if (!playncName.assign(p, n_playncName)) return false;
        p += (size_t)n_playncName * 2;
    }
    End = p;
    return true;
}

Write_S2C_CHANNEL_OPERATOR_CHANGED_S_banned::Write_S2C_CHANNEL_OPERATOR_CHANGED_S_banned()
{
    gameUserId = uint64_t(0);
    End = nullptr;
    // _P_* members: own default constructors
}

Write_S2C_CHANNEL_OPERATOR_CHANGED_S_banned::~Write_S2C_CHANNEL_OPERATOR_CHANGED_S_banned()
{
}

int Write_S2C_CHANNEL_OPERATOR_CHANGED_S_banned::GetLength() const
{
    uint32_t n = 0;
    n += 8;
    n += 2 + (chatName.getLength()) * 2;
    return (int)n;
}

bool Write_S2C_CHANNEL_OPERATOR_CHANGED_S_banned::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    {
        const uint32_t n = chatName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)chatName, (size_t)n * 2);
        p += n * 2;
    }
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Write_S2C_CHANNEL_OPERATOR_CHANGED_S_banned::Read(const unsigned char* p, const unsigned char* end)
{
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        if (!chatName.assign(p, n_chatName)) return false;
        p += (size_t)n_chatName * 2;
    }
    End = p;
    return true;
}

Write_S2C_LEFT_CHANNEL_S_banned::Write_S2C_LEFT_CHANNEL_S_banned()
{
    gameUserId = uint64_t(0);
    End = nullptr;
    // _P_* members: own default constructors
}

Write_S2C_LEFT_CHANNEL_S_banned::~Write_S2C_LEFT_CHANNEL_S_banned()
{
}

int Write_S2C_LEFT_CHANNEL_S_banned::GetLength() const
{
    uint32_t n = 0;
    n += 8;
    n += 2 + (chatName.getLength()) * 2;
    return (int)n;
}

bool Write_S2C_LEFT_CHANNEL_S_banned::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    {
        const uint32_t n = chatName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)chatName, (size_t)n * 2);
        p += n * 2;
    }
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Write_S2C_LEFT_CHANNEL_S_banned::Read(const unsigned char* p, const unsigned char* end)
{
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        if (!chatName.assign(p, n_chatName)) return false;
        p += (size_t)n_chatName * 2;
    }
    End = p;
    return true;
}

Read_S2C_LEFT_CHANNEL_S_banned::Read_S2C_LEFT_CHANNEL_S_banned()
{
    gameUserId = uint64_t(0);
    chatName = nullptr;
    End = nullptr;
    // _P_* members: own default constructors
}

Read_S2C_LEFT_CHANNEL_S_banned::~Read_S2C_LEFT_CHANNEL_S_banned()
{
    delete[] chatName;
}

int Read_S2C_LEFT_CHANNEL_S_banned::GetLength() const
{
    uint32_t n = 0;
    n += 8;
    n += 2 + ((chatName ? (uint32_t)wcslen(chatName) : 0u)) * 2;
    return (int)n;
}

bool Read_S2C_LEFT_CHANNEL_S_banned::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    {
        const uint32_t n = (chatName ? (uint32_t)wcslen(chatName) : 0u);
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(chatName), (size_t)n * 2);
        p += n * 2;
    }
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Read_S2C_LEFT_CHANNEL_S_banned::Read(const unsigned char* p, const unsigned char* end)
{
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        delete[] chatName;  chatName = nullptr;
        chatName = new wchar_t[(size_t)n_chatName + 1];
        if (!chatName) return false;
        wmemset(chatName, 0, (size_t)n_chatName + 1);
        if (n_chatName) memcpy(chatName, p, (size_t)n_chatName * 2);
        p += (size_t)n_chatName * 2;
    }
    End = p;
    return true;
}

Write_S2C_CHANNEL_BANNED_MEMBER_S_banned::Write_S2C_CHANNEL_BANNED_MEMBER_S_banned()
{
    gameUserId = uint64_t(0);
    End = nullptr;
    // _P_* members: own default constructors
}

Write_S2C_CHANNEL_BANNED_MEMBER_S_banned::~Write_S2C_CHANNEL_BANNED_MEMBER_S_banned()
{
}

int Write_S2C_CHANNEL_BANNED_MEMBER_S_banned::GetLength() const
{
    uint32_t n = 0;
    n += 8;
    n += 2 + (chatName.getLength()) * 2;
    return (int)n;
}

bool Write_S2C_CHANNEL_BANNED_MEMBER_S_banned::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    {
        const uint32_t n = chatName.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)chatName, (size_t)n * 2);
        p += n * 2;
    }
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Write_S2C_CHANNEL_BANNED_MEMBER_S_banned::Read(const unsigned char* p, const unsigned char* end)
{
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        if (!chatName.assign(p, n_chatName)) return false;
        p += (size_t)n_chatName * 2;
    }
    End = p;
    return true;
}

Read_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel::Read_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel()
{
    name = nullptr;
    End = nullptr;
    // _P_* members: own default constructors
}

Read_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel::~Read_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel()
{
    delete[] name;
}

int Read_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel::GetLength() const
{
    uint32_t n = 0;
    n += 2 + ((name ? (uint32_t)wcslen(name) : 0u)) * 2;
    return (int)n;
}

bool Read_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    {
        const uint32_t n = (name ? (uint32_t)wcslen(name) : 0u);
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(name), (size_t)n * 2);
        p += n * 2;
    }
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Read_S2C_SEARCH_JOINNED_CHANNEL_RESULT_S_channel::Read(const unsigned char* p, const unsigned char* end)
{
    {
        if (p + 2 > end) return false;
        const uint16_t n_name = ReadU16(p);  p += 2;
        if ((size_t)n_name * 2 > (size_t)(end - p)) return false;
        delete[] name;  name = nullptr;
        name = new wchar_t[(size_t)n_name + 1];
        if (!name) return false;
        wmemset(name, 0, (size_t)n_name + 1);
        if (n_name) memcpy(name, p, (size_t)n_name * 2);
        p += (size_t)n_name * 2;
    }
    End = p;
    return true;
}

Read_S2C_SEARCH_CHANNEL_RESULT_S_channel::Read_S2C_SEARCH_CHANNEL_RESULT_S_channel()
{
    name = nullptr;
    End = nullptr;
    // _P_* members: own default constructors
}

Read_S2C_SEARCH_CHANNEL_RESULT_S_channel::~Read_S2C_SEARCH_CHANNEL_RESULT_S_channel()
{
    delete[] name;
}

int Read_S2C_SEARCH_CHANNEL_RESULT_S_channel::GetLength() const
{
    uint32_t n = 0;
    n += 2 + ((name ? (uint32_t)wcslen(name) : 0u)) * 2;
    return (int)n;
}

bool Read_S2C_SEARCH_CHANNEL_RESULT_S_channel::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    {
        const uint32_t n = (name ? (uint32_t)wcslen(name) : 0u);
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(name), (size_t)n * 2);
        p += n * 2;
    }
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Read_S2C_SEARCH_CHANNEL_RESULT_S_channel::Read(const unsigned char* p, const unsigned char* end)
{
    {
        if (p + 2 > end) return false;
        const uint16_t n_name = ReadU16(p);  p += 2;
        if ((size_t)n_name * 2 > (size_t)(end - p)) return false;
        delete[] name;  name = nullptr;
        name = new wchar_t[(size_t)n_name + 1];
        if (!name) return false;
        wmemset(name, 0, (size_t)n_name + 1);
        if (n_name) memcpy(name, p, (size_t)n_name * 2);
        p += (size_t)n_name * 2;
    }
    End = p;
    return true;
}

Read_S2C_CHANNEL_MEMBER_S_member::Read_S2C_CHANNEL_MEMBER_S_member()
{
    gameUserId = uint64_t(0);
    clientType = uint16_t(0);
    chatName = nullptr;
    playncName = nullptr;
    End = nullptr;
    // _P_* members: own default constructors
}

Read_S2C_CHANNEL_MEMBER_S_member::~Read_S2C_CHANNEL_MEMBER_S_member()
{
    delete[] chatName;
    delete[] playncName;
}

int Read_S2C_CHANNEL_MEMBER_S_member::GetLength() const
{
    uint32_t n = 0;
    n += 8;
    n += 2;
    n += 2 + ((chatName ? (uint32_t)wcslen(chatName) : 0u)) * 2;
    n += 2 + ((playncName ? (uint32_t)wcslen(playncName) : 0u)) * 2;
    return (int)n;
}

bool Read_S2C_CHANNEL_MEMBER_S_member::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU16(p, (uint16_t)clientType);  p += 2;
    {
        const uint32_t n = (chatName ? (uint32_t)wcslen(chatName) : 0u);
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(chatName), (size_t)n * 2);
        p += n * 2;
    }
    {
        const uint32_t n = (playncName ? (uint32_t)wcslen(playncName) : 0u);
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(playncName), (size_t)n * 2);
        p += n * 2;
    }
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Read_S2C_CHANNEL_MEMBER_S_member::Read(const unsigned char* p, const unsigned char* end)
{
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 2 > end) return false;
    clientType = (uint16_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        delete[] chatName;  chatName = nullptr;
        chatName = new wchar_t[(size_t)n_chatName + 1];
        if (!chatName) return false;
        wmemset(chatName, 0, (size_t)n_chatName + 1);
        if (n_chatName) memcpy(chatName, p, (size_t)n_chatName * 2);
        p += (size_t)n_chatName * 2;
    }
    {
        if (p + 2 > end) return false;
        const uint16_t n_playncName = ReadU16(p);  p += 2;
        if ((size_t)n_playncName * 2 > (size_t)(end - p)) return false;
        delete[] playncName;  playncName = nullptr;
        playncName = new wchar_t[(size_t)n_playncName + 1];
        if (!playncName) return false;
        wmemset(playncName, 0, (size_t)n_playncName + 1);
        if (n_playncName) memcpy(playncName, p, (size_t)n_playncName * 2);
        p += (size_t)n_playncName * 2;
    }
    End = p;
    return true;
}

Write_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel::Write_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel()
{
    End = nullptr;
    // _P_* members: own default constructors
}

Write_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel::~Write_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel()
{
}

int Write_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel::GetLength() const
{
    uint32_t n = 0;
    n += 2 + (name.getLength()) * 2;
    return (int)n;
}

bool Write_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    {
        const uint32_t n = name.getLength();
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(const wchar_t*)name, (size_t)n * 2);
        p += n * 2;
    }
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Write_S2C_SEARCH_CHANNEL_BY_GM_RESULT_S_channel::Read(const unsigned char* p, const unsigned char* end)
{
    {
        if (p + 2 > end) return false;
        const uint16_t n_name = ReadU16(p);  p += 2;
        if ((size_t)n_name * 2 > (size_t)(end - p)) return false;
        if (!name.assign(p, n_name)) return false;
        p += (size_t)n_name * 2;
    }
    End = p;
    return true;
}

Read_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member::Read_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member()
{
    gameUserId = uint64_t(0);
    clientType = uint16_t(0);
    chatName = nullptr;
    playncName = nullptr;
    End = nullptr;
    // _P_* members: own default constructors
}

Read_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member::~Read_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member()
{
    delete[] chatName;
    delete[] playncName;
}

int Read_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member::GetLength() const
{
    uint32_t n = 0;
    n += 8;
    n += 2;
    n += 2 + ((chatName ? (uint32_t)wcslen(chatName) : 0u)) * 2;
    n += 2 + ((playncName ? (uint32_t)wcslen(playncName) : 0u)) * 2;
    return (int)n;
}

bool Read_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    WriteU64(p, (uint64_t)gameUserId);  p += 8;
    WriteU16(p, (uint16_t)clientType);  p += 2;
    {
        const uint32_t n = (chatName ? (uint32_t)wcslen(chatName) : 0u);
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(chatName), (size_t)n * 2);
        p += n * 2;
    }
    {
        const uint32_t n = (playncName ? (uint32_t)wcslen(playncName) : 0u);
        WriteU16(p, (uint16_t)n);  p += 2;
        if (n) memcpy(p, (const void*)(playncName), (size_t)n * 2);
        p += n * 2;
    }
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Read_S2C_CREATE_AND_JOIN_CHANNEL_RESULT_S_member::Read(const unsigned char* p, const unsigned char* end)
{
    if (p + 8 > end) return false;
    gameUserId = (uint64_t)ReadU64(p);  p += 8;
    if (p + 2 > end) return false;
    clientType = (uint16_t)ReadU16(p);  p += 2;
    {
        if (p + 2 > end) return false;
        const uint16_t n_chatName = ReadU16(p);  p += 2;
        if ((size_t)n_chatName * 2 > (size_t)(end - p)) return false;
        delete[] chatName;  chatName = nullptr;
        chatName = new wchar_t[(size_t)n_chatName + 1];
        if (!chatName) return false;
        wmemset(chatName, 0, (size_t)n_chatName + 1);
        if (n_chatName) memcpy(chatName, p, (size_t)n_chatName * 2);
        p += (size_t)n_chatName * 2;
    }
    {
        if (p + 2 > end) return false;
        const uint16_t n_playncName = ReadU16(p);  p += 2;
        if ((size_t)n_playncName * 2 > (size_t)(end - p)) return false;
        delete[] playncName;  playncName = nullptr;
        playncName = new wchar_t[(size_t)n_playncName + 1];
        if (!playncName) return false;
        wmemset(playncName, 0, (size_t)n_playncName + 1);
        if (n_playncName) memcpy(playncName, p, (size_t)n_playncName * 2);
        p += (size_t)n_playncName * 2;
    }
    End = p;
    return true;
}

Write_A2M_GET_RUN_TIME_INFO_RESULT_S_info::Write_A2M_GET_RUN_TIME_INFO_RESULT_S_info()
{
    value = uint32_t(0);
    End = nullptr;
    // _P_* members: own default constructors
}

Write_A2M_GET_RUN_TIME_INFO_RESULT_S_info::~Write_A2M_GET_RUN_TIME_INFO_RESULT_S_info()
{
}

int Write_A2M_GET_RUN_TIME_INFO_RESULT_S_info::GetLength() const
{
    uint32_t n = 0;
    n += 4;
    return (int)n;
}

bool Write_A2M_GET_RUN_TIME_INFO_RESULT_S_info::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    WriteU32(p, (uint32_t)value);  p += 4;
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Write_A2M_GET_RUN_TIME_INFO_RESULT_S_info::Read(const unsigned char* p, const unsigned char* end)
{
    if (p + 4 > end) return false;
    value = (uint32_t)ReadU32(p);  p += 4;
    End = p;
    return true;
}

Read_A2M_GET_RUN_TIME_INFO_RESULT_S_info::Read_A2M_GET_RUN_TIME_INFO_RESULT_S_info()
{
    value = uint32_t(0);
    End = nullptr;
    // _P_* members: own default constructors
}

Read_A2M_GET_RUN_TIME_INFO_RESULT_S_info::~Read_A2M_GET_RUN_TIME_INFO_RESULT_S_info()
{
}

int Read_A2M_GET_RUN_TIME_INFO_RESULT_S_info::GetLength() const
{
    uint32_t n = 0;
    n += 4;
    return (int)n;
}

bool Read_A2M_GET_RUN_TIME_INFO_RESULT_S_info::Write(unsigned char* p)
{
    const unsigned char* const p0 = p;
    WriteU32(p, (uint32_t)value);  p += 4;
    End = p;
    return p == p0 + (size_t)GetLength();
}

bool Read_A2M_GET_RUN_TIME_INFO_RESULT_S_info::Read(const unsigned char* p, const unsigned char* end)
{
    if (p + 4 > end) return false;
    value = (uint32_t)ReadU32(p);  p += 4;
    End = p;
    return true;
}
