// ============================================================================
// framework/PacketParser.h — TCP length-prefix framing.
// Original layout: class PacketParser (sizeof 0x38), udts.txt L4341-L4360.
// Framing (REPORT_framework.md §4.5/§5.1): first 2 bytes are a LITTLE-ENDIAN
// SIGNED 16-bit TOTAL length (header included).  Header length is 2.
// ParseData returns 0 on success, -1 on malformed input / allocation failure.
// ============================================================================
#pragma once
#include "Packet.h"
#include "PacketPool.h"

class PacketParser;

// Original vtable: GetPacketLength @ +0, PacketHandler @ +8 (udts L4492).
class PacketParserHandler
{
public:
    virtual ~PacketParserHandler() {}
    // Default: sign-extended int16 total length at buf[0] (rva 0x37F90).
    virtual int  GetPacketLength(PacketParser* parser, char* data);
    virtual void PacketHandler(PacketParser* parser, Packet* packet) = 0;
};

class PacketParser
{
public:
    static PacketParser* Create(int headerLength, PacketParserHandler* handler, PacketPool* pool); // rva 0x561C0
    int  InitPacketParser();                                                                        // rva 0x56170
    void Destroy();                                                                                 // rva 0x56270
    int  ResetParser();                                                                             // rva 0x562D0
    int  ParseData(char* data, int len);                                                            // rva 0x56310

    void SetAppData(void* appData) { appData_ = appData; }
    void* GetAppData() const { return appData_; }
    PacketPool* GetPool() const { return packetPool_; }
    PacketParserHandler* GetHandler() const { return packetParserHandler_; }

    int32_t              packetHeaderLength_;   // +0x00
    PacketParserHandler* packetParserHandler_;  // +0x08
    PacketPool*          packetPool_;           // +0x10
    int32_t              packetOffset_;         // +0x18
    unsigned char        _pad[4];               // +0x1c
    char*                packetHeader_;         // +0x20
    Packet*              packet_;               // +0x28
    void*                appData_;              // +0x30
};
static_assert(sizeof(PacketParser) == 0x38, "PacketParser layout must match the PDB");
