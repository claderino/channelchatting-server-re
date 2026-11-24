// ============================================================================
// monitor/SpamReport.cpp — minimal UserSpamClient: one TCP connection to the
// spam report server, a queue drained by a worker thread, line-framed reports.
// The original ships these as ChatTicketRequestMsg over ChatTicketClient; the
// wire details there are Tencent-internal, so we send a compact framed report
// and keep the queue/result semantics (REPORT_chatlogic.md §10).
// ============================================================================
#include "SpamReport.h"
#include "../util/Log.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <process.h>
#include <deque>
#include <mutex>
#include <string>
#include <cwchar>

namespace
{
    struct Ticket { std::wstring text; };

    std::mutex               g_lock;
    std::deque<Ticket>       g_queue;
    HANDLE                   g_thread = nullptr;
    HANDLE                   g_stop = nullptr;
    SOCKET                   g_sock = INVALID_SOCKET;
    USER_SPAM_REPORTING_CONFIG g_cfg{};
    bool                     g_enabled = false;

    static void WideToUtf8(const wchar_t* w, char* out, size_t cap)
    {
        if (!w) { out[0] = 0; return; }
        int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, out, (int)cap, nullptr, nullptr);
        if (n <= 0) out[0] = 0;
    }

    // frame: u16 len | u16 type(1=report) | utf8 payload
    static void SendTicket(const std::wstring& text)
    {
        if (g_sock == INVALID_SOCKET) return;
        char buf[2048];
        WideToUtf8(text.c_str(), buf + 4, sizeof(buf) - 4);
        size_t len = 4 + strlen(buf + 4);
        uint16_t l = (uint16_t)len, t = 1;
        memcpy(buf, &l, 2); memcpy(buf + 2, &t, 2);
        int sent = 0;
        while (sent < (int)len)
        {
            int n = send(g_sock, buf + sent, (int)len - sent, 0);
            if (n <= 0) break;
            sent += n;
        }
    }

    static unsigned __stdcall Worker(void*)
    {
        for (;;)
        {
            if (WaitForSingleObject(g_stop, 500) != WAIT_TIMEOUT) break;
            // (re)connect if needed
            if (g_sock == INVALID_SOCKET && g_cfg.port != 0)
            {
                SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
                sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(g_cfg.port);
                inet_pton(AF_INET, g_cfg.serverAddress, &a.sin_addr);
                if (connect(s, (sockaddr*)&a, sizeof(a)) == 0) g_sock = s;
                else closesocket(s);
            }
            Ticket t;
            bool have = false;
            {
                std::lock_guard<std::mutex> lk(g_lock);
                if (!g_queue.empty()) { t = g_queue.front(); g_queue.pop_front(); have = true; }
            }
            if (have) SendTicket(t.text);
        }
        return 0;
    }
}

void SpamReport_Start(const USER_SPAM_REPORTING_CONFIG& cfg)
{
    g_cfg = cfg;
    g_enabled = cfg.enable && cfg.port != 0 && cfg.serverAddress[0] != 0;
    if (!g_enabled) { LogNoticeA("User Spam Report [DISABLED]"); return; }
    LogNoticeA("User Spam Report [ENABLED] -> %s:%u", cfg.serverAddress, (unsigned)cfg.port);
    g_stop = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    g_thread = (HANDLE)_beginthreadex(nullptr, 0, &Worker, nullptr, 0, nullptr);
}

void SpamReport_Stop()
{
    if (g_stop) SetEvent(g_stop);
    if (g_thread) { WaitForSingleObject(g_thread, 2000); CloseHandle(g_thread); g_thread = nullptr; }
    if (g_sock != INVALID_SOCKET) { closesocket(g_sock); g_sock = INVALID_SOCKET; }
    if (g_stop) { CloseHandle(g_stop); g_stop = nullptr; }
    g_enabled = false;
}

bool SpamReport_IsEnabled() { return g_enabled; }

static void Queue(const wchar_t* text)
{
    if (!g_enabled || !text) return;
    std::lock_guard<std::mutex> lk(g_lock);
    g_queue.push_back(Ticket{ text });
    if (g_queue.size() > 4096) g_queue.pop_front();   // bound the queue
}

void SpamReport_Queue(const wchar_t* reporterChatName, uint64_t reporterUserId,
                      const wchar_t* spammerChatName, const wchar_t* reason,
                      const wchar_t* message)
{
    if (!g_enabled) return;
    wchar_t buf[1024];
    _snwprintf_s(buf, 1024, _TRUNCATE, L"SPAM reporter=%s(%llu) spammer=%s reason=%s msg=%s",
                 reporterChatName ? reporterChatName : L"", (unsigned long long)reporterUserId,
                 spammerChatName ? spammerChatName : L"", reason ? reason : L"", message ? message : L"");
    LogInfoA("SpamReport queued: reporter=%ls spammer=%ls", reporterChatName ? reporterChatName : L"", spammerChatName ? spammerChatName : L"");
    Queue(buf);
}

void SpamReport_QueueChat(uint64_t userId, const wchar_t* chatName, const wchar_t* text)
{
    if (!g_enabled) return;
    wchar_t buf[1024];
    _snwprintf_s(buf, 1024, _TRUNCATE, L"CHAT user=%llu name=%s text=%s",
                 (unsigned long long)userId, chatName ? chatName : L"", text ? text : L"");
    Queue(buf);
}
