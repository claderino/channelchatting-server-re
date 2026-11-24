// npprobe2.cpp — step through ParseData internals with the cpp included
#include <cstdio>
#include <cstring>
#include <cstdint>
#define private public
#include "../ChannelChattingServer/src/framework/NpPacketParser.cpp"
#undef private
#include "../ChannelChattingServer/src/framework/PacketPool.h"

struct MockHandler : NpPacketParserHandler
{
    int responses = 0;
    void HandleResponse(int status, unsigned int seq, char* body, int len) override
    {
        ++responses;
        fprintf(stderr, "HandleResponse status=%d seq=%u len=%d\n", status, seq, len);
    }
    void HandleRequest(char* uri, unsigned int, char*, int) override {}
};

int main()
{
    PacketPool* pool = PacketPool::Create(0, 1);
    MockHandler h;
    NpPacketParser* p = NpPacketParser::Create(&h, pool);
    const char* reply = "STS/1.0 200 OK\r\ns:200\r\nt:1\r\nl:33\r\n\r\n<Reply><Result>0</Result></Reply>";
    int len = (int)strlen(reply);
    fprintf(stderr, "parse %d bytes\n", len);
    p->ParseData((char*)reply, len);
    fprintf(stderr, "done, responses=%d\n", h.responses);
    return 0;
}
