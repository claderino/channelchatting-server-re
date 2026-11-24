// npprobe.cpp — feed a fake webgate reply through NpPacketParser, expect HandleResponse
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
        printf("HandleResponse status=%d seq=%u body=[%.*s]\n", status, seq, len, body);
    }
    void HandleRequest(char* uri, unsigned int, char*, int) override {}
};

int main()
{
    PacketPool* pool = PacketPool::Create(0, 1);
    MockHandler h;
    NpPacketParser* p = NpPacketParser::Create(&h, pool);
    const char* reply = "STS/1.0 200 OK\r\ns:200\r\nt:1\r\nl:33\r\n\r\n<Reply><Result>0</Result></Reply>";
    p->ParseData((char*)reply, (int)strlen(reply));
    printf("responses=%d (expect 1)\n", h.responses);
    return h.responses == 1 ? 0 : 1;
}
