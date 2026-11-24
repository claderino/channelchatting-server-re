// ============================================================================
// Papering.cpp — verbatim token-bucket algorithm from REPORT_chatlogic.md §7.1
// (verified against disasm:L237092 / L237287).  Times are milliseconds and
// the clock is GetTickCount(); the XML seconds are multiplied by 1000 when the
// rule is loaded (disasm:L237611ff, `imul ...,3E8h`).
// ============================================================================
#include "Papering.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

PaperingRuleConfig& PaperingRules()
{
    static PaperingRuleConfig s;
    return s;
}

void SetChannelPaperingRule(uint32_t blockingTimeMs, int32_t max, uint32_t termMs)
{
    PaperingRuleConfig& c = PaperingRules();
    c.channelBlockingTime = blockingTimeMs;
    c.channelPaperingMax  = max;
    c.channelPaperingTerm = termMs;
}

void SetUserPaperingRule(bool enable, uint32_t blockingTimeMs, int32_t max, uint32_t termMs)
{
    PaperingRuleConfig& c = PaperingRules();
    c.userPaperEnable  = enable;
    c.userBlockingTime = blockingTimeMs;
    c.userPaperingMax  = max;
    c.userPaperingTerm = termMs;
}

uint32_t PaperingNow()
{
    return (uint32_t)::GetTickCount();
}

bool CheckChannelPapering(ChannelMember* member, Session* session,
                          uint32_t now, bool& outNewBlock)
{
    outNewBlock = false;
    if (!member) return false;
    const PaperingRuleConfig& cfg = PaperingRules();

    // A) channel-level block window
    if (member->blockedTime != 0 &&
        (uint32_t)(now - member->blockedTime) < cfg.channelBlockingTime)
        return true;

    // B) user-level block window (if the user rule is enabled)
    if (cfg.userPaperEnable && session && session->blockedTime != 0 &&
        (uint32_t)(now - session->blockedTime) < cfg.userBlockingTime)
        return true;

    // C) token bucket update
    const uint32_t elapsed = now - member->lastChatTime;
    member->lastChatTime = now;
    const int32_t  max    = cfg.channelPaperingMax > 0 ? cfg.channelPaperingMax : 1;
    const uint32_t perUnit = cfg.channelPaperingTerm / (uint32_t)max;

    if (perUnit > elapsed)
    {
        --member->availableCount;
    }
    else if (cfg.channelPaperingTerm <= elapsed)
    {
        member->availableCount = (uint8_t)max;
    }
    else
    {
        for (int32_t i = 1; i < max; ++i)
        {
            if (perUnit * (uint32_t)i > elapsed) break;
            if ((int32_t)member->availableCount >= max) break;
            ++member->availableCount;
        }
    }

    // D) exhausted -> start the blocking window; caller kicks with 0x2C8
    if (member->availableCount == 0)
    {
        outNewBlock = true;
        member->blockedTime = now;
        return true;
    }
    return false;
}

bool CheckUserPapering(Session* session, uint32_t now, bool& outNewBlock)
{
    outNewBlock = false;
    if (!session) return false;
    const PaperingRuleConfig& cfg = PaperingRules();

    if (session->blockedTime != 0 &&
        (uint32_t)(now - session->blockedTime) < cfg.userBlockingTime)
        return true;

    const uint32_t elapsed = now - session->lastChatTime;
    session->lastChatTime = now;
    const int32_t  max    = cfg.userPaperingMax > 0 ? cfg.userPaperingMax : 1;
    const uint32_t perUnit = cfg.userPaperingTerm / (uint32_t)max;

    if (perUnit > elapsed)
    {
        --session->availableCount;
    }
    else if (cfg.userPaperingTerm <= elapsed)
    {
        session->availableCount = (uint8_t)max;
    }
    else
    {
        for (int32_t i = 1; i < max; ++i)
        {
            if (perUnit * (uint32_t)i > elapsed) break;
            if ((int32_t)session->availableCount >= max) break;
            ++session->availableCount;
        }
    }

    if (session->availableCount == 0)
    {
        outNewBlock = true;
        session->blockedTime = now;
        return true;
    }
    return false;
}

bool CheckSpecialChar(const wchar_t* s)
{
    if (!s) return false;
    static const wchar_t specials[] = L"!@#$%^&()";
    for (; *s; ++s)
        if (wcschr(specials, *s)) return true;
    return false;
}
