// ============================================================================
// monitor/LogClients.h -- outbound log transports (REPORT_interserver.md §10,
// §8.2; boot wiring §1/§7 of REPORT_chatlogic.md / REPORT_framework.md).
//
//   * LogClient      legacy NCSOFT log agent/server, [u16 len][body] frames
//   * AionLogClient  typed binary logger,          [u16 len][body] frames
//   * TLogClient     Tencent TLOG wrapper (plain log strings)
//   * UicClient      Tencent TSS SDK bridge; minimal TCP handshake stand-in
//
// All four are inert unless their XML ENABLE flags are true. Names are kept
// distinct from auxclients/AuxClients.h (which the integrator owns) to avoid symbols.
// ============================================================================
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <cstdint>
#include <cstdarg>
#include <windows.h>
#include "../util/Config.h"

class LogClients
{
public:
    // Reads all log-related config from the already-loaded ConfigParser and
    // starts every enabled transport. Safe to call repeatedly.
    static bool Initialize();
    static bool Initialize(const LOG_SERVER_USE_CONFIG& useLogServer,
                           const std::vector<AION_LOG_SERVER_CONFIG>& aionServers,
                           const TENCENT_EXTENTION_CONFIG& tencent);
    static void Shutdown();

    // State queries (for boot log strings).
    static bool LegacyEnabled();
    static bool AionEnabled();
    static bool TLogEnabled();
    static bool UicEnabled();

    // Enqueue a line. No-op when the matching transport is disabled.
    static void WriteLogLine(const char* line);
    static void WriteAionLog(const char* line);
    static void WriteTLog(const wchar_t* fmt, ...);

    // Sends the minimal UIC handshake on the configured TLOG endpoint.
    // Returns false (no-op) when <TENCENT_EXTENTION ENABLE> is false.
    static bool UicHandshake();
};
