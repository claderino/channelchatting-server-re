// ============================================================================
// monitor/LogClients.cpp -- minimal log forwarding transports.
// Winsock; ws2_32.lib is already in build.bat. All work is background and all
// entry points are no-ops unless the corresponding XML flag is enabled.
// ============================================================================
#include "LogClients.h"
#ifndef _WINSOCK_DEPRECATED_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <fstream>
#include <memory>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <vector>
#include "../util/Log.h"

#pragma comment(lib, "ws2_32.lib")

namespace
{
    struct EndPoint
    {
        std::string host;
        uint16_t port = 0;
        bool framed = true;    // [u16 len][body] for LogClient / AionLogClient
        std::string hello;     // optional first frame
    };

    class Channel
    {
    public:
        explicit Channel(EndPoint ep) : m_ep(std::move(ep)) {}
        ~Channel() { Stop(); }

        void Start()
        {
            if (m_thread.joinable()) return;
            m_stop = false;
            m_thread = std::thread([this] { Run(); });
        }
        void Stop()
        {
            m_stop = true;
            m_cv.notify_all();
            if (m_thread.joinable()) m_thread.join();
            if (m_sock != INVALID_SOCKET) { closesocket(m_sock); m_sock = INVALID_SOCKET; }
        }
        void Push(const std::string& line)
        {
            if (m_ep.port == 0 || m_stop) return;
            {
                std::lock_guard<std::mutex> lk(m_mu);
                m_queue.push(line);
            }
            m_cv.notify_one();
        }

    private:
        void Run()
        {
            for (;;)
            {
                std::string line;
                {
                    std::unique_lock<std::mutex> lk(m_mu);
                    m_cv.wait(lk, [this] { return m_stop || !m_queue.empty(); });
                    if (m_stop && m_queue.empty()) return;
                    line = m_queue.front(); m_queue.pop();
                }
                if (line.empty()) continue;
                if (m_sock == INVALID_SOCKET) Connect();
                if (m_sock == INVALID_SOCKET) continue;   // drop while offline

                std::string wire;
                if (m_ep.framed)
                {
                    uint16_t n = (uint16_t)(line.size() > 0xFFFF ? 0xFFFF : line.size());
                    wire.append((const char*)&n, sizeof(n));   // host order, as in the original
                    wire.append(line.data(), n);
                }
                else
                {
                    wire = line;
                    if (!wire.empty() && wire.back() != '\n') wire += "\r\n";
                }
                if (!wire.empty() && send(m_sock, wire.data(), (int)wire.size(), 0) != (int)wire.size())
                {
                    closesocket(m_sock);
                    m_sock = INVALID_SOCKET;
                }
            }
        }

        void Connect()
        {
            if (m_ep.host.empty() || m_ep.port == 0) return;
            SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
            if (s == INVALID_SOCKET) return;
            int timeout = 3000;
            setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char*)&timeout, sizeof(timeout));
            sockaddr_in addr{};
            addr.sin_family = AF_INET;
            addr.sin_port = htons(m_ep.port);
            addr.sin_addr.s_addr = inet_addr(m_ep.host.c_str());
            if (addr.sin_addr.s_addr == INADDR_NONE)
            {
                hostent* h = gethostbyname(m_ep.host.c_str());
                if (h && h->h_addr_list[0]) memcpy(&addr.sin_addr.s_addr, h->h_addr_list[0], h->h_length);
            }
            if (connect(s, (sockaddr*)&addr, sizeof(addr)) != 0) { closesocket(s); return; }
            if (!m_ep.hello.empty())
            {
                std::string h = m_ep.hello + "\r\n";
                if (send(s, h.data(), (int)h.size(), 0) != (int)h.size()) { closesocket(s); return; }
            }
            m_sock = s;
        }

        EndPoint    m_ep;
        std::mutex  m_mu;
        std::condition_variable m_cv;
        std::queue<std::string> m_queue;
        std::thread m_thread;
        std::atomic<bool> m_stop{ false };
        SOCKET      m_sock = INVALID_SOCKET;
    };

    bool        g_wsaUp = false;
    std::atomic<bool> g_legacy{ false }, g_aion{ false }, g_tlog{ false }, g_uic{ false };
    std::vector<std::unique_ptr<Channel>> g_channels;
    Channel*    g_legacyChannel = nullptr;
    Channel*    g_aionChannel = nullptr;
    Channel*    g_tlogChannel = nullptr;
    Channel*    g_uicChannel = nullptr;

    bool EnsureWsa()
    {
        if (g_wsaUp) return true;
        WSADATA wsa{};
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;
        g_wsaUp = true;
        return true;
    }

    EndPoint MakeEndpoint(const char* host, uint16_t port, bool framed, const char* hello)
    {
        EndPoint ep;
        ep.host = host ? host : "";
        ep.port = port;
        ep.framed = framed;
        ep.hello = hello ? hello : "";
        return ep;
    }

    // TLOG SDK configuration file: the original passes this to
    // tlog_init_from_file(). A minimal IP=/PORT= reader is enough for the
    // reconstruction's TCP stand-in.
    EndPoint ReadTLogEndpoint(const TLOG_SERVER_CONFIG& tlog)
    {
        EndPoint ep;
        ep.framed = false;
        std::ifstream f(tlog.configFile);
        if (!f.is_open()) return ep;
        std::string line;
        while (std::getline(f, line))
        {
            size_t eq = line.find('=');
            if (eq == std::string::npos) continue;
            std::string key = line.substr(0, eq), val = line.substr(eq + 1);
            while (!key.empty() && (key.back() == ' ' || key.back() == '\t')) key.pop_back();
            while (!val.empty() && (val[0] == ' ' || val[0] == '\t')) val.erase(val.begin());
            if (key == "IP" || key == "ADDR" || key == "SERVER_ADDR") ep.host = val;
            else if (key == "PORT") ep.port = (uint16_t)atoi(val.c_str());
        }
        return ep;
    }
}

bool LogClients::Initialize()
{
    auto& cfg = ChannelChattingServerConfigParser::GetInstance();
    LOG_SERVER_USE_CONFIG use{};
    std::vector<AION_LOG_SERVER_CONFIG> aion;
    TENCENT_EXTENTION_CONFIG tencent{};
    cfg.GetLogServerUseConfig(use);
    cfg.GetAionLogServerConfigs(aion);
    cfg.GetTencentExtConfig(tencent);
    return Initialize(use, aion, tencent);
}

bool LogClients::Initialize(const LOG_SERVER_USE_CONFIG& useLogServer,
                            const std::vector<AION_LOG_SERVER_CONFIG>& aionServers,
                            const TENCENT_EXTENTION_CONFIG& tencent)
{
    Shutdown();
    // No "disabled" log lines here: ChatServer::Initialize owns the original
    // boot log strings (REPORT_chatlogic.md §13).
    if (!useLogServer.enable && aionServers.empty() && !tencent.enable) return false;
    if (!EnsureWsa()) return false;

    // 1. legacy LogClient: LogClient.xml -> LOG_AGENT / LOG_SERVER.
    if (useLogServer.enable)
    {
        LogClientConfigParser lc;
        lc.Load("LogClient.xml");
        LOG_SERVER_CONFIG server{};
        LOG_AGENT_CONFIG agent{};
        std::vector<LOG_CLIENT_CONFIG> mods;
        lc.GetLogServerConfig(server);
        lc.GetLogAgentConfig(agent);
        lc.GetLogClientModulesConfig(mods);
        for (size_t i = 0; i < mods.size(); ++i)
            LogNoticeA("LogClient[%d] SetConfig success. ServiceCode:%d, ServerType:%d, ServerNo:%d",
                       (int)i, mods[i].serviceCode, mods[i].serverType, mods[i].serverNo);
        EndPoint ep = MakeEndpoint(agent.port ? agent.addr : "127.0.0.1",
                                   server.port ? (uint16_t)server.port : (uint16_t)agent.port,
                                   true, nullptr);
        g_channels.push_back(std::unique_ptr<Channel>(new Channel(ep)));
        g_legacyChannel = g_channels.back().get();
        g_legacyChannel->Start();
        g_legacy = true;
    }

    // 2. AionLogClient: one channel per enabled <AION_LOG_SERVER>.
    for (const auto& a : aionServers)
    {
        if (!a.isLogServer || !a.port) continue;
        g_channels.push_back(std::unique_ptr<Channel>(new Channel(
            MakeEndpoint(a.serverAddress, (uint16_t)a.port, true, nullptr))));
        if (!g_aionChannel) g_aionChannel = g_channels.back().get();
        g_channels.back()->Start();
        g_aion = true;
    }

    // 3. Tencent TLOG / UIC (TSS SDK stand-in over TCP).
    if (tencent.enable)
    {
        EndPoint ep = ReadTLogEndpoint(tencent.tLogServer);
        if (ep.port)
        {
            g_channels.push_back(std::unique_ptr<Channel>(new Channel(ep)));
            Channel* ch = g_channels.back().get();
            ch->Start();
            g_uicChannel = ch;
            if (tencent.tLogServer.enable)
            {
                g_tlogChannel = ch;
                g_tlog = true;
                LogNoticeA("TLogClient CreateClient.");
            }
        }
        else
        {
            // No endpoint in TLOG_CONFIG_FILE: reproduce the SDK-load failure
            // log and stay inert on the wire (REPORT_interserver.md §8.2).
            LogErrorA("load tencent sdk(v%d) failed!",
                      strcmp(tencent.sdkVersion, "2.0.0.800") == 0 ? 2 : 3);
        }

        g_uic = true;
        UicHandshake();
        LogNoticeA("tencent sdk(v%d) init OK!", strcmp(tencent.sdkVersion, "2.0.0.800") == 0 ? 2 : 3);
    }
    return true;
}

void LogClients::Shutdown()
{
    for (auto& c : g_channels) c->Stop();
    g_channels.clear();
    g_legacyChannel = g_aionChannel = g_tlogChannel = g_uicChannel = nullptr;
    g_legacy = g_aion = g_tlog = g_uic = false;
}

bool LogClients::LegacyEnabled() { return g_legacy; }
bool LogClients::AionEnabled()   { return g_aion; }
bool LogClients::TLogEnabled()   { return g_tlog; }
bool LogClients::UicEnabled()    { return g_uic; }

void LogClients::WriteLogLine(const char* line)
{
    if (!g_legacy || !line) return;
    g_legacyChannel->Push(line);
}

void LogClients::WriteAionLog(const char* line)
{
    if (!g_aion || !line) return;
    g_aionChannel->Push(line);
}

void LogClients::WriteTLog(const wchar_t* fmt, ...)
{
    if (!g_tlog || !fmt) return;
    wchar_t wide[8192];
    va_list ap;
    va_start(ap, fmt);
    _vsnwprintf_s(wide, 8192, fmt, ap);
    va_end(ap);
    int n = WideCharToMultiByte(CP_UTF8, 0, wide, -1, nullptr, 0, nullptr, nullptr);
    if (n <= 0) return;
    std::string ansi((size_t)n, 0);
    WideCharToMultiByte(CP_UTF8, 0, wide, -1, &ansi[0], n, nullptr, nullptr);
    if (!ansi.empty() && ansi.back() == 0) ansi.pop_back();
    g_tlogChannel->Push(ansi);
}

bool LogClients::UicHandshake()
{
    if (!g_uic || !g_uicChannel) return false;
    auto& cfg = ChannelChattingServerConfigParser::GetInstance();
    TENCENT_EXTENTION_CONFIG t{};
    cfg.GetTencentExtConfig(t);
    char hello[512];
    snprintf(hello, sizeof(hello), "UIC v%s", t.sdkVersion[0] ? t.sdkVersion : "2.0.0.800");
    g_uicChannel->Push(hello);
    return true;
}
