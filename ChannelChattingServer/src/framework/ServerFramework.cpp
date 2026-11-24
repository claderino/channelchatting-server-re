// ============================================================================
// framework/ServerFramework.cpp — IOCP worker pool + framework lifecycle.
// Implements the engine of REPORT_framework.md §4.1/§4.2/§4.4:
//   CreateIoCompletionPort, _beginthreadex workers, GQCS keys 0/1/2,
//   WSAStartup(0x0202), periodic MainLoop.
// ============================================================================
#include "ServerFramework.h"
#include "TcpSession.h"   // ProcessNetwork
#include "../util/Config.h"
#include "../util/Log.h"
#include <cstdio>

ServerFramework* ServerFramework::s_instance = nullptr;

// ---------------------------------------------------------------------------
// Winsock lifetime — Framework::Init/Deinit, rva 0x579D0/0x57A20 (L88957/80)
// ---------------------------------------------------------------------------
static volatile LONG g_wsaRef = 0;

void EnsureWsa()
{
    if (InterlockedIncrement((volatile LONG*)&g_wsaRef) == 1)
    {
        WSADATA data;
        WSAStartup(0x0202, &data);
    }
}

void ReleaseWsa()
{
    if (InterlockedDecrement((volatile LONG*)&g_wsaRef) == 0)
        WSACleanup();
}

NetworkFramework* NetworkFramework::MakeNetworkFramework()
{
    static NetworkFramework nf;
    static bool started = false;
    if (!started) { EnsureWsa(); started = true; }
    return &nf;
}

NetworkFramework::~NetworkFramework()
{
    ReleaseWsa();
}

// ---------------------------------------------------------------------------
// IoThreadPool
// ---------------------------------------------------------------------------
IoThreadPool* IoThreadPool::Create(int workerThreads, int iocpConcurrency)
{
    // rva 0x574C0 (L88593): first arg > 0, second >= 0.  First arg becomes the
    // worker count (config+4), second the IOCP concurrency limit (config+0).
    if (workerThreads <= 0 || iocpConcurrency < 0) return nullptr;
    EnsureWsa();

    IoThreadPool* p = new (std::nothrow) IoThreadPool();
    if (!p) { ReleaseWsa(); return nullptr; }

    p->iocpThreads = workerThreads;
    p->maxThreads = iocpConcurrency;
    p->completionPort = CreateIoCompletionPort(
        INVALID_HANDLE_VALUE, nullptr, 0, (DWORD)iocpConcurrency);
    if (!p->completionPort)
    {
        p->Destroy();
        ReleaseWsa();
        return nullptr;
    }

    for (int i = 0; i < workerThreads; ++i)
    {
        HANDLE h = (HANDLE)_beginthreadex(nullptr, 0, &IoThreadPool::ThreadProc, p, 0, nullptr);
        if (!h)
        {
            p->PostShutdownNotifications();
            p->Destroy();
            ReleaseWsa();
            return nullptr;
        }
        p->threads.push_back(h);
        InterlockedIncrement((volatile LONG*)&p->referenceCount);
    }
    return p;
}

unsigned __stdcall IoThreadPool::ThreadProc(void* arg)
{
    IoThreadPool* self = static_cast<IoThreadPool*>(arg);
    self->WorkerLoop();
    _endthreadex(0);
    return 0;
}

void IoThreadPool::WorkerLoop()
{
    for (;;)
    {
        DWORD bytes = 0;
        ULONG_PTR key = 0;
        OVERLAPPED* ov = nullptr;
        BOOL ok = GetQueuedCompletionStatus(completionPort, &bytes, &key, &ov, INFINITE);

        // rva 0x59AD0: (!ok && (!ov || !key)) -> _endthreadex(0)
        if (!ok && (!ov || !key)) break;
        if (key == IOC_KEY_SHUTDOWN) break;
        if (!ov) continue;

        if (key == IOC_KEY_TASK)
        {
            // rva 0x59A00 ProcessIoTask: dispatch then recycle the task.
            IoTask* task = reinterpret_cast<IoTask*>(ov);
            if (task->handler) task->handler(task->type, task->param);
            delete task;
        }
        else if (key == IOC_KEY_NETWORK)
        {
            ProcessNetwork(reinterpret_cast<IOCB_OVERLAPPED*>(ov), ok, bytes);
        }
        // Unknown keys are ignored (as in the original).
    }
}

bool IoThreadPool::AssociateSocket(SOCKET s)
{
    if (!completionPort || s == INVALID_SOCKET) return false;
    return CreateIoCompletionPort((HANDLE)s, completionPort,
                                  (ULONG_PTR)IOC_KEY_NETWORK, 0) == completionPort;
}

bool IoThreadPool::PostIoTask(IoTask* task)
{
    if (!completionPort || !task) return false;
    return PostQueuedCompletionStatus(completionPort, 0,
                                      (ULONG_PTR)IOC_KEY_TASK,
                                      reinterpret_cast<LPOVERLAPPED>(task)) != FALSE;
}

void IoThreadPool::PostIoTask(int32_t type, void* param, void (*handler)(int32_t, void*))
{
    IoTask* t = new (std::nothrow) IoTask();
    if (!t) return;
    t->type = type;
    t->param = param;
    t->handler = handler;
    if (!PostIoTask(t)) delete t;
}

void IoThreadPool::PostShutdownNotifications()
{
    if (!completionPort) return;
    for (size_t i = 0; i < threads.size(); ++i)
        PostQueuedCompletionStatus(completionPort, 0, (ULONG_PTR)IOC_KEY_SHUTDOWN, nullptr);
}

void IoThreadPool::Destroy()
{
    // rva 0x57540/0x59CF0: wait for in-flight references, signal every worker,
    // join and close handles, close the IOCP, then free.
    if (!completionPort) { delete this; return; }

    while (referenceCount > 0)
    {
        if (!SwitchToThread()) Sleep(100);
    }
    stopping = true;
    PostShutdownNotifications();
    for (size_t i = 0; i < threads.size(); ++i)
    {
        if (threads[i])
        {
            WaitForSingleObject(threads[i], INFINITE);
            CloseHandle(threads[i]);
        }
    }
    threads.clear();
    CloseHandle(completionPort);
    completionPort = nullptr;
    delete this;
}

// ---------------------------------------------------------------------------
// ServerFramework lifecycle
// ---------------------------------------------------------------------------
ServerFramework::ServerFramework(IoThreadPool& internal, IoThreadPool& external)
    : m_ioThreadPool_internal(internal), m_ioThreadPool_external(external)
{
    s_instance = this;
}

int ServerFramework::Init(ChannelChattingServerConfigParser& cfg)
{
    // Original: rva 0x103280 reads <MODULES> and builds connection objects via
    // the virtual MakeConnectionObject (REPORT_framework.md §4.1).
    std::vector<SERVER_MODULE_CONFIG> mods;
    if (!cfg.GetModules(mods)) { LogErrorA("Failed in loading the modules config."); return -1; }
    LogInfoA("Init: %zu module config entries", mods.size());
    if (s_instance)
    {
        for (auto& m : mods)
        {
            LogInfoA("Init: making connection object for CONNECTION_ID=%d type=%d port=%u",
                     m.connectionId, m.connectionType, m.port);
            IConnection* c = s_instance->MakeConnectionObject(m.connectionId);
            if (c) s_instance->m_connections.push_back(c);
            else LogErrorA("MakeConnectionObject(%d) returned null", m.connectionId);
        }
    }
    return 0;
}

int ServerFramework::StartServer()
{
    if (!s_instance) return -1;
    for (auto* c : s_instance->m_connections)
    {
        if (!c) continue;
        if (c->StartService() != 0)
        {
            LogErrorA("StartService failed for a connection object.");
            return -1;
        }
    }
    LogInfoA("ServerFramework::StartServer succeeded (%zu listeners)", s_instance->m_connections.size());
    return 0;
}

void ServerFramework::MainLoop(unsigned long tickMs)
{
    LogInfoA("ServerFramework::MainLoop() MainLoop Start");
    extern volatile bool g_serviceStop;
    // The original uses a waitable auto-reset PeriodicTimer (rva 0x102D90);
    // Sleep(tickMs) yields the same cadence for the reconstruction.
    while (!g_serviceStop)
    {
        Sleep(tickMs);
        if (!s_instance) continue;
        // Manager.Connect() / Manager.KeepAlive() top up pending AcceptEx
        // operations and sweep session timeouts (§4.2, §4.11).
        for (IConnection* c : s_instance->m_connections)
        {
            if (!c) continue;
            c->Connect(0);
            c->KeepAlive();
        }
        s_instance->KeepAlive();
    }
    LogInfoA("ServerFramework::MainLoop() MainLoop End");
}

void ServerFramework::StopServer()
{
    extern volatile bool g_serviceStop;
    g_serviceStop = true;
    if (s_instance)
        for (auto* c : s_instance->m_connections) if (c) c->StopService();
}
