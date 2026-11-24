// ============================================================================
// framework/ServerFramework.h — complete IOCP engine + server framework.
//
// Public surface is preserved from the skeleton so the app layer compiles
// unchanged; the implementation is now the engine described in
// analysis/REPORT_framework.md (IOCP keys 0/1/2, WSAStartup, worker threads,
// accept/recv/send completion dispatch).
// ============================================================================
#pragma once
#include "FrameworkCommon.h"
#include <vector>
#include <string>

// Completion keys — IoThreadProc (rva 0x59AD0, L91329):
//   0 -> thread shutdown (NULL overlapped), 1 -> io_task, 2 -> socket IO.
enum IoCompletionKey
{
    IOC_KEY_SHUTDOWN = 0,
    IOC_KEY_TASK     = 1,
    IOC_KEY_NETWORK  = 2,
};

// io_task (simplified from udts.txt L25265: type/param/queue/next).
struct IoTask
{
    int32_t type;
    void*   param;
    void    (*handler)(int32_t type, void* param);
};

// Forward declaration: implemented in TcpSession.cpp, called by IO workers.
struct IOCB_OVERLAPPED;
void ProcessNetwork(IOCB_OVERLAPPED* ov, BOOL ok, DWORD bytes);

class TcpNode;
class TcpNodeHandler;

class IoThreadPool
{
public:
    // Original signature (rva 0x574C0, L88592).  Disassembly shows the FIRST
    // argument becomes io_thread_pool_config.workerThreadCount (number of
    // _beginthreadex workers, must be > 0) and the SECOND becomes
    // concurrentThreadCount (CreateIoCompletionPort limit, must be >= 0).
    static IoThreadPool* Create(int workerThreads, int iocpConcurrency);
    void Destroy();

    // Associate a socket with this pool's IOCP using completion key 2
    // (rva 0x59E60, L91589).
    bool AssociateSocket(SOCKET s);

    // Key 1: inject an out-of-band task.  Takes ownership of 'task'.
    bool PostIoTask(IoTask* task);
    void PostIoTask(int32_t type, void* param, void (*handler)(int32_t, void*));

    // Key 0: one shutdown notification per worker (rva 0x59CF0, L91485).
    void PostShutdownNotifications();

    // rva 0x576B0 / 0x57840 (L88732 / L88845).  Implemented in TcpNode.cpp.
    TcpNode* CreateTcpServer(const char* ip, uint16_t port, int recvBuf, int sndBuf,
                             TcpNodeHandler* handler);
    TcpNode* CreateTcpClient(const char* ip, uint16_t port, int recvBuf, int sndBuf,
                             TcpNodeHandler* handler);

    // Compatibility fields kept from the skeleton.
    HANDLE completionPort = nullptr;
    int    iocpThreads = 0;   // number of spawned worker threads (first Create arg)
    int    maxThreads = 0;    // IOCP concurrency limit (second Create arg)

    // Engine state (mirrors io_thread_pool, udts.txt L25256).
    CRITICAL_SECTION lock;
    std::vector<HANDLE> threads;
    volatile long referenceCount = 0;
    bool stopping = false;

private:
    IoThreadPool() { InitializeCriticalSection(&lock); }
    ~IoThreadPool() { DeleteCriticalSection(&lock); }

    static unsigned __stdcall ThreadProc(void* arg);
    void WorkerLoop();
};

class IConnection
{
public:
    virtual ~IConnection() = default;
    virtual int  StartService() = 0;   // bind+listen (server) or connect (client)
    virtual void StopService() = 0;

    // Original IConnection vtable also carries these; defaults keep the
    // existing ListenerServer implementation source-compatible.
    virtual void Connect(int) {}
    virtual void KeepAlive() {}
};

class NetworkFramework
{
public:
    static NetworkFramework* MakeNetworkFramework();
    ~NetworkFramework();
};

// The original ServerFramework owns the connection manager and the config;
// Init/StartServer/MainLoop/StopServer are static in the original (called on
// g_chatServer but implemented statically — see REPORT_chatlogic.md §1).
class ChannelChattingServerConfigParser;
class ServerFramework
{
public:
    ServerFramework(IoThreadPool& internal, IoThreadPool& external);
    virtual ~ServerFramework() = default;

    virtual IConnection* MakeConnectionObject(int connectionId) = 0;
    virtual void KeepAlive() {}

    static int  Init(ChannelChattingServerConfigParser& cfg);
    static int  StartServer();
    static void MainLoop(unsigned long tickMs);
    static void StopServer();

    IoThreadPool& m_ioThreadPool_internal;
    IoThreadPool& m_ioThreadPool_external;
    std::vector<IConnection*> m_connections;
    static ServerFramework* s_instance;
};
