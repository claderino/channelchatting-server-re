// ============================================================================
// framework/PacketPool.cpp — REPORT_framework.md §4.5, rvas 0x55C60..0x56080.
// ============================================================================
#include "PacketPool.h"

PacketPool* PacketPool::Create(int bufferLength, int count)
{
    if (bufferLength < 0 || count <= 0) return nullptr;
    PacketPool* p = new (std::nothrow) PacketPool();
    if (!p) return nullptr;
    p->packetBufferLength_ = bufferLength;
    p->packetPoolCount_ = count;
    p->referenceCount_ = 0;
    p->destroyed_ = 0;
    p->packetLock_ = nullptr;
    p->freePacket_ = nullptr;
    p->allocIndex_ = 0xFFFFFFFFul;
    p->freeIndex_ = 0xFFFFFFFFul;
    if (p->InitPacketPool() != 0) { delete p; return nullptr; }
    return p;
}

int PacketPool::InitPacketPool()
{
    // One striped CRITICAL_SECTION and free-list head per pool slot.
    packetLock_ = new (std::nothrow) CRITICAL_SECTION[packetPoolCount_];
    freePacket_ = new (std::nothrow) Packet*[packetPoolCount_];
    if (!packetLock_ || !freePacket_) { DeinitPacketPool(); return -1; }
    for (int i = 0; i < packetPoolCount_; ++i)
    {
        InitializeCriticalSection(&packetLock_[i]);
        freePacket_[i] = nullptr;
    }
    return 0;
}

void PacketPool::DeinitPacketPool()
{
    if (freePacket_)
    {
        for (int i = 0; i < packetPoolCount_; ++i)
        {
            Packet* p = freePacket_[i];
            while (p)
            {
                Packet* next = p->nextPacket_;
                delete[] p->GetPacketBuffer();
                delete p;
                p = next;
            }
            freePacket_[i] = nullptr;
        }
    }
    if (packetLock_)
    {
        for (int i = 0; i < packetPoolCount_; ++i) DeleteCriticalSection(&packetLock_[i]);
    }
    delete[] packetLock_;  packetLock_ = nullptr;
    delete[] freePacket_;  freePacket_ = nullptr;
}

void PacketPool::Destroy()
{
    // rva 0x55F00: cmpxchg destroyed 0->1; when the last packet is freed the
    // reference count becomes -1 and the pool deletes itself.
    if (InterlockedCompareExchange((volatile LONG*)&destroyed_, 1, 0) != 0) return;
    if (InterlockedDecrement((volatile LONG*)&referenceCount_) == -1)
    {
        DeinitPacketPool();
        delete this;
    }
}

void PacketPool::DecreaseReferenceCount()
{
    if (InterlockedDecrement((volatile LONG*)&referenceCount_) == -1)
    {
        DeinitPacketPool();
        delete this;
    }
}

void PacketPool::PushFreePacket(int stripe, Packet* p)
{
    if (!packetLock_ || !freePacket_ || packetPoolCount_ <= 0) return;
    int slot = stripe % packetPoolCount_;
    EnterCriticalSection(&packetLock_[slot]);
    p->nextPacket_ = freePacket_[slot];
    freePacket_[slot] = p;
    LeaveCriticalSection(&packetLock_[slot]);
}

Packet* PacketPool::PopFreePacket(int stripe)
{
    if (!packetLock_ || !freePacket_ || packetPoolCount_ <= 0) return nullptr;
    int slot = stripe % packetPoolCount_;
    EnterCriticalSection(&packetLock_[slot]);
    Packet* p = freePacket_[slot];
    if (p)
    {
        freePacket_[slot] = p->nextPacket_;
        p->nextPacket_ = nullptr;
    }
    LeaveCriticalSection(&packetLock_[slot]);
    return p;
}

int PacketPool::PreparePacket(int n)
{
    return (n > 0 && !destroyed_ && packetBufferLength_ >= n) ? 0 : -1;
}

Packet* PacketPool::AllocPacket(int length)
{
    // rva 0x55F50 (L86978).
    if (length <= 0 || destroyed_) return nullptr;
    Packet* p = nullptr;
    if (packetBufferLength_ < length)
    {
        // Unpooled: allocate exactly 'length' bytes.  This is the branch always
        // taken by the PacketPool(0,1) instances used by this server.
        p = new (std::nothrow) Packet(this, length);
    }
    else
    {
        unsigned stripe = (unsigned)InterlockedIncrement((volatile LONG*)&allocIndex_) % (unsigned)packetPoolCount_;
        p = PopFreePacket((int)stripe);
        if (!p) p = new (std::nothrow) Packet(this, packetBufferLength_);
    }
    if (!p || p->InitPacket() != 0) { delete p; return nullptr; }
    InterlockedIncrement((volatile LONG*)&p->referenceCount_);  // caller's ref == 1
    InterlockedIncrement((volatile LONG*)&referenceCount_);
    return p;
}

void PacketPool::FreePacket(Packet* p)
{
    // rva 0x56080 (L87066).
    if (!p || p->packetPool_ != this) return;
    if (packetBufferLength_ < p->packetBufferLength_)
    {
        delete p;   // ~Packet -> DeinitPacket frees the buffer; no separate delete[]
    }
    else
    {
        unsigned stripe = (unsigned)InterlockedIncrement((volatile LONG*)&freeIndex_) % (unsigned)packetPoolCount_;
        p->nextPacket_ = nullptr;
        PushFreePacket((int)stripe, p);
    }
    DecreaseReferenceCount();
}
