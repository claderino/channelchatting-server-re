// ============================================================================
// monitor/SpamReport.h/.cpp — UserSpamClient / spam reporting (REPORT_chatlogic.md §10).
// Player-reported spam (C2S_SPAMMER_REGIST 0x4034) and every chat message (when
// USER_SPAM_REPORTING is enabled) are queued as tickets and shipped to the spam
// report server (USER_SPAM_REPORTING IP:PORT) over TCP.  Inert when disabled.
// ============================================================================
#pragma once
#include <cstdint>
#include "../util/Config.h"

// Start the spam report client from config (no-op when disabled or unreachable).
void SpamReport_Start(const USER_SPAM_REPORTING_CONFIG& cfg);
void SpamReport_Stop();

// Queue a player-reported spam ticket (reporter, spammer name, reason, message).
void SpamReport_Queue(const wchar_t* reporterChatName, uint64_t reporterUserId,
                      const wchar_t* spammerChatName, const wchar_t* reason,
                      const wchar_t* message);
// Queue a chat message for spam logging (called from the chat tail when enabled).
void SpamReport_QueueChat(uint64_t userId, const wchar_t* chatName, const wchar_t* text);

bool SpamReport_IsEnabled();
