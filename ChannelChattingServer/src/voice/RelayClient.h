// ============================================================================
// voice/RelayClient.h - the reconstructed Relay admin (RA) client.
//
// Wire framing (REPORT_interserver.md §9.2, RVA 0x53900/0x53CA0):
//     [u8 type][u16 length][payload ...]        little endian
//   length is the size of the WHOLE frame, including the 3-byte header.
//   Reassembly buffer cap 0x40000 bytes, single frame cap 0x803 bytes.
//   Type bytes 1..4 are both request and response opcodes:
//     1 CREATE room, 2 DESTROY room, 3 REGISTER user, 4 KICK user.
//   The first u32 of every request is the transaction id (the JobMng jobId);
//   the relay echoes it as the first u32 of the response.
//
// Response payload layouts (verified against disasm L83300..L83912):
//   type 1: u32 jobId, u32 result, u32 roomId, u32 f4,
//           u16 count, count * { u32 userId, u8 authKey[16] }
//   type 2: u32 jobId, u32 roomId, u32 result, u32 f4
//   type 3: u32 jobId, u32 roomId, u32 result, u32 srcId, u8 authKey[16]
//   type 4: u32 jobId, u32 roomId, u32 srcId,  u32 result
//   type 8: u32 roomId
//   type 0: PING (no payload)
//   (CALLBACK argument order is different from wire order - see .cpp.)
//
// Everything in here is inert unless Voice chatting is enabled in the XML.
// ============================================================================
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <cstdint>
#include <cstddef>
#include <vector>
#include <string>
#include <winsock2.h>
#include "RelayClientConfig.h"   // RelayClientConfig / RelayClientGlobalConfig

struct SessionUserInfo
{
    uint32_t userId;
    uint8_t  authKey[16];
};

struct SessionRoomConf
{
    uint32_t       usercount = 0;
    std::vector<uint32_t> userids;
    uint32_t       maxUserCount = 0;
    unsigned long  timeStamp = 0;
};

// The original throwsSerializationException (type info named
// "AVSerializationException") whenever a fixed-width field does not fit the
// received body.  We reproduce the shape so the same bounds-check idiom can be
// used when deserialising the RA responses.
struct AVSerializationException
{
    const char* what() const noexcept { return "AVSerializationException"; }
};

class RelayReader
{
public:
    RelayReader(const uint8_t* p, size_t n) : m_p(p), m_end(p + n) {}
    uint8_t  u8();
    uint16_t u16();
    uint32_t u32();
    void     bytes(uint8_t* dst, size_t n);
    size_t   remaining() const { return (size_t)(m_end - m_p); }
private:
    void require(size_t n) const;
    const uint8_t* m_p;
    const uint8_t* m_end;
};

// Sink for decoded RA responses and for outbound raw frames.  The four
// OnRelayAdm*Res callbacks complete the JobMng jobs (REPORT_voice.md §4.3).
class RelayClientListener
{
public:
    virtual ~RelayClientListener() = default;
    virtual void OnRelayAdmRoomCreateRes(uint32_t jobId, uint32_t result, uint32_t roomId,
                                         uint32_t f4, std::vector<SessionUserInfo>& users) = 0;
    virtual void OnRelayAdmRoomDestroyRes(uint32_t jobId, uint32_t result, uint32_t roomId) = 0;
    virtual void OnRelayAdmRegisterUserRes(uint32_t jobId, uint32_t result, uint32_t roomId,
                                           uint32_t srcId, uint8_t* authKey16) = 0;
    virtual void OnRelayAdmPeerKickRes(uint32_t jobId, uint32_t result, uint32_t roomId, uint32_t srcId) = 0;
    virtual void OnRelayAdmRoomDestroyed(uint32_t roomId) = 0;
    virtual void OnRelayAdmPing() {}
    virtual void OnRelayAdmPeerEnterRoom(uint32_t, uint32_t) {}
    virtual void OnRelayAdmPeerLeaveRoom(uint32_t, uint32_t) {}
    virtual void OnRelayAdmPeerEnterTimeout(uint32_t, uint32_t) {}
    virtual void OnSendRaw(const char* data, uint32_t len) = 0;   // transport
    virtual void OnDisconnected() = 0;                            // transport
};

// Interface used by RelayClientAgent (vtable slots in the original:
// CreateSessionRoom, DestroySessionRoom, RegisterUserInfoToSessionRoom,
// KickUser, OnReceive, deleting dtor at +0x28).  Connect/Disconnect/IsConnected
// are reconstruction additions so the agent can own the socket.
class IRelayClient
{
public:
    virtual ~IRelayClient() = default;
    virtual bool CreateSessionRoom(uint32_t jobId, const SessionRoomConf&) = 0;
    virtual bool DestroySessionRoom(uint32_t jobId, uint32_t roomId) = 0;
    virtual bool RegisterUserInfoToSessionRoom(uint32_t jobId, uint32_t roomId, uint32_t srcId) = 0;
    virtual bool KickUser(uint32_t jobId, uint32_t roomId, uint32_t srcId) = 0;
    virtual uint32_t OnReceive(const char* data, uint32_t len) = 0;
    virtual bool Connect(const char* addr, uint16_t port) = 0;
    virtual void Disconnect() = 0;
    virtual bool IsConnected() const = 0;

    static IRelayClient* Alloc(RelayClientListener* listener);
    static void Release(IRelayClient*& client);
};

// RelayClient.xml parsing now lives in RelayClientConfig.h/.cpp.
