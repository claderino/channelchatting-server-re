// ============================================================================
// e2e_full.cpp — full end-to-end test of the reconstructed ChannelChattingServer.
//
//  1. Fake game server connects to A2G port 10254, registers gameServerID=1,
//     answers A2G_AUTHENTICATE_USER (0x4003) with G2A_AUTHENTICATE_USER_RESULT
//     (0x4004, result=0, dbCharacterId=0x777).
//  2. Client connects to AccountServer port 10241:
//       C2S_VERSION_INFO (0x4030)            -> expect S2C 0x4031 result=0
//       C2S_SIGNATURE_LOGIN (0x4005) + valid TwoFish blob
//                                            -> expect S2C_LOGIN_RESULT 0x4002 result=0
//       C2S_GET_CHAT_ID_FROM_GLOBAL (0x4003) -> expect S2C 0x4004 result=0 gameUserId=0x777
//  3. Watchdog port 10255: send type 0x0803 -> expect A2M_GET_RUN_TIME_INFO_RESULT 0x0803.
// ============================================================================
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <chrono>
static uint64_t NowMs() { return (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
#include <thread>
#include <atomic>
#include <vector>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include "../ChannelChattingServer/src/protocol/TwoFish.h"

static void PutU16(unsigned char* p, uint16_t v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); }
static void PutU32(unsigned char* p, uint32_t v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }
static void PutU64(unsigned char* p, uint64_t v) { for (int i = 0; i < 8; i++) p[i] = (unsigned char)(v >> (8 * i)); }
static uint16_t GetU16(const unsigned char* p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t GetU32(const unsigned char* p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
static uint64_t GetU64(const unsigned char* p) { uint64_t v = 0; for (int i = 0; i < 8; i++) v |= (uint64_t)p[i] << (8 * i); return v; }

// append a UTF-16LE string (u16 char count + bytes) at p; returns new p
static unsigned char* PutStr16(unsigned char* p, const wchar_t* s)
{
    size_t n = s ? wcslen(s) : 0;
    PutU16(p, (uint16_t)n); p += 2;
    for (size_t i = 0; i < n; i++) { PutU16(p, (uint16_t)s[i]); p += 2; }
    return p;
}

static SOCKET ConnectTo(uint16_t port)
{
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
    if (connect(s, (sockaddr*)&a, sizeof(a)) != 0) { closesocket(s); return INVALID_SOCKET; }
    DWORD to = 5000;   // never hang forever on a missing reply
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&to, sizeof(to));
    return s;
}

// read exactly one framed packet (u16 len incl. 4-byte header); returns false on error
static bool RecvFrame(SOCKET s, std::vector<unsigned char>& out)
{
    unsigned char hdr[2];
    int n = recv(s, (char*)hdr, 2, MSG_WAITALL);
    if (n != 2) return false;
    uint16_t len = GetU16(hdr);
    if (len < 4) return false;
    out.resize(len);
    PutU16(out.data(), len);
    n = recv(s, (char*)out.data() + 2, len - 2, MSG_WAITALL);
    return n == (int)(len - 2);
}

static int g_fail = 0;
#define CHECK(cond, ...) do { if (cond) { printf("PASS: " __VA_ARGS__); printf("\n"); } else { printf("FAIL: " __VA_ARGS__); printf("\n"); ++g_fail; } } while (0)

// ---------------------------------------------------------------------------
// Fake game server (A2G link, port 10254)
// ---------------------------------------------------------------------------
static std::atomic<bool> g_authAnswered{ false };

static void FakeGameServer()
{
    SOCKET gs = ConnectTo(10254);
    if (gs == INVALID_SOCKET) { printf("FAIL: fake GS connect 10254\n"); ++g_fail; return; }
    // G2A_GAME_SERVER_ID: len=12, type=0x0001, gameID u32=1, gameServerID u32=1
    unsigned char reg[12];
    PutU16(reg, 12); PutU16(reg + 2, 0x0001); PutU32(reg + 4, 1); PutU32(reg + 8, 1);
    send(gs, (char*)reg, 12, 0);

    std::vector<unsigned char> f;
    while (RecvFrame(gs, f))
    {
        uint16_t type = GetU16(f.data() + 2);
        if (type == 0x0007) { printf("PASS: fake GS got A2G_PROTOCOL_VERSION pv=0x%08X\n", GetU32(f.data() + 4)); continue; }
        if (type == 0x4003)
        {
            // A2G_AUTHENTICATE_USER: str16 name, u64 gsId, u64 guId, u32 cause
            const unsigned char* p = f.data() + 4;
            uint16_t nname = GetU16(p); p += 2;
            std::vector<unsigned char> name(p, p + (size_t)nname * 2); p += (size_t)nname * 2;
            uint64_t gsId = GetU64(p); p += 8;
            uint64_t guId = GetU64(p); p += 8;
            uint32_t cause = GetU32(p); p += 4;
            printf("PASS: fake GS got A2G_AUTHENTICATE_USER gsId=%llu guId=%llu cause=%u\n",
                   (unsigned long long)gsId, (unsigned long long)guId, cause);

            // G2A_AUTHENTICATE_USER_RESULT (0x4004): str16 name, then fixed fields
            size_t total = 4 + 2 + (size_t)nname * 2 + 8 * 4 + 4 * 6;
            std::vector<unsigned char> r(total);
            unsigned char* q = r.data();
            PutU16(q, (uint16_t)total); PutU16(q + 2, 0x4004); q += 4;
            PutU16(q, (uint16_t)nname); q += 2;
            memcpy(q, name.data(), (size_t)nname * 2); q += (size_t)nname * 2;
            PutU64(q, gsId); q += 8;            // gameServerId
            PutU64(q, guId); q += 8;            // gameUserId
            PutU64(q, 0x777); q += 8;           // dbCharacterId
            PutU64(q, 0x888); q += 8;           // externalAccountId
            PutU32(q, cause); q += 4;           // cause
            PutU32(q, 0);   q += 4;             // result = OK
            PutU32(q, 1);   q += 4;             // available
            PutU32(q, 0);   q += 4;             // race
            PutU32(q, 0);   q += 4;             // reserved1
            PutU32(q, 0);   q += 4;             // reserved2
            send(gs, (char*)r.data(), (int)r.size(), 0);
            g_authAnswered = true;
            printf("PASS: fake GS sent G2A_AUTHENTICATE_USER_RESULT result=0\n");
            continue;
        }
    }
    closesocket(gs);
}

// ---------------------------------------------------------------------------
int main()
{
    setvbuf(stdout, NULL, _IONBF, 0);
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);

    std::thread gsThread(FakeGameServer);
    Sleep(300);   // let the fake GS register before the client logs in

    SOCKET c = ConnectTo(10241);
    CHECK(c != INVALID_SOCKET, "client connect 10241");
    if (c == INVALID_SOCKET) { gsThread.join(); return 1; }

    std::vector<unsigned char> f;

    // ---- 1. C2S_VERSION_INFO (0x4030) -> S2C_VERSION_INFO_RESULT (0x4031) ----
    {
        unsigned char pkt[18];
        PutU16(pkt, 18); PutU16(pkt + 2, 0x4030); PutU16(pkt + 4, 1);
        PutU32(pkt + 6, 42); PutU32(pkt + 10, 1); PutU32(pkt + 14, 0);
        send(c, (char*)pkt, 18, 0);
        CHECK(RecvFrame(c, f) && GetU16(f.data() + 2) == 0x4031, "version reply type=0x4031 (got 0x%04X)", f.size() >= 4 ? GetU16(f.data() + 2) : 0);
        CHECK(f.size() >= 10 && GetU32(f.data() + 4) == 42 && GetU16(f.data() + 8) == 0,
              "version result msgIndex=42 result=0");
    }

    // ---- 2. C2S_SIGNATURE_LOGIN (0x4005) with TwoFish blob -> S2C_LOGIN_RESULT (0x4002) ----
    {
        // build the 64-byte plaintext blob
        unsigned char plain[64] = { 0 };
        PutU32(plain + 0x00, 1);              // gameID
        PutU64(plain + 0x04, 1);              // gameServerID
        PutU64(plain + 0x0C, 0x1234);         // gameUserID
        PutU32(plain + 0x14, (uint32_t)time(nullptr));   // unix time @ +0x14
        strcpy_s((char*)plain + 0x20, 24, "BNS-CHATTING-START");  // signature @ +0x20

        unsigned char keyBytes[16];
        TwoFishDecrypter tf;
        CHECK(TwoFishDecrypter::HexToKey("0A1B2C3D4E5F6A7B8C9D0E1F3372011F", keyBytes), "hex key parse");
        CHECK(tf.makeKey(keyBytes, 16), "twofish makeKey");
        tf.cipherInit();
        unsigned char cipher[64], back[64];
        CHECK(tf.Encrypt(plain, cipher, 64) == 64, "twofish encrypt 64B");
        CHECK(tf.Decrypt(cipher, back, 64) == 0x200 && memcmp(plain, back, 64) == 0, "twofish enc/dec round-trip");

        std::vector<unsigned char> pkt;
        pkt.resize(512);   // generous; length patched at the end
        unsigned char* p = pkt.data();
        PutU16(p, 0); PutU16(p + 2, 0x4005); PutU16(p + 4, 2); p += 6;
        PutU32(p, 7); p += 4;                                  // msgIndex
        p = PutStr16(p, L"");                                  // gameName
        PutU32(p, 1); p += 4;                                  // gameID
        PutU64(p, 1); p += 8;                                  // gameServerID
        PutU64(p, 0x1234); p += 8;                             // gameUserID
        PutU64(p, 0); p += 8;                                  // macAddress
        p = PutStr16(p, L"TesterOne@1.1");                      // chatName (must contain '@': name@serverId.gameId)
        p = PutStr16(p, L"TesterOne@1.1");                      // playncName
        PutU16(p, 64); p += 2; memcpy(p, cipher, 64); p += 64; // encryptedData bin16
        PutU16(pkt.data(), (uint16_t)(p - pkt.data()));        // total length
        send(c, (char*)pkt.data(), (int)(p - pkt.data()), 0);

        bool gotLogin = false;
        for (int i = 0; i < 10 && !gotLogin; i++)
        {
            if (!RecvFrame(c, f)) break;
            if (GetU16(f.data() + 2) == 0x4002) gotLogin = true;
        }
        CHECK(gotLogin, "got S2C_LOGIN_RESULT (0x4002)");
        if (gotLogin)
            CHECK(GetU32(f.data() + 4) == 7 && GetU16(f.data() + 8) == 0,
                  "login result msgIndex=7 result=0 (got result=%u)", f.size() >= 10 ? GetU16(f.data() + 8) : 0xFFFF);
    }

    // ---- 3. C2S_GET_CHAT_ID_FROM_GLOBAL (0x4003) -> S2C (0x4004) ----
    {
        std::vector<unsigned char> pkt;
        pkt.resize(256);
        unsigned char* p = pkt.data();
        PutU16(p, 0); PutU16(p + 2, 0x4003); PutU16(p + 4, 3); p += 6;
        PutU32(p, 9); p += 4;                                  // msgIndex
        PutU64(p, 1); p += 8;                                  // gameServerID
        PutU64(p, 0x1234); p += 8;                             // gameUserID (unused by handler)
        p = PutStr16(p, L"TesterOne@1.1");                     // chatName to look up
        PutU16(pkt.data(), (uint16_t)(p - pkt.data()));
        send(c, (char*)pkt.data(), (int)(p - pkt.data()), 0);

        bool ok = RecvFrame(c, f);
        CHECK(ok && GetU16(f.data() + 2) == 0x4004, "got S2C_GET_CHAT_ID_FROM_GLOBAL_RESULT (0x4004)");
        if (ok && f.size() >= 16)
            CHECK(GetU16(f.data() + 8) == 0 && GetU64(f.data() + 10) == 0x777,
                  "chatId result=0 gameUserId=0x777 (got result=%u id=0x%llX)",
                  GetU16(f.data() + 8), (unsigned long long)GetU64(f.data() + 10));
    }

    // ---- 4. channel create / join / chat ------------------------------------
    // client A = c (TesterOne@1.1, uuid(1,0x1234)).  Client B logs in as
    // TesterTwo@1.1 (uuid(1,0x5678)); the fake GS answers every auth request.
    auto LoginClient = [&](const wchar_t* name, uint64_t gameUserId) -> SOCKET
    {
        SOCKET s = ConnectTo(10241);
        if (s == INVALID_SOCKET) return s;
        unsigned char vp[18];
        PutU16(vp, 18); PutU16(vp + 2, 0x4030); PutU16(vp + 4, 1);
        PutU32(vp + 6, 1); PutU32(vp + 10, 1); PutU32(vp + 14, 0);
        send(s, (char*)vp, 18, 0);
        if (!RecvFrame(s, f) || GetU16(f.data() + 2) != 0x4031) { closesocket(s); return INVALID_SOCKET; }
        unsigned char plain[64] = { 0 };
        PutU32(plain + 0x00, 1); PutU64(plain + 0x04, 1); PutU64(plain + 0x0C, gameUserId);
        PutU32(plain + 0x14, (uint32_t)time(nullptr));
        strcpy_s((char*)plain + 0x20, 24, "BNS-CHATTING-START");
        unsigned char keyBytes[16];
        TwoFishDecrypter tf;
        TwoFishDecrypter::HexToKey("0A1B2C3D4E5F6A7B8C9D0E1F3372011F", keyBytes);
        tf.makeKey(keyBytes, 16); tf.cipherInit();
        unsigned char cipher[64];
        tf.Encrypt(plain, cipher, 64);
        std::vector<unsigned char> pkt(512);
        unsigned char* p = pkt.data();
        PutU16(p, 0); PutU16(p + 2, 0x4005); PutU16(p + 4, 2); p += 6;
        PutU32(p, 77); p += 4;
        p = PutStr16(p, L"");
        PutU32(p, 1); p += 4;
        PutU64(p, 1); p += 8;
        PutU64(p, gameUserId); p += 8;
        PutU64(p, 0); p += 8;
        p = PutStr16(p, name);
        p = PutStr16(p, name);
        PutU16(p, 64); p += 2; memcpy(p, cipher, 64); p += 64;
        PutU16(pkt.data(), (uint16_t)(p - pkt.data()));
        send(s, (char*)pkt.data(), (int)(p - pkt.data()), 0);
        for (int i = 0; i < 10; i++)
        {
            if (!RecvFrame(s, f)) break;
            if (GetU16(f.data() + 2) == 0x4002)
                return (GetU16(f.data() + 8) == 0) ? s : INVALID_SOCKET;
        }
        closesocket(s);
        return INVALID_SOCKET;
    };

    uint32_t chanId = 0;
    {
        // A: C2S_CREATE_CHANNEL (0x400B)
        std::vector<unsigned char> pkt(512);
        unsigned char* p = pkt.data();
        PutU16(p, 0); PutU16(p + 2, 0x400B); PutU16(p + 4, 3); p += 6;
        PutU32(p, 11); p += 4;                       // msgIndex
        PutU64(p, 1); p += 8;                        // gameServerId
        PutU64(p, 0x1234); p += 8;                   // gameUserId
        p = PutStr16(p, L"TestChan");                // channelName
        *p++ = 1;                                    // isPublic
        *p++ = 0;                                    // isVoice
        *p++ = 0;                                    // isGuild
        PutU32(p, 0); p += 4;                        // race
        p = PutStr16(p, L"");                        // password
        PutU16(p, 10); p += 2;                       // maxMember
        PutU16(pkt.data(), (uint16_t)(p - pkt.data()));
        send(c, (char*)pkt.data(), (int)(p - pkt.data()), 0);
        CHECK(RecvFrame(c, f) && GetU16(f.data() + 2) == 0x400C, "got S2C_CREATE_CHANNEL_RESULT (0x400C)");
        if (f.size() >= 14)
        {
            chanId = GetU32(f.data() + 10);   // result u16 @ +8, channelId u32 @ +10
            CHECK(GetU16(f.data() + 8) == 0 && chanId != 0, "create result=0 channelId=%u", chanId);
        }
    }
    {
        // B: login then join
        SOCKET b = LoginClient(L"TesterTwo@1.1", 0x5678);
        CHECK(b != INVALID_SOCKET, "client B logged in");
        if (b != INVALID_SOCKET)
        {
            std::vector<unsigned char> pkt(512);
            unsigned char* p = pkt.data();
            PutU16(p, 0); PutU16(p + 2, 0x400D); PutU16(p + 4, 4); p += 6;
            PutU32(p, 21); p += 4;
            PutU64(p, 1); p += 8;
            PutU64(p, 0x5678); p += 8;
            p = PutStr16(p, L"TestChan");
            p = PutStr16(p, L"");
            PutU16(pkt.data(), (uint16_t)(p - pkt.data()));
            send(b, (char*)pkt.data(), (int)(p - pkt.data()), 0);
            CHECK(RecvFrame(b, f) && GetU16(f.data() + 2) == 0x400E, "B got S2C_JOIN_CHANNEL_RESULT (0x400E)");
            if (f.size() >= 14)
                CHECK(GetU16(f.data() + 8) == 0 && GetU32(f.data() + 10) == chanId,
                      "B join result=0 channelId=%u (want %u)", GetU32(f.data() + 10), chanId);
            // A should get the S2C_JOINED_CHANNEL (0x000F) broadcast
            bool gotJoined = false;
            for (int i = 0; i < 5 && !gotJoined; i++)
            {
                if (!RecvFrame(c, f)) break;
                if (GetU16(f.data() + 2) == 0x000F) gotJoined = true;
            }
            CHECK(gotJoined, "A got S2C_JOINED_CHANNEL broadcast (0x000F)");

            // A sends chat; B must receive the 0x001A broadcast
            std::vector<unsigned char> cp(512);
            unsigned char* q = cp.data();
            PutU16(q, 0); PutU16(q + 2, 0x0018); PutU16(q + 4, 5); q += 6;
            PutU64(q, 1); q += 8;
            PutU64(q, 0x1234); q += 8;
            PutU32(q, chanId); q += 4;
            *q++ = 0;                                  // messageType
            q = PutStr16(q, L"hello world");
            PutU16(cp.data(), (uint16_t)(q - cp.data()));
            send(c, (char*)cp.data(), (int)(q - cp.data()), 0);

            bool gotChat = false;
            for (int i = 0; i < 5 && !gotChat; i++)
            {
                if (!RecvFrame(b, f)) break;
                if (GetU16(f.data() + 2) == 0x001A)
                {
                    gotChat = true;
                    // wire: recvGameUserId u8, channelId u4, gameUserId u8, userType u1, chatName str16, text str16
                    const unsigned char* r = f.data() + 4;
                    r += 8;                              // recvGameUserId
                    uint32_t ch = GetU32(r); r += 4;     // channelId
                    r += 8 + 1;                          // gameUserId + userType
                    uint16_t cn = GetU16(r); r += 2 + (size_t)cn * 2;  // chatName
                    uint16_t tn = GetU16(r); r += 2;     // text count
                    char txt[128] = { 0 };
                    for (int k = 0; k < tn && k < 127; k++) txt[k] = (char)r[k * 2];
                    CHECK(ch == chanId && strcmp(txt, "hello world") == 0,
                          "B got chat broadcast channel=%u text='%s'", ch, txt);
                }
            }
            if (!gotChat) CHECK(false, "B got chat broadcast (0x001A)");
            closesocket(b);
        }
    }

    closesocket(c);

    // ---- 5. Watchdog (10255): type 0x0803 -> A2M result 0x0803 ----
    {
        SOCKET w = ConnectTo(10255);
        CHECK(w != INVALID_SOCKET, "watchdog connect 10255");
        if (w != INVALID_SOCKET)
        {
            unsigned char pkt[4];
            PutU16(pkt, 4); PutU16(pkt + 2, 0x0803);
            send(w, (char*)pkt, 4, 0);
            bool ok = RecvFrame(w, f);
            CHECK(ok && GetU16(f.data() + 2) == 0x0803, "watchdog replied A2M_GET_RUN_TIME_INFO_RESULT (0x0803), len=%u", ok ? GetU16(f.data()) : 0);
            closesocket(w);
        }
    }

    gsThread.detach();
    WSACleanup();
    printf(g_fail == 0 ? "\nALL CHECKS PASSED\n" : "\n%d CHECK(S) FAILED\n", g_fail);
    return g_fail == 0 ? 0 : 1;
}
