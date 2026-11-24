// ============================================================================
// voice/RelayClientConfig.h - the standalone RelayClient.xml reader.
//
// The original calls RelayClientAgent::LoadConfig(wchar_t* file) (rva 0xC2110),
// which parses a SEPARATE XML file from the main server config.  TinyXML is not
// part of this reconstruction, so the handful of attributes we need are read
// directly.  This file is owned by src/voice; no other subsystem is touched.
//
// File format actually consumed (REPORT_interserver.md §9.1, udts L16838):
//
//   <?xml version="1.0" encoding="..."?>
//   <RELAY_CONFIG>
//     <RELAY_SERVER_INFO
//         TRANSPORT_TYPE="RELAY"          <!-- "RELAY" => 2, anything else => 1 -->
//         RENDEZVOUS_SVR_ADDR="1.2.3.4" RENDEZVOUS_SVR_PORT="1234"
//         RELAY_SVR_ADDR="1.2.3.5"       RELAY_SVR_PORT="1235"
//         ADMIN_SVR_ADDR="1.2.3.6"       ADMIN_SVR_PORT="1236" />
//     ... more RELAY_SERVER_INFO siblings (one per relay agent) ...
//     <RELAY_SERVER CONNECT_TIMEOUT="5" RESPONSE_TIMEOUT="10" />
//   </RELAY_CONFIG>
//
// ADMIN_SVR_* is the TCP endpoint the RA protocol client connects to.
// RENDEZVOUS_* / RELAY_* are echoed back to the game client in the
// S2C_START_VOICECHAT_RESULT packet (REPORT_voice.md §7).
// CONNECT_TIMEOUT / RESPONSE_TIMEOUT are in SECONDS (multiplied by 1000 by
// the original); the shipped BSS defaults are 0 (REPORT_voice.md §5).
// ============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

// RelayClientConfig (udts L16838, 0x4C bytes in the original).
struct RelayClientConfig
{
    char  rendezvousServerAddr[17]{}; // +0x00
    int   rendezvousServerPort = 0;   // +0x14
    char  relayServerAddr[17]{};      // +0x18
    int   relayServerPort = 0;        // +0x2C
    char  adminServerAddr[17]{};      // +0x30
    int   adminServerPort = 0;        // +0x44
    int   transportType = 0;          // +0x48 (1 P2P, 2 RELAY)
};

struct RelayClientGlobalConfig
{
    int connectTimeout = 0;   // seconds, <RELAY_SERVER CONNECT_TIMEOUT>
    int responseTimeout = 0;  // seconds, <RELAY_SERVER RESPONSE_TIMEOUT>
};

// Parse one file.  Returns false if the file cannot be read or contains no
// <RELAY_SERVER_INFO> element.  Existing contents of `out` are preserved.
bool LoadRelayClientConfig(const char* path,
                           std::vector<RelayClientConfig>& out,
                           RelayClientGlobalConfig& globals);

// Try the conventional locations, in order:
//   RelayClient.xml, config/RelayClient.xml, config\RelayClient.xml,
//   ./config/RelayClient.xml
// Returns false when none of them exist / contain a relay definition, which is
// what keeps the shipped VOICE_CHAT ENABLE="false" configuration inert.
bool LoadRelayClientConfigAuto(std::vector<RelayClientConfig>& out,
                               RelayClientGlobalConfig& globals,
                               std::string* usedPath = nullptr);
