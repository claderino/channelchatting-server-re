// ============================================================================
// util/Log.h — the original uses its LOG_LIB (tlog): levels
// NONE<EMERGENCY<ALERT<CRITICAL<ERROR<STARTUP<WARNING<NOTICE<INFO<DEBUG<TRACE,
// file log into ./log with a per-period rolling file
// (ChannelChattingServer_YYYYMMDDhhmm_PID.log), format:
//   [<Level padded to 9>]  YYYY/MM/DD HH:MM:SS (tid) : <message>
// See REPORT_chatlogic.md §13 for the observed startup/runtime lines.
// ============================================================================
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdarg>
#include <cwchar>
#include "Config.h"

void LogInit(const LOG_CONFIG& cfg);
void LogShutdown();
bool LogIsLoggable(int level);
void LogWriteW(int level, const wchar_t* fmt, ...);

#define LogError(...)  LogWriteW(LOG_LEVEL_ERROR,    L"" __VA_ARGS__)
#define LogWarning(...) LogWriteW(LOG_LEVEL_WARNING, L"" __VA_ARGS__)
#define LogNotice(...) LogWriteW(LOG_LEVEL_NOTICE,  L"" __VA_ARGS__)
#define LogInfo(...)   LogWriteW(LOG_LEVEL_INFO,    L"" __VA_ARGS__)
#define LogDebug(...)  LogWriteW(LOG_LEVEL_DEBUG,   L"" __VA_ARGS__)
#define LogTrace(...)  LogWriteW(LOG_LEVEL_TRACE,   L"" __VA_ARGS__)

// narrow-string convenience macros (format given as char*, converted to wide)
#define LogInfoA(...)   LogWriteA(LOG_LEVEL_INFO,    __VA_ARGS__)
#define LogNoticeA(...) LogWriteA(LOG_LEVEL_NOTICE,  __VA_ARGS__)
#define LogErrorA(...)  LogWriteA(LOG_LEVEL_ERROR,   __VA_ARGS__)
void LogWriteA(int level, const char* fmt, ...);
