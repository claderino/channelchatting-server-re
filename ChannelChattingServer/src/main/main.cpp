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

static BOOL WINAPI ConsoleCtrlHandler(DWORD type);

int main(int argc, char* argv[])
{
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
