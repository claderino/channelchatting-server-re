// ============================================================================
// framework/NpPacketParser.cpp — REPORT_framework.md §4.6/§5.2:
//   ParseData 0xFF000, ParseHeader 0xFEAB0, ParseContents 0xFE9D0,
//   Reset 0xFF600.  Delimiters verified in .rdata (L288521-288590).
// ============================================================================
#include "../ChannelChattingServer/src/framework/NpPacketParser.h"
#include <cstdio>
#include <cstdlib>

void NpPacketParser::HeaderInfo::Clear()
{
    type = HEADER_NONE;
    memset(_pad, 0, sizeof(_pad));
    uri = nullptr;
    status = 0;
    transactionId = 0;
    contentlength = 0;
}

NpPacketParser::NpPacketParser(NpPacketParserHandler* handler, PacketPool* pool)
    : m_parseMode(PARSE_NONE), m_prevPacket(nullptr),
      m_npPacketParserHandler(handler), m_packetPool(pool)
{
    memset(_vptrPad, 0, sizeof(_vptrPad));
    memset(_pad0c, 0, sizeof(_pad0c));
    m_headerInfo.Clear();
}

NpPacketParser::~NpPacketParser()
{
    if (m_prevPacket) { m_prevPacket->Release(); m_prevPacket = nullptr; }
}

NpPacketParser* NpPacketParser::Create(NpPacketParserHandler* handler, PacketPool* pool)
{
    if (!handler || !pool) return nullptr;
    return new (std::nothrow) NpPacketParser(handler, pool);
}

void NpPacketParser::Destroy()
{
    delete this;
}

void NpPacketParser::Reset()
{
    if (m_prevPacket) { m_prevPacket->Release(); m_prevPacket = nullptr; }
    m_parseMode = PARSE_NONE;
    m_headerInfo.Clear();
}

void NpPacketParser::ParseData(char* data, int len)
{
    // rva 0xFF000 (L288366).  Byte stream cut at message delimiters; trailing
    // bytes are stashed in m_prevPacket and prepended to the next call.
    if (!data || len <= 0 || !m_packetPool) return;

    Packet* work = nullptr;
    if (m_prevPacket)
    {
        int old = m_prevPacket->GetPacketLength();
        work = m_packetPool->AllocPacket(old + len);
        if (!work) return;
        char* buf = work->GetPacketBuffer();
        memset(buf, 0, old + len);
        if (old > 0 && m_prevPacket->GetPacketBuffer())
            memcpy(buf, m_prevPacket->GetPacketBuffer(), old);
        memcpy(buf + old, data, len);
        work->SetPacketLength(old + len);
        m_prevPacket->Release();
        m_prevPacket = nullptr;
    }
    else
    {
        work = m_packetPool->AllocPacket(len);
        if (!work) return;
        memcpy(work->GetPacketBuffer(), data, len);
        work->SetPacketLength(len);
    }

    char* begin = work->GetPacketBuffer();
    int total = work->GetPacketLength();
    fprintf(stderr, "work=%p total=%d\n", (void*)work, total);
    char* end = begin + total;
    char* start = begin;
    char* scan = begin;
    char* mark = nullptr;

    while (scan < end)
    {
        mark = nullptr;
        while (scan < end)
        {
            if (end - scan >= 4 && memcmp(scan, "\r\n\r\n", 4) == 0)
            {
                m_parseMode = PARSE_HEADER;
                memset(scan, 0, 4);
                mark = scan + 4;
                scan += 4;
                break;
            }
            if (end - scan >= 9 && _strnicmp(scan, "</Reply>", 8) == 0)
            {
                m_parseMode = PARSE_CONTENTS;
                mark = scan + 9;  // skip the tag plus one following byte ('\n')
                scan += 9;
                break;
            }
            if (end - scan >= 11 && _strnicmp(scan, "</Message>", 10) == 0)
            {
                m_parseMode = PARSE_CONTENTS;
                mark = scan + 11;
                scan += 11;
                break;
            }
            if (*scan == '}')
            {
                m_parseMode = PARSE_CONTENTS;
                mark = scan + 1;  // '}' is included in the emitted segment
                scan += 1;
                break;
            }
            ++scan;
        }
        fprintf(stderr, "iter scanOff=%d mark=%d mode=%d\n", (int)(scan-begin), mark?(int)(mark-begin):-1, (int)m_parseMode);
        if (!mark) break;
        if (mark > end) mark = end;

        if (mark > start)
        {
            int segLen = (int)(mark - start);
            Packet* seg = m_packetPool->AllocPacket(segLen);
            fprintf(stderr, "seg=%p segLen=%d\n", (void*)seg, segLen);
            if (seg)
            {
                memcpy(seg->GetPacketBuffer(), start, segLen);
                seg->SetPacketLength(segLen);
                if (m_parseMode == PARSE_HEADER)
                    ParseHeader(seg->GetPacketBuffer(), seg->GetPacketLength());
                else if (m_parseMode == PARSE_CONTENTS)
                    ParseContents(seg->GetPacketBuffer(), seg->GetPacketLength());
                fprintf(stderr, "before seg release\n");
                seg->Release();
                fprintf(stderr, "after seg release\n");
            }
        }
        start = mark;
        scan = mark;
    }

    if (!mark && start < end)
    {
        int remain = (int)(end - start);
        m_prevPacket = m_packetPool->AllocPacket(remain);
        if (m_prevPacket)
        {
            memcpy(m_prevPacket->GetPacketBuffer(), start, remain);
            m_prevPacket->SetPacketLength(remain);
        }
    }
    fprintf(stderr, "stash done, releasing work\n");
    work->Release();
    fprintf(stderr, "work released\n");
}

void NpPacketParser::ParseHeader(char* data, int len)
{
    // rva 0xFEAB0 (L288013): HTTP-like header with strtok_s.
    if (!data || len <= 0) return;
    m_headerInfo.Clear();

    char* ctx = nullptr;
    char* token0 = strtok_s(data, "\r\n", &ctx);
    if (!token0) return;

    if (strncmp(token0, "POST", 4) == 0)
    {
        char* uri = strtok_s(nullptr, " \t\n\r", &ctx);
        m_headerInfo.uri = uri;                 // valid until this segment is released
        m_headerInfo.type = HEADER_REQUEST;
    }
    else if (strncmp(token0, "GET", 3) == 0 || strncmp(token0, "HTTP", 4) == 0 ||
             strncmp(token0, "STS", 3) == 0)
    {
        m_headerInfo.type = HEADER_RESPONSE;
        m_headerInfo.status = atoi(token0 + 3);
    }
    else
    {
        m_headerInfo.type = HEADER_RESPONSE;
    }

    for (char* tok = strtok_s(nullptr, "\r\n", &ctx); tok; tok = strtok_s(nullptr, "\r\n", &ctx))
    {
        if (strncmp(tok, "s:", 2) == 0) m_headerInfo.status = atoi(tok + 2);
        else if (strncmp(tok, "t:", 2) == 0) m_headerInfo.transactionId = (unsigned int)atoi(tok + 2);
        else if (strncmp(tok, "l:", 2) == 0) m_headerInfo.contentlength = atoi(tok + 2);
        else if (_strnicmp(tok, "Content-Length:", 15) == 0) m_headerInfo.contentlength = atoi(tok + 15);
    }
}

void NpPacketParser::ParseContents(char* data, int len)
{
    // rva 0xFE9D0 (L287949): only JSON ('{') or XML ('<') bodies are dispatched.
    if (!m_npPacketParserHandler || !data || len <= 0) return;
    if (data[0] != '{' && data[0] != '<') return;

    if (m_headerInfo.type == HEADER_RESPONSE)
        m_npPacketParserHandler->HandleResponse(m_headerInfo.status,
                                                (unsigned int)m_headerInfo.transactionId,
                                                data, len);
    else if (m_headerInfo.type == HEADER_REQUEST)
        m_npPacketParserHandler->HandleRequest(m_headerInfo.uri,
                                               (unsigned int)m_headerInfo.transactionId,
                                               data, len);
}
