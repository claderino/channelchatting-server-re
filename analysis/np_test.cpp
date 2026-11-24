// np_test.cpp — minimal NP login (0x4006) against the server; expects S2C_LOGIN_RESULT
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#include <vector>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

static void PutU16(unsigned char* p, uint16_t v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); }
static void PutU32(unsigned char* p, uint32_t v) { p[0]=(unsigned char)v; p[1]=(unsigned char)(v>>8); p[2]=(unsigned char)(v>>16); p[3]=(unsigned char)(v>>24); }
static void PutU64(unsigned char* p, uint64_t v) { for (int i=0;i<8;i++) p[i]=(unsigned char)(v>>(8*i)); }
static uint16_t GetU16(const unsigned char* p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static unsigned char* PutStr16(unsigned char* p, const wchar_t* s) { size_t n = wcslen(s); PutU16(p,(uint16_t)n); p+=2; for (size_t i=0;i<n;i++){PutU16(p,(uint16_t)s[i]);p+=2;} return p; }
static unsigned char* PutStr8(unsigned char* p, const char* s) { size_t n = strlen(s); PutU16(p,(uint16_t)n); p+=2; memcpy(p,s,n); return p+n; }

static bool RecvFrame(SOCKET s, std::vector<unsigned char>& out)
{
    unsigned char hdr[2];
    if (recv(s, (char*)hdr, 2, MSG_WAITALL) != 2) return false;
    uint16_t len = GetU16(hdr);
    if (len < 4) return false;
    out.resize(len); PutU16(out.data(), len);
    return recv(s, (char*)out.data() + 2, len - 2, MSG_WAITALL) == (int)(len - 2);
}

int main()
{
    WSADATA wsa; WSAStartup(MAKEWORD(2,2), &wsa);
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(10241);
    inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
    if (connect(s, (sockaddr*)&a, sizeof(a)) != 0) { printf("connect fail %d\n", WSAGetLastError()); return 1; }
    DWORD to = 8000; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&to, sizeof(to));

    unsigned char vp[18];
    PutU16(vp, 18); PutU16(vp+2, 0x4030); PutU16(vp+4, 1);
    PutU32(vp+6, 1); PutU32(vp+10, 1); PutU32(vp+14, 0);
    send(s, (char*)vp, 18, 0);
    std::vector<unsigned char> f;
    if (!RecvFrame(s, f)) { printf("no version reply\n"); return 1; }
    printf("version reply type=0x%04X\n", GetU16(f.data()+2));

    std::vector<unsigned char> pkt(512);
    unsigned char* p = pkt.data();
    PutU16(p, 0); PutU16(p+2, 0x4006); PutU16(p+4, 2); p += 6;
    PutU32(p, 55); p += 4;
    p = PutStr16(p, L"BNS");
    PutU32(p, 1); p += 4;
    PutU64(p, 1); p += 8;
    PutU64(p, 0x9999); p += 8;
    p = PutStr16(p, L"WebTester@1.1");
    p = PutStr16(p, L"WebTester@1.1");
    PutU16(p, 0); p += 2;
    p = PutStr8(p, "tok-abc-123");
    p = PutStr8(p, "127.0.0.1");
    PutU16(pkt.data(), (uint16_t)(p - pkt.data()));
    send(s, (char*)pkt.data(), (int)(p - pkt.data()), 0);
    printf("sent NP login len=%d\n", (int)(p - pkt.data()));

    for (int i = 0; i < 5; i++)
    {
        if (!RecvFrame(s, f)) { printf("recv end/timeout i=%d wsa=%d\n", i, WSAGetLastError()); break; }
        printf("frame type=0x%04X len=%u", GetU16(f.data()+2), GetU16(f.data()));
        if (GetU16(f.data()+2) == 0x4002 && f.size() >= 10)
            printf(" result=%u", GetU16(f.data()+8));
        printf("\n");
        if (GetU16(f.data()+2) == 0x4002) break;
    }
    closesocket(s);
    return 0;
}
