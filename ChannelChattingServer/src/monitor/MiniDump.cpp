// ============================================================================
// monitor/MiniDump.cpp -- implementation of the crash-dump subsystem.
//
// IMPLEMENTATION NOTE (integrator): this file carries
//   #pragma comment(lib, "dbghelp.lib")
// so build.bat needs NO link-line change (build.bat is integrator-owned).
// If the pragma is stripped for a non-MSVC toolchain, add dbghelp.lib to the
// link line manually. WER is loaded dynamically (WerSetFlags via kernel32)
// so no werapi.lib dependency is introduced.
//
// Dump-level -> MINIDUMP_TYPE mapping (open question: the exact flag set used
// by the original at rva 0x63240 was not recovered; the mapping below follows
// the traditional NCSoft LIGHT/MEDIUM/HEAVY convention, see IMPL_monitor.md):
//   LIGHT  = MiniDumpNormal
//   MEDIUM = PrivateReadWriteMemory | ThreadInfo | ProcessThreadData
//   HEAVY  = FullMemory | FullMemoryInfo | ThreadInfo | HandleData |
//            UnloadedModules | TokenInformation
// ============================================================================
#include "MiniDump.h"
#include <dbghelp.h>
#include <cstdio>
#include <cwchar>
#include <cstring>

#pragma comment(lib, "dbghelp.lib")

namespace
{
    MiniDump::CrashCallback g_crashCallback = nullptr;
    MiniDump::DumpLevel     g_level = MiniDump::LIGHT;
    wchar_t                 g_path[MAX_PATH] = { 0 };
    volatile LONG           g_installed = 0;
    volatile LONG           g_inFilter = 0;   // guard against recursive dumps

    MINIDUMP_TYPE FlagsFor(MiniDump::DumpLevel level)
    {
        switch (level)
        {
        case MiniDump::MEDIUM:
            return (MINIDUMP_TYPE)(MiniDumpWithPrivateReadWriteMemory |
                                   MiniDumpWithThreadInfo |
                                   MiniDumpWithProcessThreadData);
        case MiniDump::HEAVY:
            return (MINIDUMP_TYPE)(MiniDumpWithFullMemory |
                                   MiniDumpWithFullMemoryInfo |
                                   MiniDumpWithThreadInfo |
                                   MiniDumpWithHandleData |
                                   MiniDumpWithUnloadedModules |
                                   MiniDumpWithTokenInformation);
        case MiniDump::LIGHT:
        default:
            return MiniDumpNormal;
        }
    }

    void MakeFileName(wchar_t* out, size_t cap, MiniDump::DumpLevel level)
    {
        SYSTEMTIME t;
        GetLocalTime(&t);
        swprintf_s(out, cap, L"%s%sChannelChattingServer_%s_%04d%02d%02d_%02d%02d%02d.dmp",
                   g_path[0] ? g_path : L"",
                   g_path[0] && g_path[wcslen(g_path) - 1] != L'\\' ? L"\\" : L"",
                   MiniDump::LevelName(level),
                   t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    }

    LONG WINAPI UnhandledFilter(EXCEPTION_POINTERS* ep)
    {
        if (InterlockedExchange(&g_inFilter, 1) == 0)
        {
            MiniDump::WriteDump(ep);
            if (g_crashCallback) g_crashCallback(ep);
            InterlockedExchange(&g_inFilter, 0);
        }
        // The original terminates the process after reporting the crash.
        return EXCEPTION_EXECUTE_HANDLER;
    }
}

bool MiniDump::Install(DumpLevel level, const wchar_t* path)
{
    g_level = level;
    if (path && *path)
        wcsncpy_s(g_path, path, _TRUNCATE);
    else
        g_path[0] = 0;

    // WER: suppress the blocking UI for the heavier dump levels. Dynamically
    // resolved so the module works on systems without werapi.lib.
    if (level != LIGHT)
    {
        typedef BOOL(WINAPI * PFN_WER_SET_FLAGS)(DWORD);
        PFN_WER_SET_FLAGS pfn = (PFN_WER_SET_FLAGS)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "WerSetFlags");
        if (pfn) pfn(0x00000001 /* WER_FAULT_REPORTING_NO_UI */);
    }

    SetUnhandledExceptionFilter(UnhandledFilter);
    InterlockedExchange(&g_installed, 1);
    return true;
}

bool MiniDump::Installed()
{
    return InterlockedCompareExchange(&g_installed, 0, 0) != 0;
}

bool MiniDump::WriteDump(EXCEPTION_POINTERS* ep)
{
    wchar_t file[MAX_PATH] = { 0 };
    MakeFileName(file, MAX_PATH, g_level);

    HANDLE h = CreateFileW(file, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;

    MINIDUMP_EXCEPTION_INFORMATION info{};
    if (ep)
    {
        info.ThreadId = GetCurrentThreadId();
        info.ExceptionPointers = ep;
        info.ClientPointers = FALSE;
    }
    BOOL ok = MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), h,
                                FlagsFor(g_level), ep ? &info : nullptr, nullptr, nullptr);
    CloseHandle(h);
    if (!ok) DeleteFileW(file);
    return ok != FALSE;
}

void MiniDump::SetCrashCallback(CrashCallback cb)
{
    g_crashCallback = cb;
}

MiniDump::DumpLevel MiniDump::GetLevel()
{
    return g_level;
}

const wchar_t* MiniDump::LevelName(DumpLevel level)
{
    switch (level)
    {
    case MEDIUM: return L"MEDIUM";
    case HEAVY:  return L"HEAVY";
    case LIGHT:
    default:     return L"LIGHT";
    }
}
