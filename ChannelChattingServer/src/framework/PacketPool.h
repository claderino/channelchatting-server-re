// ============================================================================
// framework/PacketPool.h — striped, refcounted pool.
// Original layout: class PacketPool (sizeof 0x28), udts.txt L4317-L4339.
// The only instantiation in this server is PacketPool::Create(0, 1): every
// AllocPacket(n) allocates a fresh n-byte Packet and FreePacket deletes it
// (REPORT_framework.md §4.5 / §7.2).
// ============================================================================
#pragma once
#include "Packet.h"

class PacketPool
{
public:
    static PacketPool* Create(int bufferLength, int count);       // rva 0x55E70
    void Destroy();                                               // rva 0x55F00

    int  PreparePacket(int n);
    Packet* AllocPacket(int length);                              // rva 0x55F50
    int  InitPacketPool();                                        // rva 0x55C60
    void DeinitPacketPool();                                      // rva 0x55D60
    void DecreaseReferenceCount();
    void FreePacket(Packet* p);                                   // rva 0x56080
    void PushFreePacket(int stripe, Packet* p);
    Packet* PopFreePacket(int stripe);

    int32_t packetBufferLength_;     // +0x00
    int32_t packetPoolCount_;        // +0x04
    int32_t referenceCount_;         // +0x08
    int32_t destroyed_;              // +0x0c
    CRITICAL_SECTION* packetLock_;   // +0x10
    Packet** freePacket_;            // +0x18
    unsigned long allocIndex_;       // +0x20
    unsigned long freeIndex_;        // +0x24
};
static_assert(sizeof(PacketPool) == 0x28, "PacketPool layout must match the PDB");
