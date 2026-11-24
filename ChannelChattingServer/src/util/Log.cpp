// ============================================================================
// util/Log.cpp — file + console logging matching the original's line format.
// ============================================================================
#include "Log.h"
#include <windows.h>
#include <ctime>
#include <mutex>

static FILE* g_logFile = nullptr;
static int g_level = LOG_LEVEL_DEBUG;
static std::mutex g_logMutex;
static const wchar_t* kLevelNames[] = {
    L"NONE", L"EMERGENCY", L"ALERT", L"CRITICAL", L"ERROR", L"STARTUP",
    L"WARNING", L"NOTICE", L"INFO", L"DEBUG", L"TRACE"
};

void LogInit(const LOG_CONFIG& cfg)
{
    g_level = cfg.level;
    if (cfg.fileLog)
    {
        CreateDirectoryW(cfg.logFileDirectory[0] ? cfg.logFileDirectory : L"./log", nullptr);
        wchar_t path[600];
        SYSTEMTIME st; GetLocalTime(&st);
        swprintf(path, 600, L"%s\\ChannelChattingServer_%04d%02d%02d%02d%02d%02d_%06lu.log",
                 cfg.logFileDirectory[0] ? cfg.logFileDirectory : L"./log",
                 st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond,
                 (unsigned long)GetCurrentProcessId());
        g_logFile = fopen("log\\ChannelChattingServer.log", "a");    }
    LogNotice("Log started[Dir:%s, Level:%s].",
              cfg.logFileDirectory[0] ? cfg.logFileDirectory : L"./log",
              kLevelNames[cfg.level <= LOG_LEVEL_TRACE ? cfg.level : 0]);
}

void LogShutdown() { if (g_logFile) fclose(g_logFile); g_logFile = nullptr; }
bool LogIsLoggable(int level) { return level <= g_level && level > 0; }

void LogWriteW(int level, const wchar_t* fmt, ...)
{
    if (!LogIsLoggable(level)) return;
    wchar_t msg[2048];
    va_list ap; va_start(ap, fmt);
    vswprintf(msg, 2048, fmt, ap);
    va_end(ap);

    SYSTEMTIME st; GetLocalTime(&st);
    wchar_t line[2300];
    int n = swprintf(line, 2300, L"[%-9s]  %04d/%02d/%02d %02d:%02d:%02d (%lx) : %s\n",
                     kLevelNames[level <= LOG_LEVEL_TRACE ? level : 0],
                     st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond,
                     (unsigned long)GetCurrentThreadId(), msg);
    // store as UTF-8 so the log matches the original's readable text files
    char utf8[8192];
    int nb = WideCharToMultiByte(CP_UTF8, 0, line, n, utf8, sizeof(utf8), nullptr, nullptr);
    std::lock_guard<std::mutex> lk(g_logMutex);
    if (g_logFile) { fwrite(utf8, 1, (size_t)nb, g_logFile); fflush(g_logFile); }
    if (g_level >= LOG_LEVEL_DEBUG) { fwprintf(stderr, L"%s", line); }
}

void LogWriteA(int level, const char* fmt, ...)
{
    if (!LogIsLoggable(level)) return;
    char msgA[2048];
    va_list ap; va_start(ap, fmt);
    vsnprintf(msgA, sizeof(msgA), fmt, ap);
    va_end(ap);
    wchar_t msg[2048];
    MultiByteToWideChar(CP_UTF8, 0, msgA, -1, msg, 2048);
    LogWriteW(level, L"%s", msg);
}