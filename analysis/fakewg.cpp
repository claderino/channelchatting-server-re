// fakewg.cpp — verbose fake NP WebGate on 127.0.0.1:16601
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

static bool RecvLine(SOCKET s, std::string& line)
{
    line.clear();
    char ch;
    for (;;)
    {
        int n = recv(s, &ch, 1, 0);
        if (n <= 0) return false;
        if (ch == '\n') { if (!line.empty() && line.back() == '\r') line.pop_back(); return true; }
        line.push_back(ch);
        if (line.size() > 4096) return false;
    }
}

int main()
{
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET ls = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    BOOL reuse = TRUE;
    setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, (const char*)&reuse, sizeof(reuse));
    sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(16601);
    inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
    for (int t = 0; t < 40; ++t)
    {
        if (bind(ls, (sockaddr*)&a, sizeof(a)) == 0 && listen(ls, 4) == 0) break;
        closesocket(ls); ls = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, (const char*)&reuse, sizeof(reuse));
        Sleep(250);
    }
    printf("listening on 16601\n"); fflush(stdout);
    for (;;)
    {
        SOCKET c = accept(ls, nullptr, nullptr);
        if (c == INVALID_SOCKET) break;
        printf("--- client connected ---\n"); fflush(stdout);
        for (;;)
        {
            std::string line;
            if (!RecvLine(c, line)) { printf("client gone\n"); break; }
            if (line.empty()) { printf("(stray empty line)\n"); continue; }
            printf("LINE: [%s]\n", line.c_str()); fflush(stdout);
            std::string uri;
            if (line.rfind("POST ", 0) == 0)
            {
                size_t sp = line.find(' ');
                uri = line.substr(sp + 1, line.find(' ', sp + 1) - sp - 1);
            }
            long contentLen = 0, seq = 0;
            for (;;)
            {
                if (!RecvLine(c, line)) { printf("hdr read fail\n"); goto nextconn; }
                if (line.empty()) break;
                printf("HDR: [%s]\n", line.c_str()); fflush(stdout);
                if (line.rfind("l:", 0) == 0) contentLen = atol(line.c_str() + 2);
                if (line.rfind("s:", 0) == 0) seq = atol(line.c_str() + 2);
            }
            if (contentLen > 0)
            {
                std::vector<char> body((size_t)contentLen + 1);
                size_t got = 0;
                while (got < (size_t)contentLen)
                {
                    int n = recv(c, body.data() + got, (int)(contentLen - got), 0);
                    if (n <= 0) break;
                    got += (size_t)n;
                }
                body[got] = 0;
                printf("BODY(%ld): [%s]\n", contentLen, body.data()); fflush(stdout);
            }
            std::string body;
            if (uri.find("/Auth/LoginToken") != std::string::npos) body = "<Reply><Result>0</Result></Reply>";
            else body = "<Reply/>";
            char hdr[256];
            int hl = snprintf(hdr, sizeof(hdr), "STS/1.0 200 OK\r\ns:200\r\nt:%ld\r\nl:%zu\r\n\r\n", seq, body.size());
            printf("REPLY hdr=%d body=%zu\n", hl, body.size()); fflush(stdout);
            send(c, hdr, hl, 0);
            send(c, body.data(), (int)body.size(), 0);
        }
    nextconn:
        closesocket(c);
    }
    return 0;
}
