// ============================================================================
// monitor/PerformanceMonitor.h -- PERFORMANCE_MONITOR subsystem.
// Config: <PERFORMANCE_MONITOR ENABLE SAMPLING_RATE LOG_FILE_PERIOD>
//         with one <COUNTER>name</COUNTER> child per PDH counter
//         (REPORT_interserver.md §11.1; shipped XML contains 11 counters).
// Samples every SAMPLING_RATE seconds, writes a CSV sample file every
// LOG_FILE_PERIOD minutes. Completely inert when ENABLE=false.
// ============================================================================
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include "../util/Config.h"

class PerformanceMonitor
{
public:
    static bool Start(const PERFORMANCE_MONITOR_CONFIG& cfg);
    static void Stop();
    static bool Running();
};
