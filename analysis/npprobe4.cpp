// npprobe4.cpp — link against the instrumented parser copy
#include <cstdio>
#include <cstring>
#include <cstdint>
#include "../ChannelChattingServer/src/framework/NpPacketParser.h"
#include "../ChannelChattingServer/src/framework/PacketPool.h"
#include "../ChannelChattingServer/src/framework/Packet.h"

struct MockHandler : NpPacketParserHandler
{
    int responses = 0;
    void HandleResponse(int status, unsigned int seq, char* body, int len) override
    {
        ++responses;
        fprintf(stderr, "HandleResponse status=%d seq=%u len=%d\n", status, seq, len);
    }
    void HandleRequest(char*, unsigned int, char*, int) override {}
};

int main(int argc, char** argv)
{
    const char* reply = "STS/1.0 200 OK\r\ns:200\r\nt:1\r\nl:0\r\n\r\n";
    PacketPool* pool = PacketPool::Create(0, 1);
    MockHandler h;
    NpPacketParser* p = NpPacketParser::Create(&h, pool);
    fprintf(stderr, "parsing %d bytes\n", (int)strlen(reply));
    p->ParseData((char*)reply, (int)strlen(reply));
    fprintf(stderr, "done responses=%d\n", h.responses);
    return 0;
}
