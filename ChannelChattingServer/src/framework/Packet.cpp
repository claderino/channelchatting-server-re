// ============================================================================
// framework/Packet.cpp — see REPORT_framework.md §4.5 (rva 0x55C00/0x55C40).
// ============================================================================
#include "Packet.h"
#include "PacketPool.h"

Packet::Packet(PacketPool* pool, int bufferLength)
    : packetPool_(pool), packetBuffer_(nullptr), packetBufferLength_(bufferLength),
      packetLength_(0), referenceCount_(0), nextPacket_(nullptr)
{
}

Packet::~Packet()
{
    DeinitPacket();
}

int Packet::InitPacket()
{
    // Original: packetBuffer_ = new char[packetBufferLength_]; 0 on success,
    // -1 on allocation failure (rva 0x55C00).  Delete any previous buffer so a
    // recycled packet cannot retain a stale allocation.
    delete[] packetBuffer_;
    packetBuffer_ = nullptr;
    if (packetBufferLength_ <= 0) return 0;
    packetBuffer_ = new (std::nothrow) char[packetBufferLength_];
    return packetBuffer_ ? 0 : -1;
}

void Packet::DeinitPacket()
{
    delete[] packetBuffer_;
    packetBuffer_ = nullptr;
    packetLength_ = 0;
}

void Packet::Retain()
{
    InterlockedIncrement((volatile LONG*)&referenceCount_);
}

void Packet::Release()
{
    if (InterlockedDecrement((volatile LONG*)&referenceCount_) == 0 && packetPool_)
        packetPool_->FreePacket(this);
}

Packet* Packet::Clone()
{
    if (!packetPool_) return nullptr;
    Packet* p = packetPool_->AllocPacket(packetLength_);
    if (!p) return nullptr;
    if (packetLength_ > 0 && packetBuffer_ && p->GetPacketBuffer())
        memcpy(p->GetPacketBuffer(), packetBuffer_, packetLength_);
    p->SetPacketLength(packetLength_);
    return p;
}
