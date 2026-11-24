// ============================================================================
// servers/Servers.cpp — generic listener: WSAStartup, socket/bind/listen,
// accept loop and the u16-length framing pump (the original PacketParser has
// headerLength=2; see REPORT_framework.md §4 / REPORT_interserver.md §1.4).
//
// Each accepted connection runs ClientThread(); complete frames (length >= 4,
// length includes the 4-byte header) are passed to the module's OnFrame().
// Partial frames stay in ServerConnection::inbox.  A malformed length or a
// recv() error closes the connection and invokes OnDisconnected().
// ============================================================================
#include "Servers.h"
#include "../util/Log.h"
#include <process.h>      // _beginthreadex
#include <memory>         // std::unique_ptr
#include <algorithm>      // std::remove

namespace {
    struct ServerThreadCtx { ListenerServer* self; ServerConnection* conn; };

    LONG g_wsaRef = 0;
    void EnsureWsa()
    {
        if (InterlockedIncrement(&g_wsaRef) == 1)
        {
            WSADATA wsa{};
            WSAStartup(MAKEWORD(2, 2), &wsa);
        }
    }
}

ListenerServer::ListenerServer(uint16_t port, int32_t maxSessions, int32_t recvBuf, int32_t sendBuf)
    : m_port(port), m_maxSessions(maxSessions), m_recvBuf(recvBuf), m_sendBuf(sendBuf)
{
}

ListenerServer::~ListenerServer()
{
    StopService();
}

int ListenerServer::StartService()
{
    EnsureWsa();
    m_stop = false;
    m_listen = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_listen == INVALID_SOCKET)
    {
        LogErrorA("%s: socket() failed port %u (WSAError=%d)", GetServerName(), m_port, WSAGetLastError());
        return -1;
    }
    BOOL reuse = TRUE;
    setsockopt(m_listen, SOL_SOCKET, SO_REUSEADDR, (const char*)&reuse, sizeof(reuse));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;     // original: cfg.net.srcAddr (host attribute)
    addr.sin_port = htons(m_port);
    if (bind(m_listen, (sockaddr*)&addr, sizeof(addr)) != 0)
    {
        LogErrorA("%s: bind() failed on port %u, WSAError=%d", GetServerName(), m_port, WSAGetLastError());
        return -1;
    }
    if (listen(m_listen, SOMAXCONN) != 0)
    {
        LogErrorA("%s: listen() failed on port %u, WSAError=%d", GetServerName(), m_port, WSAGetLastError());
        return -1;
    }
    LogNoticeA("%s: listening on port %u (maxSessions=%d recvBuf=%d sendBuf=%d)",
               GetServerName(), m_port, m_maxSessions, m_recvBuf, m_sendBuf);

    m_acceptThread = (HANDLE)_beginthreadex(nullptr, 0,
        [](void* p) -> unsigned { static_cast<ListenerServer*>(p)->AcceptThread(); return 0; },
        this, 0, nullptr);
    if (!m_acceptThread)
    {
        LogErrorA("%s: accept thread creation failed", GetServerName());
        return -1;
    }
    return 0;
}

void ListenerServer::StopService()
{
    m_stop = true;
    if (m_listen != INVALID_SOCKET)
    {
        closesocket(m_listen);
        m_listen = INVALID_SOCKET;
    }
    // Unblock all recv() calls so ClientThread() can run its teardown.
    {
        std::lock_guard<std::mutex> lk(m_connsLock);
        for (auto* c : m_conns)
            if (c && c->sock != INVALID_SOCKET) shutdown(c->sock, SD_BOTH);
    }
    HANDLE accept = m_acceptThread;
    if (accept) { WaitForSingleObject(accept, 2000); CloseHandle(accept); m_acceptThread = nullptr; }

    std::vector<HANDLE> threads;
    {
        std::lock_guard<std::mutex> lk(m_connsLock);
        threads = m_clientThreads;
    }
    for (HANDLE h : threads)
        if (h) { WaitForSingleObject(h, 2000); CloseHandle(h); }
    {
        std::lock_guard<std::mutex> lk(m_connsLock);
        m_clientThreads.clear();
        m_conns.clear();
    }
    LogInfoA("%s: StopService", GetServerName());
}

void ListenerServer::AcceptThread()
{
    unsigned long lastIdle = GetTickCount();
    while (!m_stop && m_listen != INVALID_SOCKET)
    {
        sockaddr_in client{};
        int clen = sizeof(client);
        SOCKET s = accept(m_listen, (sockaddr*)&client, &clen);
        if (s == INVALID_SOCKET)
        {
            if (m_stop) break;
            if (GetTickCount() - lastIdle >= 1000)
            {
                lastIdle = GetTickCount();
                OnIdle();
            }
            Sleep(5);
            continue;
        }
        if (m_stop) { closesocket(s); break; }

        auto* c = new ServerConnection();
        c->sock = s;
        strcpy_s(c->peerIp, sizeof(c->peerIp), inet_ntoa(client.sin_addr));
        c->peerPort = ntohs(client.sin_port);
        {
            std::lock_guard<std::mutex> lk(m_connsLock);
            m_conns.push_back(c);
        }
        OnConnected(c);   // module allocates its session and stores it in c->appData

        auto* ctx = new ServerThreadCtx{ this, c };
        HANDLE h = (HANDLE)_beginthreadex(nullptr, 0,
            [](void* p) -> unsigned {
                std::unique_ptr<ServerThreadCtx> t(static_cast<ServerThreadCtx*>(p));
                t->self->ClientThread(t->conn);
                return 0;
            }, ctx, 0, nullptr);
        if (!h)
        {
            OnDisconnected(c);
            closesocket(c->sock);
            {
                std::lock_guard<std::mutex> lk(m_connsLock);
                m_conns.erase(std::remove(m_conns.begin(), m_conns.end(), c), m_conns.end());
            }
            delete c;
            continue;
        }
        {
            std::lock_guard<std::mutex> lk(m_connsLock);
            m_clientThreads.push_back(h);
        }
    }
}

void ListenerServer::ClientThread(ServerConnection* c)
{
    std::vector<unsigned char> chunk(8192);
    while (!m_stop && !c->closing && c->sock != INVALID_SOCKET)
    {
        int n = recv(c->sock, (char*)chunk.data(), (int)chunk.size(), 0);
        if (n <= 0) break;             // orderly shutdown or socket error
        c->inbox.insert(c->inbox.end(), chunk.begin(), chunk.begin() + n);

        // U16 length framing; a value < 4 (or with the high bit set, matching
        // the original's int16 GetPacketLength check) is a protocol violation.
        while (c->inbox.size() >= 2)
        {
            uint16_t raw = (uint16_t)((uint16_t)c->inbox[0] | ((uint16_t)c->inbox[1] << 8));
            if ((int16_t)raw < 4) { c->closing = true; break; }
            const size_t len = (size_t)raw;
            if (c->inbox.size() < len) break;    // wait for the rest of the frame
            OnFrame(c, c->inbox.data(), (int)len);
            c->inbox.erase(c->inbox.begin(), c->inbox.begin() + len);
            if (c->closing) break;
        }
    }

    OnDisconnected(c);   // module teardown (removes the session from its maps)
    if (c->sock != INVALID_SOCKET) closesocket(c->sock);
    c->sock = INVALID_SOCKET;
    {
        std::lock_guard<std::mutex> lk(m_connsLock);
        m_conns.erase(std::remove(m_conns.begin(), m_conns.end(), c), m_conns.end());
    }
    delete c;
}

bool ListenerServer::SendRaw(ServerConnection* c, const unsigned char* buf, int len)
{
    if (!c || !buf || len <= 0 || c->closing || c->sock == INVALID_SOCKET) return false;
    std::lock_guard<std::mutex> lk(c->sendLock);
    int sent = 0;
    while (sent < len)
    {
        int n = send(c->sock, (const char*)buf + sent, len - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

void ListenerServer::CloseConnection(ServerConnection* c)
{
    if (!c || c->closing) return;
    c->closing = true;
    shutdown(c->sock, SD_BOTH);
    closesocket(c->sock);
    c->sock = INVALID_SOCKET;
}
