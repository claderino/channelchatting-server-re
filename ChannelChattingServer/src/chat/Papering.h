// ============================================================================
// Papering.h — anti-spam token-bucket checks, REPORT_chatlogic.md §7.1
// (rvas: CheckChannelPapering 0x0D2850, CheckUserPapering 0x0D2AB0,
// CheckSpecialChar 0x0D27A0, GetPaperingRule 0x0D2E10).
//
// All time values are already in MILLISECONDS (the XML's seconds are multiplied
// by 1000 when the rule is loaded).  `now` is GetTickCount().
// ============================================================================
#pragma once
#include "Domain.h"

struct PaperingRuleConfig
{
    uint32_t channelBlockingTime = 120000; // CHANNEL BLOCKING_TIME  * 1000
    int32_t  channelPaperingMax  = 4;      // CHANNEL PAPERING_MAX
    uint32_t channelPaperingTerm = 4000;   // CHANNEL PAPERING_TERM  * 1000
    bool     userPaperEnable     = false;  // USER_PAPERING_RULE ENABLE
    uint32_t userBlockingTime    = 120000; // USER BLOCKING_TIME     * 1000
    int32_t  userPaperingMax     = 4;      // USER PAPERING_MAX
    uint32_t userPaperingTerm    = 12000;  // USER PAPERING_TERM     * 1000
};

PaperingRuleConfig& PaperingRules();

void SetChannelPaperingRule(uint32_t blockingTimeMs, int32_t max, uint32_t termMs);
void SetUserPaperingRule(bool enable, uint32_t blockingTimeMs, int32_t max, uint32_t termMs);

uint32_t PaperingNow();   // ::GetTickCount()

bool CheckChannelPapering(ChannelMember* member, Session* session,
                          uint32_t now, bool& outNewBlock);
bool CheckUserPapering(Session* session, uint32_t now, bool& outNewBlock);
bool CheckSpecialChar(const wchar_t* s);
