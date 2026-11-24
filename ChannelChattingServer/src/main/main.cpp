// ============================================================================
// main.cpp — entry point of the reconstructed ChannelChattingServer.
// (see header comment below for the original's call sequence and rvas)
// ============================================================================
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <cstdio>
#include <cstring>
#include <winsock2.h>
#include <windows.h>
#include "../util/Config.h"
#include "../chat/ChatServer.h"
#include "../monitor/MiniDump.h"
#include "../monitor/MailReport.h"
#include "../monitor/PerformanceMonitor.h"
#include "../monitor/LogClients.h"
#include "../monitor/ChatServerList.h"
#include "../monitor/UnitTest.h"
#include "../monitor/SpamReport.h"

static BOOL WINAPI ConsoleCtrlHandler(DWORD type);

// ---- Windows service support (original: service_main 0xEE3B0, service_handler 0xEC2A0) ----
static SERVICE_STATUS_HANDLE g_svcStatusHandle = nullptr;
static SERVICE_STATUS g_svcStatus{};
static void WINAPI ServiceHandler(DWORD ctrl)
{
    if (ctrl == SERVICE_CONTROL_STOP || ctrl == SERVICE_CONTROL_SHUTDOWN)
    {
        extern volatile bool g_serviceStop;
        g_serviceStop = true;
        if (g_svcStatusHandle)
        {
            g_svcStatus.dwCurrentState = SERVICE_STOP_PENDING;
            SetServiceStatus(g_svcStatusHandle, &g_svcStatus);
        }
    }
}
static void WINAPI ServiceMain(DWORD, LPWSTR*)
{
    g_svcStatusHandle = RegisterServiceCtrlHandlerW(L"ChannelChattingServer", &ServiceHandler);
    if (g_svcStatusHandle)
    {
        g_svcStatus.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
        g_svcStatus.dwCurrentState = SERVICE_RUNNING;
        g_svcStatus.dwControlsAccepted = SERVICE_ACCEPT_STOP | SERVICE_ACCEPT_SHUTDOWN;
        SetServiceStatus(g_svcStatusHandle, &g_svcStatus);
    }
    // same boot path as console mode
    int rc = ChatServer::Initialize(0, nullptr);
    if (rc == 0) ServerFramework::MainLoop(1000);
    ChatServer::Finialize();
    if (g_svcStatusHandle)
    {
        g_svcStatus.dwCurrentState = SERVICE_STOPPED;
        SetServiceStatus(g_svcStatusHandle, &g_svcStatus);
    }
}

static int ServiceInstall()
{
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CREATE_SERVICE);
    if (!scm) { printf("OpenSCManager failed %lu\n", GetLastError()); return 1; }
    SC_HANDLE svc = CreateServiceW(scm, L"ChannelChattingServer", L"ChannelChattingServer",
        SERVICE_ALL_ACCESS, SERVICE_WIN32_OWN_PROCESS, SERVICE_DEMAND_START, SERVICE_ERROR_NORMAL,
        path, nullptr, nullptr, nullptr, nullptr, nullptr);
    if (!svc) { printf("CreateService failed %lu\n", GetLastError()); CloseServiceHandle(scm); return 1; }
    SERVICE_DESCRIPTIONW desc{ const_cast<LPWSTR>(L"NCSoft Blade & Soul channel chat server (reconstructed)") };
    ChangeServiceConfig2W(svc, SERVICE_CONFIG_DESCRIPTION, &desc);
    printf("installed\n");
    CloseServiceHandle(svc); CloseServiceHandle(scm);
    return 0;
}
static int ServiceUninstall()
{
    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_ALL_ACCESS);
    if (!scm) { printf("OpenSCManager failed %lu\n", GetLastError()); return 1; }
    SC_HANDLE svc = OpenServiceW(scm, L"ChannelChattingServer", SERVICE_ALL_ACCESS | DELETE);
    if (!svc) { printf("OpenService failed %lu\n", GetLastError()); CloseServiceHandle(scm); return 1; }
    SERVICE_STATUS st{};
    ControlService(svc, SERVICE_CONTROL_STOP, &st);
    DeleteService(svc);
    printf("uninstalled\n");
    CloseServiceHandle(svc); CloseServiceHandle(scm);
    return 0;
}

int main(int argc, char* argv[])
{
    // /install, /uninstall, or SCM-launched service mode; otherwise console.
    if (argc > 1 && (_stricmp(argv[1], "/install") == 0 || _stricmp(argv[1], "-install") == 0)) return ServiceInstall();
    if (argc > 1 && (_stricmp(argv[1], "/uninstall") == 0 || _stricmp(argv[1], "-uninstall") == 0)) return ServiceUninstall();
    if (argc == 0 || (argc == 1 && GetModuleFileNameW(nullptr, nullptr, 0) > 0))
    {
        // detect SCM launch: no console parent -> service mode
        if (GetConsoleWindow() == nullptr)
        {
            SERVICE_TABLE_ENTRYW table[] = { { const_cast<LPWSTR>(L"ChannelChattingServer"), &ServiceMain }, { nullptr, nullptr } };
            if (StartServiceCtrlDispatcherW(table)) return 0;
        }
    }
    // The original is normally run as a Windows service; for the
    // reconstruction, console mode runs the same boot path directly.
    SetConsoleCtrlHandler(ConsoleCtrlHandler, TRUE);
    printf("ChannelChattingServer (reconstructed)\n");
    fflush(stdout);

    // Config-gated auxiliary subsystems. ChatServer::Initialize() performs the
    // authoritative configuration load; loading here as well makes the flags
    // available before the boot path and is idempotent. Boot log strings stay
    // in ChatServer::Initialize (REPORT_chatlogic.md §13).
    auto& cfg = ChannelChattingServerConfigParser::GetInstance();
    const bool cfgLoaded = cfg.Load("ChannelChattingServer.xml");
    if (cfgLoaded)
    {
        UNIT_TEST_CONFIG ut{};
        if (cfg.GetUnitTestConfig(ut) && ut.enable)
            return UnitTest_Run();

        MINIDUMP_CONFIG md{};
        if (cfg.GetMinidumpConfig(md))
        {
            MiniDump::Install(static_cast<MiniDump::DumpLevel>(md.dumpLevel), L".");
            MiniDump::SetCrashCallback(&MonitorReportCrash);
        }

        MAIL_REPORT_CONFIG mail{};
        if (cfg.GetMailReportConfig(mail) && mail.enable && CMailReport::Initialize(mail))
            CMailReport::SendStartupNotice();

        PERFORMANCE_MONITOR_CONFIG perf{};
        if (cfg.GetPerformanceMonitorConfig(perf) && perf.enable)
            PerformanceMonitor::Start(perf);

        // LOG_SERVER_USE / AION_LOG_SERVER / TLog / UIC (all inert when disabled).
        LogClients::Initialize();

        CHAT_SERVER_LIST_CONFIG list{};
        if (cfg.GetChatServerListConfig(list))
            ;   // initialized authoritatively in ChatServer::Initialize (boot log line there)
    }

    int rc = ChatServer::Initialize(argc, argv);
    printf("Initialize returned %d\n", rc);
    fflush(stdout);
    if (rc != 0)
    {
        printf("Failed in loading the configuration file(.xml).\n");
        LogClients::Shutdown();
        PerformanceMonitor::Stop();
        CMailReport::Shutdown();
        ChatServerList_Shutdown();
        SpamReport_Stop();
        return -1;
    }
    printf("ChannelChattingServer Initialize Finished\n");
    printf("MainLoop running - press Ctrl+C to stop\n");
    fflush(stdout);
    ServerFramework::MainLoop(1000);
    ChatServer::Finialize();
    LogClients::Shutdown();
    PerformanceMonitor::Stop();
    CMailReport::Shutdown();
    ChatServerList_Shutdown();
    SpamReport_Stop();
    printf("SVC Shutdown Server\n");
    return 0;
}

static BOOL WINAPI ConsoleCtrlHandler(DWORD type)
{
    if (type == CTRL_C_EVENT || type == CTRL_CLOSE_EVENT || type == CTRL_BREAK_EVENT)
    {
        extern volatile bool g_serviceStop;
        g_serviceStop = true;
        return TRUE;
    }
    return FALSE;
}
