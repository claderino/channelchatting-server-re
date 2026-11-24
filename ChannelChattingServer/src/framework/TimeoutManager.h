// ============================================================================
// framework/TimeoutManager.h — FIFO timeout list + sweep thread.
// Original layouts: Timeout (0x28) L11961, TimeoutManager (0x40) L10356,
// TimeoutManagerHandler (0x8) L10021.  Semantics: REPORT_framework.md §4.7.
//
// A Timeout is the first 0x28 bytes of a Session (vptr slot + manager/stamp/
// prev/next); Convert<T>() recovers the owning object.  CheckTimeout walks
// front->back, breaks at the first fresh entry, and calls TimeoutHandler
// while holding the list lock (rva 0x56870, L87667).
// ============================================================================
#pragma once
#include "FrameworkCommon.h"

class TimeoutManager;
class TimeoutManagerHandler;

class Timeout
{
public:
    Timeout();
    void*          vptrReserved_;    // +0x00 (first 0x28 bytes of Session)
    TimeoutManager* timeoutManager_; // +0x08
    unsigned long   timeoutTimeStamp_;// +0x10
    unsigned char   _pad[4];         // +0x14
    Timeout*        prevTimeout_;    // +0x18
    Timeout*        nextTimeout_;    // +0x20

    template <class T> T* Convert() { return reinterpret_cast<T*>(this); }
    template <class T> const T* Convert() const { return reinterpret_cast<const T*>(this); }
};
static_assert(sizeof(Timeout) == 0x28, "Timeout layout must match the PDB");

class TimeoutManagerHandler
{
public:
    virtual ~TimeoutManagerHandler() {}
    virtual void TimeoutHandler(TimeoutManager* manager, Timeout* timeout) = 0;
};

class TimeoutManager
{
public:
    static TimeoutManager* Create(TimeoutManagerHandler* handler); // rva 0x565E0
    void Destroy();                                                // rva 0x56650

    int  AttachTimeout(Timeout* t);                                // rva 0x56680
    int  DetachTimeout(Timeout* t);                                // rva 0x56710
    int  UpdateTimeout(Timeout* t);                                // rva 0x567A0
    void CheckTimeout(unsigned long period, unsigned long maxCount = 0); // rva 0x56870

    // Optional timer thread (the original sweeps from the MainLoop's KeepAlive;
    // this thread simply calls CheckTimeout at a fixed cadence).
    bool StartThread(unsigned long sweepPeriodMs, unsigned long timeoutPeriodMs,
                     unsigned long maxCount = 0);
    void StopThread();

    TimeoutManagerHandler* handler_;     // +0x00
    CRITICAL_SECTION       lock_;        // +0x08 (0x28 -> +0x30)
    Timeout*               frontTimeout_;// +0x30
    Timeout*               backTimeout_; // +0x38

    void SweepLoop();

private:
    TimeoutManager(TimeoutManagerHandler* h)
        : handler_(h), frontTimeout_(nullptr), backTimeout_(nullptr),
          m_stop(false), m_thread(nullptr), m_sweepPeriodMs(1000),
          m_timeoutPeriodMs(0), m_maxCount(0) {}
    ~TimeoutManager() {}

    void PushBackTimeout(Timeout* t);
    void EraseTimeout(Timeout* t);

    // Timer-thread state is appended AFTER the 0x40-byte PDB-compatible prefix.
    volatile bool m_stop;
    HANDLE        m_thread;
    unsigned long m_sweepPeriodMs;
    unsigned long m_timeoutPeriodMs;
    unsigned long m_maxCount;
};
