// ============================================================================
// monitor/MiniDump.h -- cMiniDump equivalent (REPORT_interserver.md §12.2,
// REPORT_chatlogic.md §1 step 5, REPORT_framework.md §2 step 4).
//
// Original symbols:
//   cMiniDump::Install(DumpLevel, bool, const wchar_t*, WndProcHook) rva 0x63170
//   cMiniDump::WriteDump(EXCEPTION_POINTERS*)                       rva 0x63240
// DUMP_LEVEL_LIGHT=0 / MEDIUM=1 / HEAVY=2 (REPORT_interserver.md §11.1).
// ============================================================================
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <cstdint>

class MiniDump
{
public:
    // Numeric values intentionally match DUMP_LEVEL_* in util/Config.h.
    enum DumpLevel { LIGHT = 0, MEDIUM = 1, HEAVY = 2 };

    using CrashCallback = void (*)(EXCEPTION_POINTERS* ep);

    // Installs the process-wide unhandled-exception filter. Idempotent: a
    // second call replaces the previous filter. `path` is the output folder
    // (nullptr / L"" means the current directory). Returns false only when the
    // filter could not be installed.
    static bool Install(DumpLevel level, const wchar_t* path);
    static bool Installed();

    // Writes a dump synchronously from inside the exception filter. Safe to
    // call directly as well. Returns true when a dump file was created.
    static bool WriteDump(EXCEPTION_POINTERS* ep);

    // Optional hook (used by main.cpp to send the crash mail via MailReport).
    static void SetCrashCallback(CrashCallback cb);

    static DumpLevel GetLevel();
    static const wchar_t* LevelName(DumpLevel level);
};
