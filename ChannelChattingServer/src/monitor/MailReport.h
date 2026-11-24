// ============================================================================
// monitor/MailReport.h -- CMailReport equivalent (REPORT_interserver.md §12.1).
// Raw synchronous SMTP client used by the original exception handler:
//   Initialize(...) rva 0x61370, SendMail 0x61830, PacketHelo 0x61A80,
//   PacketMailFrom 0x61B20, PacketRcptTo 0x61C10, PacketData 0x61D00,
//   PacketQuit 0x627C0, SendPacket 0x62880, ExceptionReportCallback 0x611E0.
// Config keys: <MAIL_REPORT ENABLE MAIL_SERVER_ADDR MAIL_SERVER_PORT
//               MAIL_SENDER MAIL_RECEIVER> (§11.1).
// ============================================================================
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <cstdint>
#include <windows.h>
#include "../util/Config.h"

class CMailReport
{
public:
    // Both overloads are inert when not enabled / when arguments are empty.
    static bool Initialize(const MAIL_REPORT_CONFIG& cfg);
    static bool Initialize(const char* serverAddr, uint16_t port,
                           const char* sender, const char* receiver);
    static bool Enabled();

    // Minimal SMTP transaction: HELO, MAIL FROM, RCPT TO, DATA, QUIT.
    static bool SendMail(const char* subject, const char* body);

    // Original start-up notice / crash paths.
    static bool SendStartupNotice();
    static void ReportCrash(EXCEPTION_POINTERS* ep);

    static void Shutdown();
};

// Callback suitable for MiniDump::SetCrashCallback().
void MonitorReportCrash(EXCEPTION_POINTERS* ep);
