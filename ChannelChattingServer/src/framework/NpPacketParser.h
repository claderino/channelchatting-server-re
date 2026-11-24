// ============================================================================
// framework/NpPacketParser.h — webgate (NP) textual stream framing.
// Original layout: NpPacketParser sizeof 0x48 (udts.txt L4451-L4468),
// HeaderInfo sizeof 0x20 (L4470-L4478), handler L4420-L4426.
// Framing rules: REPORT_framework.md §4.6 / §5.2.
// ============================================================================
#pragma once
#include "Packet.h"
#include "PacketPool.h"

enum PARSEMODE { PARSE_NONE = 0, PARSE_HEADER = 1, PARSE_CONTENTS = 2 };
enum HEADERTYPE { HEADER_NONE = 0, HEADER_REQUEST = 1, HEADER_RESPONSE = 2 };

class NpPacketParser;
class NpPacketParserHandler
{
public:
    virtual ~NpPacketParserHandler() {}
    virtual void HandleResponse(int state, unsigned int id, char* buf, int len) {}
    virtual void HandleRequest(char* uri, unsigned int id, char* buf, int len) {}
};

class NpPacketParser
{
public:
    struct HeaderInfo
    {
        HEADERTYPE type;        // +0x00
        unsigned char _pad[4];  // +0x04
        char* uri;              // +0x08
        int32_t status;         // +0x10
        int32_t transactionId;  // +0x14
        int32_t contentlength;  // +0x18
        void Clear();
    };
    static_assert(sizeof(HeaderInfo) == 0x20, "HeaderInfo layout");

    NpPacketParser(NpPacketParserHandler* handler, PacketPool* pool); // rva 0x1D10
    ~NpPacketParser();                                                // rva 0x1D90
    static NpPacketParser* Create(NpPacketParserHandler* handler, PacketPool* pool); // 0xFEF70
    void Destroy();                                                   // 0xFEF10
    void Reset();                                                     // 0xFF600
    void ParseData(char* data, int len);                              // 0xFF000
    void ParseHeader(char* data, int len);                            // 0xFEAB0
    void ParseContents(char* data, int len);                          // 0xFE9D0

    unsigned char _vptrPad[8];       // +0x00 (vptr slot from handler base)
    PARSEMODE m_parseMode;           // +0x08
    unsigned char _pad0c[4];         // +0x0c
    HeaderInfo m_headerInfo;         // +0x10
    Packet* m_prevPacket;            // +0x30
    NpPacketParserHandler* m_npPacketParserHandler; // +0x38
    PacketPool* m_packetPool;        // +0x40
};
static_assert(sizeof(NpPacketParser) == 0x48, "NpPacketParser layout");
