// ============================================================================
// framework/TimeoutManager.cpp — REPORT_framework.md §4.7,
// rvas 0x565E0 / 0x56650 / 0x56680 / 0x56710 / 0x567A0 / 0x56870.
// ============================================================================
#include "TimeoutManager.h"

Timeout::Timeout()
    : vptrReserved_(nullptr), timeoutManager_(nullptr),
      timeoutTimeStamp_(GetTickCount()), prevTimeout_(nullptr), nextTimeout_(nullptr)
{
    memset(_pad, 0, sizeof(_pad));
}

TimeoutManager* TimeoutManager::Create(TimeoutManagerHandler* handler)
{
    if (!handler) return nullptr;
    TimeoutManager* m = new (std::nothrow) TimeoutManager(handler);
    if (!m) return nullptr;
    InitializeCriticalSection(&m->lock_);
    return m;
}

void TimeoutManager::Destroy()
{
    // Stop the sweep thread before tearing the list down.
    StopThread();
    DeleteCriticalSection(&lock_);
    delete this;
}

void TimeoutManager::PushBackTimeout(Timeout* t)
{
    t->prevTimeout_ = backTimeout_;
    t->nextTimeout_ = nullptr;
    if (backTimeout_) backTimeout_->nextTimeout_ = t;
    else frontTimeout_ = t;
    backTimeout_ = t;
}

void TimeoutManager::EraseTimeout(Timeout* t)
{
    if (t->prevTimeout_) t->prevTimeout_->nextTimeout_ = t->nextTimeout_;
    else frontTimeout_ = t->nextTimeout_;
    if (t->nextTimeout_) t->nextTimeout_->prevTimeout_ = t->prevTimeout_;
    else backTimeout_ = t->prevTimeout_;
    t->prevTimeout_ = t->nextTimeout_ = nullptr;
}

int TimeoutManager::AttachTimeout(Timeout* t)
{
    // rva 0x56680: reject NULL or already attached; stamp = GetTickCount().
    if (!t || t->timeoutManager_) return -1;
    EnterCriticalSection(&lock_);
    t->timeoutManager_ = this;
    t->timeoutTimeStamp_ = GetTickCount();
    t->nextTimeout_ = nullptr;
    PushBackTimeout(t);
    LeaveCriticalSection(&lock_);
    return 0;
}

int TimeoutManager::DetachTimeout(Timeout* t)
{
    // rva 0x56710.
    if (!t || t->timeoutManager_ != this) return -1;
    EnterCriticalSection(&lock_);
    EraseTimeout(t);
    t->timeoutManager_ = nullptr;
    LeaveCriticalSection(&lock_);
    return 0;
}

int TimeoutManager::UpdateTimeout(Timeout* t)
{
    // rva 0x567A0: touch -> move to the tail of the FIFO.
    if (!t || t->timeoutManager_ != this) return -1;
    EnterCriticalSection(&lock_);
    EraseTimeout(t);
    t->timeoutTimeStamp_ = GetTickCount();
    PushBackTimeout(t);
    LeaveCriticalSection(&lock_);
    return 0;
}

void TimeoutManager::CheckTimeout(unsigned long period, unsigned long maxCount)
{
    // rva 0x56870 (L87667).  The handler runs UNDER the lock; it detaches the
    // timeout first so re-entrant Detach is safe.
    EnterCriticalSection(&lock_);
    Timeout* t = frontTimeout_;
    while (t)
    {
        Timeout* next = t->nextTimeout_;
        if ((DWORD)(GetTickCount() - t->timeoutTimeStamp_) <= period) break;
        if (handler_) handler_->TimeoutHandler(this, t);
        if (maxCount != 0 && --maxCount == 0) break;
        t = next;
    }
    LeaveCriticalSection(&lock_);
}

bool TimeoutManager::StartThread(unsigned long sweepPeriodMs, unsigned long timeoutPeriodMs,
                                 unsigned long maxCount)
{
    if (m_thread) return true;
    m_stop = false;
    m_sweepPeriodMs = sweepPeriodMs ? sweepPeriodMs : 1000;
    m_timeoutPeriodMs = timeoutPeriodMs;
    m_maxCount = maxCount;
    m_thread = (HANDLE)_beginthreadex(nullptr, 0, [](void* arg) -> unsigned {
        TimeoutManager* self = static_cast<TimeoutManager*>(arg);
        self->SweepLoop();
        return 0;
    }, this, 0, nullptr);
    return m_thread != nullptr;
}

void TimeoutManager::StopThread()
{
    if (!m_thread) return;
    m_stop = true;
    WaitForSingleObject(m_thread, INFINITE);
    CloseHandle(m_thread);
    m_thread = nullptr;
}

void TimeoutManager::SweepLoop()
{
    while (!m_stop)
    {
        Sleep(m_sweepPeriodMs);
        if (m_stop) break;
        CheckTimeout(m_timeoutPeriodMs, m_maxCount);
    }
}
