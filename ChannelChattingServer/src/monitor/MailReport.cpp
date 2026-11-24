// ============================================================================
// monitor/MailReport.cpp -- minimal SMTP over winsock (no SSL, as in the
// original; REPORT_interserver.md §12.1). Link: ws2_32.lib already in build.bat.
// ============================================================================
#include "MailReport.h"
#ifndef _WINSOCK_DEPRECATED_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include "../util/Log.h"

#pragma comment(lib, "ws2_32.lib")

namespace
{
    bool        g_enabled = false;
    bool        g_wsaUp = false;
    SOCKET      g_socket = INVALID_SOCKET;
    char        g_server[260] = { 0 };
    uint16_t    g_port = 25;
    char        g_sender[260] = { 0 };
    char        g_receiver[260] = { 0 };

    bool SetTimeout(SOCKET s, int ms)
    {
        return setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char*)&ms, sizeof(ms)) == 0 &&
               setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&ms, sizeof(ms)) == 0;
    }

    // Sends one command and reads the (possibly multi-line) SMTP reply.
    // Returns the final 3-digit reply code, or -1 on socket failure.
    int Command(const char* line)
    {
        if (g_socket == INVALID_SOCKET) return -1;
        size_t n = strlen(line);
        if (send(g_socket, line, (int)n, 0) != (int)n) return -1;
        int code = -1;
        char buf[512];
        for (;;)
        {
            int got = recv(g_socket, buf, sizeof(buf) - 1, 0);
            if (got <= 0) return -1;
            buf[got] = 0;
            if (got >= 4 && buf[0] >= '0' && buf[0] <= '9' &&
                buf[1] >= '0' && buf[1] <= '9' && buf[2] >= '0' && buf[2] <= '9')
            {
                code = (buf[0] - '0') * 100 + (buf[1] - '0') * 10 + (buf[2] - '0');
                if (got > 3 && buf[3] == ' ') return code;   // final line
            }
        }
    }

    bool Expect(const char* cmd, int expected)
    {
        int code = Command(cmd);
        if (code != expected)
        {
            LogErrorA("check smtp server reply code : %d - %d", expected, code);
            return false;
        }
        return true;
    }
}

bool CMailReport::Initialize(const MAIL_REPORT_CONFIG& cfg)
{
    if (!cfg.enable) return false;
    return Initialize(cfg.mailServerAddr, cfg.mailServerPort, cfg.mailSender, cfg.mailReceiver);
}

bool CMailReport::Initialize(const char* serverAddr, uint16_t port,
                             const char* sender, const char* receiver)
{
    Shutdown();
    if (!serverAddr || !*serverAddr || !sender || !*sender || !receiver || !*receiver)
        return false;

    if (!g_wsaUp)
    {
        WSADATA wsa{};
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;
        g_wsaUp = true;
    }
    strncpy_s(g_server, serverAddr, _TRUNCATE);
    strncpy_s(g_sender, sender, _TRUNCATE);
    strncpy_s(g_receiver, receiver, _TRUNCATE);
    g_port = port ? port : 25;

    // Original calls GetLocalAddress() then ConnectMailServer() at init.
    g_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (g_socket == INVALID_SOCKET) { g_enabled = false; return false; }
    SetTimeout(g_socket, 5000);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(g_port);
    addr.sin_addr.s_addr = inet_addr(g_server);
    if (addr.sin_addr.s_addr == INADDR_NONE)
    {
        hostent* h = gethostbyname(g_server);
        if (h && h->h_addr_list[0])
            memcpy(&addr.sin_addr.s_addr, h->h_addr_list[0], h->h_length);
    }
    if (connect(g_socket, (sockaddr*)&addr, sizeof(addr)) != 0)
    {
        closesocket(g_socket); g_socket = INVALID_SOCKET; g_enabled = false;
        LogErrorA("CMailReport::ConnectMailServer failed.");
        return false;
    }
    char helo[320];
    char local[256] = "ChannelChattingServer";
    gethostname(local, sizeof(local) - 1);
    local[sizeof(local) - 1] = 0;
    snprintf(helo, sizeof(helo), "HELO %s\r\n", local);
    if (!Expect(helo, 250)) { Shutdown(); return false; }

    g_enabled = true;
    return true;
}

bool CMailReport::Enabled()
{
    return g_enabled && g_socket != INVALID_SOCKET;
}

bool CMailReport::SendMail(const char* subject, const char* body)
{
    if (!Enabled()) return false;
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "MAIL FROM: <%s>\r\n", g_sender);
    if (!Expect(cmd, 250)) return false;
    snprintf(cmd, sizeof(cmd), "RCPT TO: <%s>\r\n", g_receiver);
    if (!Expect(cmd, 250)) return false;
    if (!Expect("DATA\r\n", 354)) return false;

    // DATA body: headers, blank line, body, and the dot-terminator.
    int len = snprintf(cmd, sizeof(cmd),
                       "From: %s\r\nTo: %s\r\nSubject: %s\r\n"
                       "Content-Type: text/plain; charset=utf-8\r\n\r\n",
                       g_sender, g_receiver, subject ? subject : "");
    if (len > 0 && send(g_socket, cmd, (int)len, 0) != (int)len) return false;
    if (body && *body && send(g_socket, body, (int)strlen(body), 0) != (int)strlen(body)) return false;
    if (!Expect("\r\n.\r\n", 250)) return false;
    return Expect("QUIT\r\n", 221);
}

bool CMailReport::SendStartupNotice()
{
    return SendMail("ChannelChattingServer started", "ChannelChattingServer Initialize Finished");
}

void CMailReport::ReportCrash(EXCEPTION_POINTERS* ep)
{
    if (!Enabled()) return;
    char body[1024];
    if (ep && ep->ExceptionRecord)
    {
        snprintf(body, sizeof(body),
                 "ChannelChattingServer crash report\r\n"
                 "ExceptionCode: 0x%08lX\r\nExceptionAddress: 0x%p\r\n",
                 (unsigned long)ep->ExceptionRecord->ExceptionCode,
                 ep->ExceptionRecord->ExceptionAddress);
    }
    else
        snprintf(body, sizeof(body), "ChannelChattingServer crash report\r\n");
    SendMail("ChannelChattingServer crash report", body);
}

void CMailReport::Shutdown()
{
    g_enabled = false;
    if (g_socket != INVALID_SOCKET) { closesocket(g_socket); g_socket = INVALID_SOCKET; }
}

void MonitorReportCrash(EXCEPTION_POINTERS* ep)
{
    CMailReport::ReportCrash(ep);
}
