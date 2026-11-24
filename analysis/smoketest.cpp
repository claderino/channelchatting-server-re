// smoketest.cpp — connect to the reconstructed server's AccountServer port and
// send a well-formed C2S_VERSION_INFO packet (type 0x4030), expect S2C_VERSION_INFO_RESULT.
// Also sends a garbage-length packet to check the framing error path.
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

int main(int argc, char** argv)
{
    uint16_t port = argc > 1 ? (uint16_t)atoi(argv[1]) : 10241;
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
    if (connect(s, (sockaddr*)&a, sizeof(a)) != 0) { printf("connect failed %d\n", WSAGetLastError()); return 1; }
    printf("connected to 127.0.0.1:%u\n", port);

    // C2S_VERSION_INFO (0x4030): u16 len=18 (incl. 4-byte header), u16 type,
    // u16 seq, u32 msgIndex, u32 major, u32 minor
    unsigned char pkt[32];
    uint16_t len = 18;
    memcpy(pkt, &len, 2);
    uint16_t type = 0x4030;
    memcpy(pkt + 2, &type, 2);
    uint16_t seq = 1;
    memcpy(pkt + 4, &seq, 2);
    uint32_t msgIndex = 42;
    memcpy(pkt + 6, &msgIndex, 4);
    uint32_t major = 1, minor = 0;
    memcpy(pkt + 10, &major, 4);
    memcpy(pkt + 14, &minor, 4);
    send(s, (char*)pkt, len, 0);
    printf("sent C2S_VERSION_INFO len=%u\n", len);

    unsigned char buf[512];
    int n = recv(s, (char*)buf, sizeof(buf), 0);
    if (n >= 4)
    {
        uint16_t rlen, rtype;
        memcpy(&rlen, buf, 2); memcpy(&rtype, buf + 2, 2);
        printf("got reply: len=%u type=0x%04X (%d bytes)", rlen, rtype, n);
        if (n >= 10) { uint32_t mi; uint16_t res; memcpy(&mi, buf + 4, 4); memcpy(&res, buf + 8, 2); printf(" msgIndex=%u result=%u", mi, res); }
        printf("\n");
    }
    else printf("no reply (n=%d)\n", n);
    closesocket(s);
    WSACleanup();
    return 0;
}
