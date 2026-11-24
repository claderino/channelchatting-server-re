// ============================================================================
// framework/FrameworkCommon.h — shared primitives of the reconstructed
// ChannelChattingServer network framework.
//
// The types below mirror the original engine's support types (CriticalSection,
// AutoResourceManagement, send_info, io_thread... — see REPORT_framework.md §3
// and §4.3).  winsock2.h is included BEFORE windows.h, as required.
// ============================================================================
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdio>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <process.h>
#include <vector>
#include <string>
#include <new>

// ---------------------------------------------------------------------------
// Locks — thin RAII wrappers (REPORT_framework.md §4.3, rva 0x2D60/0x2DB0/0x2DE0)
// ---------------------------------------------------------------------------
class CriticalSection
{
public:
    CriticalSection() { InitializeCriticalSection(&cs); }
    ~CriticalSection() { DeleteCriticalSection(&cs); }
    void Enter() { EnterCriticalSection(&cs); }
    void Leave() { LeaveCriticalSection(&cs); }
    CRITICAL_SECTION cs;
};

class ScopeLock
{
public:
    explicit ScopeLock(CriticalSection& c) : m_cs(c) { m_cs.Enter(); }
    ~ScopeLock() { m_cs.Leave(); }
    ScopeLock(const ScopeLock&) = delete;
    ScopeLock& operator=(const ScopeLock&) = delete;
private:
    CriticalSection& m_cs;
};

class ScopeCriticalSection
{
public:
    explicit ScopeCriticalSection(CRITICAL_SECTION& c) : m_cs(c) { EnterCriticalSection(&m_cs); }
    ~ScopeCriticalSection() { LeaveCriticalSection(&m_cs); }
    ScopeCriticalSection(const ScopeCriticalSection&) = delete;
    ScopeCriticalSection& operator=(const ScopeCriticalSection&) = delete;
private:
    CRITICAL_SECTION& m_cs;
};

// ---------------------------------------------------------------------------
// AutoResourceManagement<T> / AutoDestroyWrapper<T> / AutoReleaseWrapper<T>
// (REPORT_framework.md §4.3, udts.txt L5215/L11220/L12858). sizeof == 0x10.
// ---------------------------------------------------------------------------
template <class T>
class AutoDestroyWrapper
{
public:
    AutoDestroyWrapper() : m_resource(nullptr) {}
    explicit AutoDestroyWrapper(T* p) : m_resource(p) {}
    virtual ~AutoDestroyWrapper() { if (m_resource) m_resource->Destroy(); }
    AutoDestroyWrapper(const AutoDestroyWrapper&) = delete;
    AutoDestroyWrapper& operator=(const AutoDestroyWrapper&) = delete;
    void Reset(T* p)
    {
        if (m_resource) m_resource->Destroy();
        m_resource = p;
    }
    T* Get() const { return m_resource; }
    T* operator->() const { return m_resource; }
    explicit operator bool() const { return m_resource != nullptr; }
    T* m_resource; // +0x08
};

template <class T>
class AutoReleaseWrapper
{
public:
    AutoReleaseWrapper() : m_resource(nullptr) {}
    explicit AutoReleaseWrapper(T* p) : m_resource(p) {}
    virtual ~AutoReleaseWrapper() { if (m_resource) m_resource->Release(); }
    AutoReleaseWrapper(const AutoReleaseWrapper&) = delete;
    AutoReleaseWrapper& operator=(const AutoReleaseWrapper&) = delete;
    void Reset(T* p) { if (m_resource) m_resource->Release(); m_resource = p; }
    T* Get() const { return m_resource; }
    T* operator->() const { return m_resource; }
    explicit operator bool() const { return m_resource != nullptr; }
    T* m_resource; // +0x08
};

// ---------------------------------------------------------------------------
// OVERLAPPED plus the engine's session back-pointer at +0x20.
// ProcessNetwork computes `session* s = (session*)((char*)ov + 0x20)`
// (rva 0x59120, L90631) — i.e. every completion object is OVERLAPPED(0x20)
// followed immediately by the owning engine-session pointer.
// ---------------------------------------------------------------------------
struct IOCB_OVERLAPPED
{
    OVERLAPPED overlapped;   // +0x00 (0x20)
    void*      sessionBack;  // +0x20
};
static_assert(sizeof(IOCB_OVERLAPPED) == 0x28, "IOCB_OVERLAPPED layout");

// ---------------------------------------------------------------------------
// Engine C structs (verbatim sizes from udts.txt L25143-L25277).  They are
// kept byte-compatible so the IO code can be reasoned about against the
// original disassembly even though the reconstruction uses C++ wrappers.
// ---------------------------------------------------------------------------
struct io_thread_pool_config
{
    int32_t concurrentThreadCount; // +0 — IOCP concurrency limit
    int32_t workerThreadCount;     // +4 — number of worker threads
};

struct io_thread
{
    HANDLE     threadHandle;     // +0x00
    void*      ioThreadPool;     // +0x08
    io_thread* prevIoThread;     // +0x10
    io_thread* nextIoThread;     // +0x18
};

struct io_thread_pool
{
    io_thread_pool_config config;   // +0x00
    HANDLE     completionPort;      // +0x08
    CRITICAL_SECTION ioThreadLock;  // +0x10 (0x28 bytes -> +0x38)
    io_thread* frontIoThread;       // +0x38
    io_thread* backIoThread;        // +0x40
    int32_t    referenceCount;      // +0x48
};

struct io_task
{
    int32_t    ioTaskType;      // +0x00
    void*      ioTaskParam;     // +0x08
    void*      ioTaskQueue;     // +0x10
    io_task*   nextIoTask;      // +0x18
};

struct send_info
{
    char*      data;      // +0x00
    int32_t    length;    // +0x08
    int32_t    offset;    // +0x0c
    addrinfo*  addrinfo_; // +0x10
    void*      param;     // +0x18 (Packet* for this server)
    send_info* next;      // +0x20
};
static_assert(sizeof(send_info) == 0x28, "send_info layout");

// Engine socket options — rva 0x57E90/0x57F60 (L89301/L89360):
//   ioctlsocket(FIONBIO,1), SO_RCVBUF=0, SO_SNDBUF=0, SO_REUSEADDR=1,
//   TCP_NODELAY=1, WSA_FLAG_OVERLAPPED.
inline SOCKET CreateOverlappedTcpSocket()
{
    SOCKET s = WSASocketW(AF_INET, SOCK_STREAM, IPPROTO_TCP, nullptr, 0, WSA_FLAG_OVERLAPPED);
    if (s == INVALID_SOCKET) return INVALID_SOCKET;
    u_long nonblock = 1;
    ioctlsocket(s, FIONBIO, &nonblock);
    int zero = 0, one = 1;
    setsockopt(s, SOL_SOCKET, SO_RCVBUF, (const char*)&zero, sizeof(zero));
    setsockopt(s, SOL_SOCKET, SO_SNDBUF, (const char*)&zero, sizeof(zero));
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&one, sizeof(one));
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char*)&one, sizeof(one));
    return s;
}

