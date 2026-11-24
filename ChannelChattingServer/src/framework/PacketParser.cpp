// ============================================================================
// framework/PacketParser.cpp — exact TCP framing, REPORT_framework.md §4.5
// (rva 0x56170/0x561C0/0x56270/0x562D0/0x56310, L87130..L87423).
// ============================================================================
#include "PacketParser.h"

int PacketParserHandler::GetPacketLength(PacketParser*, char* data)
{
    // movsx eax, word ptr [rax]  (rva 0x37F90, L56055-L56056)
    // Little-endian 16-bit load followed by sign extension.
    if (!data) return 0;
    uint16_t raw = (uint16_t)(unsigned char)data[0] | ((uint16_t)(unsigned char)data[1] << 8);
    return (int)(int16_t)raw;
}

PacketParser* PacketParser::Create(int headerLength, PacketParserHandler* handler, PacketPool* pool)
{
    if (headerLength < 0 || !handler || !pool) return nullptr;
    PacketParser* p = new (std::nothrow) PacketParser();
    if (!p) return nullptr;
    p->packetHeaderLength_ = headerLength;
    p->packetParserHandler_ = handler;
    p->packetPool_ = pool;
    p->packetOffset_ = 0;
    p->packetHeader_ = nullptr;
    p->packet_ = nullptr;
    p->appData_ = nullptr;
    if (p->packetHeaderLength_ > 0)
    {
        p->packetHeader_ = new (std::nothrow) char[headerLength];
        if (!p->packetHeader_) { delete p; return nullptr; }
        memset(p->packetHeader_, 0, headerLength);
    }
    return p;
}

int PacketParser::InitPacketParser()
{
    if (packetHeaderLength_ > 0 && !packetHeader_)
    {
        packetHeader_ = new (std::nothrow) char[packetHeaderLength_];
        if (!packetHeader_) return -1;
        memset(packetHeader_, 0, packetHeaderLength_);
    }
    packetOffset_ = 0;
    return 0;
}

void PacketParser::Destroy()
{
    if (packet_) { packet_->Release(); packet_ = nullptr; }
    delete[] packetHeader_;
    packetHeader_ = nullptr;
    delete this;
}

int PacketParser::ResetParser()
{
    if (packet_) { packet_->Release(); packet_ = nullptr; }
    packetOffset_ = 0;
    if (packetHeader_ && packetHeaderLength_ > 0) memset(packetHeader_, 0, packetHeaderLength_);
    return 0;
}

int PacketParser::ParseData(char* data, int len)
{
    // rva 0x56310 (L87254).  Returns 0 on success, -1 on error.
    if (!data || len <= 0) return -1;

    const int headerLen = packetHeaderLength_;
    int off = packetOffset_;
    int used = 0;

    if (off > 0)
    {
        if (headerLen > off)
        {
            // Still accumulating the length prefix.
            if (headerLen > off + len)
            {
                memmove(packetHeader_ + off, data, len);
                off += len;
                packetOffset_ = off;                 // (write-back, see IMPL notes)
                return 0;
            }
            int need = headerLen - off;
            memmove(packetHeader_ + off, data, need);
            used = need;
            off = headerLen;
            int total = packetParserHandler_->GetPacketLength(this, packetHeader_);
            if (headerLen > total) { ResetParser(); return -1; }
            packet_ = packetPool_->AllocPacket(total);
            if (!packet_) { ResetParser(); return -1; }
            memmove(packet_->GetPacketBuffer(), packetHeader_, headerLen);
        }

        // A partially-filled packet is active (either from this call or a
        // previous one).  Fill its body from the current chunk.
        if (!packet_) { ResetParser(); return -1; }
        char* buf = packet_->GetPacketBuffer();
        int total = packetParserHandler_->GetPacketLength(this, buf);
        if (headerLen > total) { ResetParser(); return -1; }
        int room = total - off;
        int left = len - used;
        int take = (room < left) ? room : left;
        if (take < 0) take = 0;
        if (take > 0) memmove(buf + off, data + used, take);
        if (room > left)
        {
            off += take;
            packetOffset_ = off;                     // (write-back, see IMPL notes)
            return 0;
        }
        packetOffset_ = 0;
        used += take;
        packet_->SetPacketLength(total);
        Packet* done = packet_;
        packet_ = nullptr;
        packetParserHandler_->PacketHandler(this, done); // consumes the Packet ref
    }

    // Whole packets contained in the remainder of this chunk.
    while (len - used > 0)
    {
        if (headerLen > len - used)
        {
            // Trailing partial header: stash it for the next ParseData call.
            memmove(packetHeader_, data + used, len - used);
            packetOffset_ = len - used;
            return 0;
        }
        int total = packetParserHandler_->GetPacketLength(this, data + used);
        if (headerLen > total) { ResetParser(); return -1; }
        packet_ = packetPool_->AllocPacket(total);
        if (!packet_) { ResetParser(); return -1; }
        memmove(packet_->GetPacketBuffer(), data + used, total);
        packet_->SetPacketLength(total);
        Packet* done = packet_;
        packet_ = nullptr;
        used += total;
        packetParserHandler_->PacketHandler(this, done);
    }
    return 0;
}
