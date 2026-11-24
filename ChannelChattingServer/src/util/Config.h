// ============================================================================
// Config.h / Config.cpp — XML configuration of the ChannelChattingServer,
// reconstructed. The original parses ChannelChattingServer.xml with TinyXML
// through ChannelChattingServerConfigParser (singleton) plus
// LogClientConfigParser and the ChatServerList parser.
//
// Struct layouts below are copied 1:1 from the original binary's PDB
// (member names, types, order). See analysis/pdb_dump/udts.txt.
// ============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

// ---- NETWORK -----------------------------------------------------------------
struct NETWORK_CONFIG
{
    int32_t  maxIocpThreads;          // MAX_IOCP_THREADS        (default 2)
    int32_t  maxThreads;              // MAX_THREADS             (default 256)
    int32_t  maxIocpThreadsExternal;  // MAX_IOCP_THREADS_EXTERNAL (default 3)
    int32_t  maxThreadsExternal;      // MAX_THREADS_EXTERNAL    (default 256)
};

// ---- MINI_DUMP ---------------------------------------------------------------
enum DUMP_LEVEL { DUMP_LEVEL_LIGHT = 0, DUMP_LEVEL_MEDIUM = 1, DUMP_LEVEL_HEAVY = 2 };
struct MINIDUMP_CONFIG { int32_t dumpLevel; };   // DUMP_LEVEL="LIGHT|MEDIUM|HEAVY"

// ---- MAIL_REPORT -------------------------------------------------------------
struct MAIL_REPORT_CONFIG
{
    bool     enable;        // ENABLE
    char     mailServerAddr[260];  // MAIL_SERVER_ADDR
    uint16_t mailServerPort;       // MAIL_SERVER_PORT
    char     mailSender[260];      // MAIL_SENDER
    char     mailReceiver[260];    // MAIL_RECEIVER
};

// ---- SIGNATURE_LOGIN ---------------------------------------------------------
struct SIGNATURE_LOGIN_CONFIG
{
    char     key[65];            // KEY (hex string, 32 hex chars -> 16 bytes)
    char     signature[24];      // SIGNATURE, e.g. "BNS-CHATTING-START"
    int32_t  allowedDiffTime;    // ALLOWED_DIFFTIME in SECONDS (compared to time())
};

// ---- NP_AUTHENTICATION (web gate) --------------------------------------------
struct WEB_GATE_CONFIG
{
    bool     enable;                 // ENABLE
    char     ip[64];                 // IP
    uint16_t port;                   // PORT
    int32_t  connectSessionCount;    // CONNECT_SESSION_COUNT
    int32_t  receiveBufferSize;      // RECEIVE_BUFFER_SIZE
    int32_t  sendBufferSize;         // SEND_BUFFER_SIZE
    int32_t  appIndex;               // APPINDEX
    int32_t  programId;              // PROGRAMID
    int32_t  buildId;                // BUILDID
};
struct NP_AUTHENTICATION_CONFIG
{
    char              appId[64];       // APPID (GUID string)
    char              appSecret[64];   // APPSECRET (base64)
    WEB_GATE_CONFIG   webGate;         // <WEB_GATE .../>
};

// ---- misc feature toggles -----------------------------------------------------
struct SESSION_MGT_CONFIG   { bool checkSeq; };      // <SESSION_MGT CHECK_SEQ>
struct UNIT_TEST_CONFIG     { bool enable; };
struct VOICE_CHAT_CONFIG    { bool enable; };
struct LOG_SERVER_USE_CONFIG { bool enable; };

// ---- TENCENT_EXTENTION (report §8.1, udts L12776, sizeof 0x25C) --------------
struct TLOG_SERVER_CONFIG
{
    bool     enable;           // <TLOG ENABLE>
    bool     isNetworkMode;    // TLOG_IS_NETWORK_MODE
    char     configFile[260];  // TLOG_CONFIG_FILE
    char     categoryName[64]; // TLOG_CATEGORY_NAME
    int32_t  threadCount;      // TLOG_THREAD_COUNT
};
struct TENCENT_EXTENTION_CONFIG
{
    bool                enable;             // <TENCENT_EXTENTION ENABLE>
    char                msgPrefixDelimiter; // MESSAGE_PREFIX_DELIMITER
    TLOG_SERVER_CONFIG  tLogServer;         // nested <TLOG .../>
    bool                roomCreateCheck;    // nested <TLOG_ROOM_CREATE_CHECK ENABLE>
    int32_t             messageCodePage;    // MESSAGE_CODE_PAGE
    char                sdkVersion[260];    // TENCENT_SDK_VERSION (default "2.0.0.800")
};

// ---- AION_LOG_SERVER (report §10.3, udts L12789, sizeof 0x28) -----------------
struct AION_LOG_SERVER_CONFIG
{
    bool        isLogServer;          // ENABLE
    char        serverAddress[16];    // IP
    int32_t     port;                 // PORT
    int32_t     connectSessionCount;  // CONNECT_SESSION_COUNT
    int32_t     rcvBufSize;           // RECEIVE_BUFFER_SIZE
    int32_t     sendBufSize;          // SEND_BUFFER_SIZE
    int32_t     groupId;              // GROUP_ID
};

// ---- LogClient.xml (report §11.2; separate config file) ----------------------
struct LOG_CLIENT_CONFIG
{
    int32_t  connectionCount;  // CONNECTION_COUNT
    int32_t  serviceCode;      // SERVICE_CODE
    int32_t  serverType;       // SERVER_TYPE
    int32_t  serverNo;         // SERVER_NO
    char     unsentFolder[261];// UNSENT_PATH / UNSENT_FOLDER
    int32_t  clinetIndex;      // sic: "clinet", assigned by LogClient::SetConfig
};
struct LOG_AGENT_CONFIG
{
    char     addr[16];         // ADDR (default 127.0.0.1)
    int32_t  port;             // PORT
    int32_t  receiveBufferSize;// RECV_BUFFER_SIZE
    int32_t  sendBufferSize;   // SEND_BUFFER_SIZE
    int32_t  connectionTimeout;// CONNECTION_TIMEOUT
    int32_t  unsentInterval;   // UNSENET_INTERVAL (sic)
};
struct LOG_SERVER_CONFIG
{
    int32_t  port;                  // PORT
    int32_t  receiveBufferSize;     // RECV_BUFFER_SIZE
    int32_t  sendBufferSize;        // SEND_BUFFER_SIZE
    int32_t  connectionTimeout;     // CONNECTION_TIMEOUT
    int32_t  minAvailableMemory;    // MIN_AVAILABLE_MEMORY_SIZE
};

// The original reads LogClient.xml through its own LogClientConfigParser.
class LogClientConfigParser
{
public:
    bool Load(const char* xmlPath);
    bool GetLogClientModulesConfig(std::vector<LOG_CLIENT_CONFIG>&) const;
    bool GetLogServerConfig(LOG_SERVER_CONFIG&) const;
    bool GetLogAgentConfig(LOG_AGENT_CONFIG&) const;
private:
    std::vector<LOG_CLIENT_CONFIG> m_modules;
    LOG_SERVER_CONFIG m_server{};
    LOG_AGENT_CONFIG  m_agent{};
    bool m_loaded = false;
};

// ---- LOG ----------------------------------------------------------------------
enum LOG_LEVEL
{
    LOG_LEVEL_NONE = 0, LOG_LEVEL_EMERGENCY, LOG_LEVEL_ALERT, LOG_LEVEL_CRITICAL,
    LOG_LEVEL_ERROR, LOG_LEVEL_STARTUP, LOG_LEVEL_WARNING, LOG_LEVEL_NOTICE,
    LOG_LEVEL_INFO, LOG_LEVEL_DEBUG, LOG_LEVEL_TRACE
};
struct LOG_CONFIG
{
    int32_t  level;              // LEVEL="DEBUG" etc.
    bool     consoleLog;         // CONSOLE_LOG
    bool     fileLog;            // FILE_LOG
    wchar_t  logFileDirectory[260]; // LOG_FILE_DIRECTORY
    int32_t  logFilePeriod;      // LOG_FILE_PERIOD in minutes (0 = infinite)
};

// ---- papering (anti-spam rate limit); times are SECONDS in the file, stored as ms ----
struct PAPERING_RULE_CONFIG
{
    bool     enable;          // ENABLE (USER_PAPERING_RULE only)
    int32_t  blockingTime;    // BLOCKING_TIME  (s)
    int32_t  paperingMax;     // PAPERING_MAX
    int32_t  paperingTerm;    // PAPERING_TERM   (s)
};

// ---- CHAT_SERVER_LIST ----------------------------------------------------------
struct CHAT_SERVER_LIST_CONFIG
{
    bool        enable;           // ENABLE
    wchar_t     webServer[260];   // WEB_SERVER (URL)
    wchar_t     listFile[260];    // LIST_FILE
};

// ---- GAME_SERVER_CONNECTION_RULE ----------------------------------------------
struct GAME_SERVER_CONNECTION_RULE_CONFIG
{
    bool enable;                     // ENABLE
    bool connectionForceDisconnect;  // CONNECTION_FORCE_DISCONNECT
    bool detailLogEnable;            // DETAIL_LOG_ENABLE
    bool connectionOverwrite;        // CONNECTION_OVERWRITE
};

// ---- PERFORMANCE_MONITOR ---------------------------------------------------------
struct PERFORMANCE_MONITOR_CONFIG
{
    bool enable;                 // ENABLE
    int32_t samplingRate;        // SAMPLING_RATE (s)
    wchar_t logFileDirectory[260]; // LOG_FILE_DIRECTORY (default ./log)
    int32_t logFilePeriod;       // LOG_FILE_PERIOD (min)
    std::vector<std::wstring> counters;   // <COUNTER>...</COUNTER>
};

// ---- MODULES (one per listening server) -------------------------------------------
struct SERVER_MODULE_CONFIG
{
    int32_t  connectionId;        // CONNECTION_ID
    int32_t  connectionType;      // CONNECTION_TYPE
    uint16_t port;                // PORT
    int32_t  maxSessions;         // MAX_SESSIONS
    int32_t  connectSessionCount; // CONNECT_SESSION_COUNT
    int32_t  receiveBufferSize;   // RECEIVE_BUFFER_SIZE
    int32_t  sendBufferSize;      // SEND_BUFFER_SIZE
};

// Channel user limits (logged as "ChannelUserLimitConfig: ChannelMax(%d), ...";
// defaults 256 / 10000 / 24 when the block is missing).
struct CHANNEL_USER_LIMIT_CONFIG
{
    uint32_t channelMaxUser;       // >2 required
    uint32_t openChannelMaxUser;
    uint32_t channelMaxSpeaker;
};

// Open-channel spammer protect / user spam reporting (Tencent) config structs are
// filled by ChannelChattingServerConfigParser::GetOpenChannelSpammerProtectConfig /
// GetUserSpamReportingConfig; see REPORT_chatlogic.md §2.1 / REPORT_interserver.md §7.1.
struct OPEN_CHANNEL_SPAMMER_PROTECT_CONFIG { bool enable = false; };   // <OPEN_CHANNEL_SPAMMER_PROTECT ENABLE="…">

struct USER_SPAM_REPORTING_CONFIG          // size 0xD8 in the original
{
    bool     enable = false;              // <USER_SPAM_REPORTING ENABLE="…">
    char     serverAddress[260] = {};     // IP
    uint16_t port = 0;                    // PORT
    char     gameType[260] = {};          // GAME_TYPE
    char     location[260] = {};          // LOCATION
    int32_t  registrarType = 0;           // REGISTRAR_TYPE
    int32_t  sendLogCount = 0;            // SEND_LOG_COUNT
    int32_t  workerThreadCount = 2;       // WORK_THREAD_COUNT (default 2 if <= 0)
    bool     queueLogEnable = false;     // QUEUE_LOG_ENABLE
};

// The root config object. The original is a singleton:
// ChannelChattingServerConfigParser::GetInstance().
class ChannelChattingServerConfigParser
{
public:
    static ChannelChattingServerConfigParser& GetInstance();

    bool Load(const char* xmlPath);   // returns false on any parse/validation failure

    // Typed getters used all over the original (names preserved):
    bool GetNetworkConfig(NETWORK_CONFIG&) const;
    bool GetMinidumpConfig(MINIDUMP_CONFIG&) const;
    bool GetMailReportConfig(MAIL_REPORT_CONFIG&) const;
    bool GetSignatureLoginConfig(SIGNATURE_LOGIN_CONFIG&) const;
    bool GetNpAuthenticationConfig(NP_AUTHENTICATION_CONFIG&) const;
    bool GetSessionMgtConfig(SESSION_MGT_CONFIG&) const;
    bool GetUnitTestConfig(UNIT_TEST_CONFIG&) const;
    bool GetVoiceChatConfig(VOICE_CHAT_CONFIG&) const;
    bool GetTencentExtConfig(TENCENT_EXTENTION_CONFIG&) const;
    bool GetLogServerUseConfig(LOG_SERVER_USE_CONFIG&) const;
    bool GetAionLogServerConfig(AION_LOG_SERVER_CONFIG&) const;           // first entry
    bool GetAionLogServerConfigs(std::vector<AION_LOG_SERVER_CONFIG>&) const; // all entries
    bool GetLogConfig(LOG_CONFIG&) const;
    bool GetChannelPaperingRule(PAPERING_RULE_CONFIG&) const;   // CHANNEL_PAPERING_RULE
    bool GetUserPaperingRule(PAPERING_RULE_CONFIG&) const;      // USER_PAPERING_RULE
    bool GetChatServerListConfig(CHAT_SERVER_LIST_CONFIG&) const;
    bool GetGameServerConnectionRuleConfig(GAME_SERVER_CONNECTION_RULE_CONFIG&) const;
    bool GetPerformanceMonitorConfig(PERFORMANCE_MONITOR_CONFIG&) const;
    bool GetChannelUserLimitConfig(CHANNEL_USER_LIMIT_CONFIG&) const;
    bool GetModules(std::vector<SERVER_MODULE_CONFIG>&) const; // <MODULES> children in order
    bool GetOpenChannelSpammerProtectConfig(OPEN_CHANNEL_SPAMMER_PROTECT_CONFIG&) const;
    bool GetUserSpamReportingConfig(USER_SPAM_REPORTING_CONFIG&) const;

private:
    ChannelChattingServerConfigParser() = default;
    // raw parsed values live here in the original via the TiXmlDocument;
    // in the reconstruction they live in the member structs below.
    NETWORK_CONFIG m_network{};
    MINIDUMP_CONFIG m_minidump{};
    MAIL_REPORT_CONFIG m_mail{};
    SIGNATURE_LOGIN_CONFIG m_signatureLogin{};
    NP_AUTHENTICATION_CONFIG m_npAuth{};
    SESSION_MGT_CONFIG m_sessionMgt{};
    UNIT_TEST_CONFIG m_unitTest{};
    VOICE_CHAT_CONFIG m_voiceChat{};
    TENCENT_EXTENTION_CONFIG m_tencentExt{};
    LOG_SERVER_USE_CONFIG m_logServerUse{};
    std::vector<AION_LOG_SERVER_CONFIG> m_aionLog;
    LOG_CONFIG m_log{};
    PAPERING_RULE_CONFIG m_channelPapering{};
    PAPERING_RULE_CONFIG m_userPapering{};
    CHAT_SERVER_LIST_CONFIG m_chatServerList{};
    GAME_SERVER_CONNECTION_RULE_CONFIG m_gameServerRule{};
    PERFORMANCE_MONITOR_CONFIG m_perfMon{};
    CHANNEL_USER_LIMIT_CONFIG m_channelUserLimit{256, 10000, 24};
    OPEN_CHANNEL_SPAMMER_PROTECT_CONFIG m_openSpammer{};
    USER_SPAM_REPORTING_CONFIG m_userSpam{};
    std::vector<SERVER_MODULE_CONFIG> m_modules;
    bool m_loaded = false;
};
