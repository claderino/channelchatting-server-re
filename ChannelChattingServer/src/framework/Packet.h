// ============================================================================
// framework/Packet.h — refcounted wire buffer.  Original layout:
//   class Packet (sizeof 0x28), udts.txt L4296-L4315.
// Refcount semantics: Release() at 0 -> PacketPool::FreePacket(this)
//   (rva 0x55C40, L86753 / rva 0x56080, L87066).
// ============================================================================
#pragma once
#include "FrameworkCommon.h"

class PacketPool;

class Packet
{
public:
    Packet(PacketPool* pool, int bufferLength);
    ~Packet();

    void   Retain();
    void   Release();
    Packet* Clone();

    char*  GetPacketBuffer() const { return packetBuffer_; }                 // folded list::size, L867? / rva 0x2CA0
    int    GetPacketBufferLength() const { return packetBufferLength_; }     // rva 0x1C410
    void   SetPacketLength(int n) { packetLength_ = n; }                     // rva 0x1CE0
    int    GetPacketLength() const { return packetLength_; }                 // folded ios_base::rdstate, rva 0x1D00
    int    InitPacket();                                                     // rva 0x55C00
    void   DeinitPacket();

    PacketPool*   packetPool_;        // +0x00
    char*         packetBuffer_;      // +0x08
    int32_t       packetBufferLength_;// +0x10
    int32_t       packetLength_;      // +0x14
    unsigned long referenceCount_;    // +0x18
    unsigned char _pad[4];            // +0x1c (alignment to nextPacket_)
    Packet*       nextPacket_;        // +0x20
};
static_assert(sizeof(Packet) == 0x28, "Packet layout must match the PDB");
