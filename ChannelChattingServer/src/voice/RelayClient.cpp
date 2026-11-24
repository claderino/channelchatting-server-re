// ============================================================================
// voice/RelayClient.cpp - RA framing, request encoding and response decoding.
// ============================================================================
#include "RelayClient.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <thread>
#include <windows.h>
#include <ws2tcpip.h>

// ---------------------------------------------------------------------------
// Bounds-checked reader (the original throws an AVSerializationException).
// ---------------------------------------------------------------------------
void RelayReader::require(size_t n) const
{
    if (n > remaining()) throw AVSerializationException{};
}
uint8_t RelayReader::u8()
{
    require(1); uint8_t v = *m_p; ++m_p; return v;
}
uint16_t RelayReader::u16()
{
    require(2);
    uint16_t v = (uint16_t)(m_p[0] | (m_p[1] << 8)); m_p += 2; return v;
}
uint32_t RelayReader::u32()
{
    require(4);
    uint32_t v = (uint32_t)m_p[0] | ((uint32_t)m_p[1] << 8) |
                 ((uint32_t)m_p[2] << 16) | ((uint32_t)m_p[3] << 24);
    m_p += 4; return v;
}
void RelayReader::bytes(uint8_t* dst, size_t n)
{
    require(n); if (n) std::memcpy(dst, m_p, n); m_p += n;
}

// ---------------------------------------------------------------------------
// RelayClientImpl
// ---------------------------------------------------------------------------
namespace
{
constexpr size_t kMaxRecvBuffer = 0x40000;  // original hard cap
constexpr size_t kMaxFrame      = 0x803;    // original sanity cap

struct RelayClientImpl final : IRelayClient
{
    explicit RelayClientImpl(RelayClientListener* l) : m_listener(l) {}
    ~RelayClientImpl() override { Disconnect(); }

    RelayClientListener* m_listener;
    SOCKET m_socket = INVALID_SOCKET;
    std::atomic<bool> m_connected{false};
    std::atomic<bool> m_stop{false};
    std::thread m_recvThread;
    std::mutex m_sendLock;
    std::vector<uint8_t> m_recv;

    // ---- frame helpers ----------------------------------------------------
    // Builds [u8 type][u16 length][body] and sends it on the TCP socket.
    bool SendFrame(uint8_t type, const std::vector<uint8_t>& body)
    {
        if (type > 8 || body.size() + 3 > kMaxFrame) return false;
        std::vector<uint8_t> frame;
        frame.reserve(3 + body.size());
        frame.push_back(type);
        uint16_t len = (uint16_t)(body.size() + 3);
        frame.push_back((uint8_t)(len & 0xFF));
        frame.push_back((uint8_t)(len >> 8));
        frame.insert(frame.end(), body.begin(), body.end());

        std::lock_guard<std::mutex> lk(m_sendLock);
        if (m_socket == INVALID_SOCKET) return false;
        size_t sent = 0;
        while (sent < frame.size())
        {
            int n = ::send(m_socket, (const char*)frame.data() + sent,
                           (int)(frame.size() - sent), 0);
            if (n <= 0) { m_connected = false; return false; }
            sent += (size_t)n;
        }
        if (m_listener) m_listener->OnSendRaw((const char*)frame.data(), (uint32_t)frame.size());
        return true;
    }

    static void put_u32(std::vector<uint8_t>& b, uint32_t v)
    {
        b.push_back((uint8_t)v); b.push_back((uint8_t)(v >> 8));
        b.push_back((uint8_t)(v >> 16)); b.push_back((uint8_t)(v >> 24));
    }
    static void put_u16(std::vector<uint8_t>& b, uint16_t v)
    {
        b.push_back((uint8_t)v); b.push_back((uint8_t)(v >> 8));
    }

    // ---- IRelayClient -----------------------------------------------------
    bool CreateSessionRoom(uint32_t jobId, const SessionRoomConf& conf) override
    {
        std::vector<uint8_t> body;
        body.reserve(18 + 4 * conf.userids.size());
        put_u32(body, jobId);
        put_u32(body, conf.maxUserCount);
        put_u32(body, conf.timeStamp);
        put_u32(body, conf.usercount);
        uint32_t count = (uint32_t)(std::min<size_t>(conf.userids.size(), 0xFFFF));
        put_u16(body, (uint16_t)count);
        for (uint32_t i = 0; i < count; ++i) put_u32(body, conf.userids[i]);
        return SendFrame(1, body);
    }
    bool DestroySessionRoom(uint32_t jobId, uint32_t roomId) override
    {
        std::vector<uint8_t> body; put_u32(body, jobId); put_u32(body, roomId);
        return SendFrame(2, body);
    }
    bool RegisterUserInfoToSessionRoom(uint32_t jobId, uint32_t roomId, uint32_t srcId) override
    {
        std::vector<uint8_t> body;
        put_u32(body, jobId); put_u32(body, roomId); put_u32(body, srcId);
        return SendFrame(3, body);
    }
    bool KickUser(uint32_t jobId, uint32_t roomId, uint32_t srcId) override
    {
        std::vector<uint8_t> body;
        put_u32(body, jobId); put_u32(body, roomId); put_u32(body, srcId);
        return SendFrame(4, body);
    }
    bool Connect(const char* addr, uint16_t port) override
    {
        if (!addr || !*addr || port == 0) return false;
        // The agent releases/reallocs before reconnecting, but never reuse a
        // live receive thread if some other caller gets here first.
        if (m_connected.load() || m_recvThread.joinable() || m_socket != INVALID_SOCKET)
            return false;
        WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
        SOCKET s = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (s == INVALID_SOCKET) return false;
        addrinfo hints{}; hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
        addrinfo* ai = nullptr;
        char portStr[16]; _itoa_s(port, portStr, 10);
        if (::getaddrinfo(addr, portStr, &hints, &ai) != 0 || !ai)
        {
            ::closesocket(s); return false;
        }
        bool ok = ::connect(s, ai->ai_addr, (int)ai->ai_addrlen) == 0;
        ::freeaddrinfo(ai);
        if (!ok) { ::closesocket(s); return false; }

        m_socket = s;
        m_connected = true;
        m_stop = false;
        m_recv.clear();
        m_recvThread = std::thread([this] { RecvLoop(); });
        return true;
    }
    void Disconnect() override
    {
        m_stop = true;
        m_connected = false;
        if (m_socket != INVALID_SOCKET)
        {
            ::shutdown(m_socket, SD_BOTH);
            ::closesocket(m_socket);
            m_socket = INVALID_SOCKET;
        }
        if (m_recvThread.joinable()) m_recvThread.join();
    }
    bool IsConnected() const override { return m_connected.load(); }

    // ---- receive / dispatch ----------------------------------------------
    uint32_t OnReceive(const char* data, uint32_t len) override
    {
        if (!data || len == 0) return len;
        if (m_recv.size() + len > kMaxRecvBuffer)
        {
            OutputDebugStringW(L"Exceed MAX_RECVBUFF_SIZE");
            return 0;
        }
        m_recv.insert(m_recv.end(), (const uint8_t*)data, (const uint8_t*)data + len);

        while (m_recv.size() >= 3)
        {
            uint8_t type = m_recv[0];
            uint16_t size = (uint16_t)(m_recv[1] | (m_recv[2] << 8));
            if (size < 3) { m_connected = false; return 0; }
            if (size > m_recv.size()) break;     // wait for the remainder
            if (size > kMaxFrame) return 0;

            std::vector<uint8_t> body(m_recv.begin() + 3, m_recv.begin() + size);
            try
            {
                if (!Dispatch(type, body)) return 0;
            }
            catch (const AVSerializationException&)
            {
                // Original HandlerState<>::Handle catches and returns false.
                return 0;
            }
            m_recv.erase(m_recv.begin(), m_recv.begin() + size);
        }
        return len;
    }

    bool Dispatch(uint8_t type, const std::vector<uint8_t>& body)
    {
        if (!m_listener) return true;
        RelayReader r(body.data(), body.size());
        switch (type)
        {
        case 0: // ping
            m_listener->OnRelayAdmPing(); break;
        case 1: // CREATE_ROOM_RES
        {
            uint32_t jobId  = r.u32();
            uint32_t result = r.u32();
            uint32_t roomId = r.u32();
            uint32_t f4     = r.u32();
            uint16_t count  = r.u16();
            if (count > 256) return false;
            std::vector<SessionUserInfo> users(count);
            for (uint16_t i = 0; i < count; ++i)
            {
                users[i].userId = r.u32();
                r.bytes(users[i].authKey, sizeof(users[i].authKey));
            }
            if (r.remaining() != 0) return false;
            m_listener->OnRelayAdmRoomCreateRes(jobId, result, roomId, f4, users);
            break;
        }
        case 2: // DESTROY_ROOM_RES
        {
            uint32_t jobId  = r.u32();
            uint32_t roomId = r.u32();
            uint32_t result = r.u32();
            (void)r.u32();  // trailing field, unused by the original listener
            m_listener->OnRelayAdmRoomDestroyRes(jobId, result, roomId);
            break;
        }
        case 3: // REGISTER_USER_RES
        {
            uint32_t jobId  = r.u32();
            uint32_t roomId = r.u32();
            uint32_t result = r.u32();
            uint32_t srcId  = r.u32();
            uint8_t key[16]; r.bytes(key, sizeof(key));
            m_listener->OnRelayAdmRegisterUserRes(jobId, result, roomId, srcId, key);
            break;
        }
        case 4: // KICK_USER_RES
        {
            uint32_t jobId  = r.u32();
            uint32_t roomId = r.u32();
            uint32_t srcId  = r.u32();
            uint32_t result = r.u32();
            m_listener->OnRelayAdmPeerKickRes(jobId, result, roomId, srcId);
            break;
        }
        case 5: { uint32_t a = r.u32(), b = r.u32(); m_listener->OnRelayAdmPeerEnterRoom(a, b); break; }
        case 6: { uint32_t a = r.u32(), b = r.u32(); m_listener->OnRelayAdmPeerLeaveRoom(a, b); break; }
        case 7: { uint32_t a = r.u32(), b = r.u32(); m_listener->OnRelayAdmPeerEnterTimeout(a, b); break; }
        case 8: { uint32_t roomId = r.u32(); m_listener->OnRelayAdmRoomDestroyed(roomId); break; }
        default: return true;   // unknown type: _HandleNULL
        }
        return true;
    }

    void RecvLoop()
    {
        char buf[4096];
        while (!m_stop && m_socket != INVALID_SOCKET)
        {
            int n = ::recv(m_socket, buf, sizeof(buf), 0);
            if (n <= 0) break;
            OnReceive(buf, (uint32_t)n);
        }
        bool wasConnected = m_connected.exchange(false);
        if (wasConnected && m_listener) m_listener->OnDisconnected();
    }
};
} // namespace

IRelayClient* IRelayClient::Alloc(RelayClientListener* listener)
{
    if (!listener) return nullptr;
    return new RelayClientImpl(listener);
}
void IRelayClient::Release(IRelayClient*& client)
{
    delete client;
    client = nullptr;
}

// RelayClient.xml parsing moved to RelayClientConfig.cpp (voice-owned).