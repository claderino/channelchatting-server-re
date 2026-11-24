// ============================================================================
// monitor/PerformanceMonitor.cpp -- PDH sampler.
// Link: #pragma comment(lib, "pdh.lib") below (build.bat is integrator-owned).
// ============================================================================
#include "PerformanceMonitor.h"
#include <pdh.h>
#include <cstdio>
#include <cwchar>
#include <vector>
#include <string>
#include "../util/Log.h"

#pragma comment(lib, "pdh.lib")

namespace
{
    HANDLE                       g_stopEvent = nullptr;
    HANDLE                       g_thread = nullptr;
    PDH_HQUERY                   g_query = nullptr;
    std::vector<PDH_HCOUNTER>    g_counters;
    std::vector<std::wstring>    g_names;
    volatile LONG                g_running = 0;

    bool AddCounter(const wchar_t* name)
    {
        PDH_HCOUNTER h = nullptr;
        PDH_STATUS st = PdhAddCounterW(g_query, name, 0, &h);
        if (st != ERROR_SUCCESS || !h)
        {
            // Localised system but English counter name in the XML: try the
            // locale-independent API when the SDK/OS provides it.
            typedef PDH_STATUS(WINAPI * PFN_ADD_ENGLISH)(PDH_HQUERY, LPCWSTR, DWORD_PTR, PDH_HCOUNTER*);
            PFN_ADD_ENGLISH pfn = (PFN_ADD_ENGLISH)GetProcAddress(GetModuleHandleW(L"pdh.dll"), "PdhAddEnglishCounterW");
            if (pfn)
            {
                st = pfn(g_query, name, 0, &h);
                if (st != ERROR_SUCCESS || !h) return false;
            }
            else return false;
        }
        g_counters.push_back(h);
        g_names.push_back(name);
        return true;
    }

    void WriteSample(const std::wstring& directory)
    {
        SYSTEMTIME t;
        GetLocalTime(&t);
        wchar_t file[MAX_PATH] = { 0 };
        swprintf_s(file, MAX_PATH, L"%s%sChannelChattingServer_Perf_%04d%02d%02d_%02d%02d.log",
                   directory.empty() ? L"" : directory.c_str(),
                   directory.empty() || directory.back() == L'\\' ? L"" : L"\\",
                   t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute);
        FILE* f = _wfopen(file, L"a,ccs=UTF-8");
        if (!f) { LogErrorA("Failed to open the performance monitor log file."); return; }
        fwprintf(f, L"---- %04d/%02d/%02d %02d:%02d:%02d ----\n",
                 t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
        for (size_t i = 0; i < g_counters.size(); ++i)
        {
            PDH_FMT_COUNTERVALUE value{};
            if (PdhGetFormattedCounterValue(g_counters[i], PDH_FMT_DOUBLE, nullptr, &value) == ERROR_SUCCESS &&
                value.CStatus == ERROR_SUCCESS /* PDH_CSTATUS_VALID_DATA == 0 */)
                fwprintf(f, L"%s,%f\n", g_names[i].c_str(), value.doubleValue);
            else
                fwprintf(f, L"%s,NA\n", g_names[i].c_str());
        }
        fclose(f);
    }

    struct WorkerParams
    {
        std::wstring directory;
        DWORD sampleMs;
        DWORD periodMinutes;
    };

    DWORD WINAPI Worker(LPVOID param)
    {
        WorkerParams* p = (WorkerParams*)param;
        DWORD elapsedMs = 0;
        for (;;)
        {
            if (WaitForSingleObject(g_stopEvent, p->sampleMs) == WAIT_OBJECT_0) break;
            if (PdhCollectQueryData(g_query) != ERROR_SUCCESS) continue;
            elapsedMs += p->sampleMs;
            if (p->periodMinutes == 0 || elapsedMs >= p->periodMinutes * 60u * 1000u)
            {
                WriteSample(p->directory);
                elapsedMs = 0;
            }
        }
        delete p;
        return 0;
    }
}

bool PerformanceMonitor::Start(const PERFORMANCE_MONITOR_CONFIG& cfg)
{
    if (!cfg.enable || cfg.counters.empty()) return false;
    Stop();

    if (PdhOpenQueryW(nullptr, 0, &g_query) != ERROR_SUCCESS)
    {
        LogErrorA("Failed to attach the performance monitor.");
        return false;
    }
    for (const auto& name : cfg.counters)
        if (!AddCounter(name.c_str()))
            LogErrorA("Failed to attach the performance monitor counter.");

    g_stopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!g_stopEvent) { PdhCloseQuery(g_query); g_query = nullptr; return false; }
    WorkerParams* p = new WorkerParams;
    p->directory = cfg.logFileDirectory[0] ? cfg.logFileDirectory : L"./log";
    if (CreateDirectoryW(p->directory.c_str(), nullptr) == FALSE && GetLastError() != ERROR_ALREADY_EXISTS)
    {
        // Keep the configured path even if it cannot be created; WriteSample
        // will report the failure, as the original does.
    }
    p->sampleMs = cfg.samplingRate > 0 ? (DWORD)cfg.samplingRate * 1000u : 15000u;
    p->periodMinutes = cfg.logFilePeriod > 0 ? (DWORD)cfg.logFilePeriod : 0;
    g_thread = CreateThread(nullptr, 0, Worker, p, 0, nullptr);
    if (!g_thread)
    {
        delete p; CloseHandle(g_stopEvent); g_stopEvent = nullptr;
        PdhCloseQuery(g_query); g_query = nullptr;
        return false;
    }
    InterlockedExchange(&g_running, 1);
    LogNoticeA("PerformanceMonitor [ENABLED]");
    return true;
}

void PerformanceMonitor::Stop()
{
    if (InterlockedCompareExchange(&g_running, 0, 0) == 0) return;
    if (g_stopEvent) SetEvent(g_stopEvent);
    if (g_thread) { WaitForSingleObject(g_thread, INFINITE); CloseHandle(g_thread); g_thread = nullptr; }
    if (g_stopEvent) { CloseHandle(g_stopEvent); g_stopEvent = nullptr; }
    if (g_query) { PdhCloseQuery(g_query); g_query = nullptr; }
    g_counters.clear();
    g_names.clear();
}

bool PerformanceMonitor::Running()
{
    return InterlockedCompareExchange(&g_running, 0, 0) != 0;
}
