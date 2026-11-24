// ============================================================================
// Config.cpp — minimal XML attribute reader for the reconstruction.
// The original uses TinyXML; this parser handles exactly the shape of
// ChannelChattingServer.xml (elements with attributes, nested elements,
// XML declaration, comments). Not a general XML parser.
// ============================================================================
#include "Config.h"
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <cctype>
#include <vector>
#include <string>
#include <windows.h>
#include "Log.h"

namespace xml
{
    struct Node
    {
        std::string name;
        std::vector<std::pair<std::string, std::string>> attrs;
        std::vector<Node> children;
        std::string text;   // element text content, e.g. <COUNTER>\Memory\Pages/sec</COUNTER>
        const char* attr(const char* n) const
        {
            for (auto& a : attrs) if (a.first == n) return a.second.c_str();
            return nullptr;
        }
    };

    static void skipWs(const char*& p) { while (*p && isspace((unsigned char)*p)) ++p; }

    static bool parseNode(const char*& p, Node& out)
    {
        skipWs(p);
        if (*p != '<') return false;
        if (p[1] == '?' || p[1] == '!')   // declaration / comment / doctype
        {
            const char* e = strstr(p, p[1] == '?' ? "?>" : ">");
            if (!e) return false;
            p = e + (p[1] == '?' ? 2 : 1);
            return parseNode(p, out);
        }
        ++p;
        const char* ns = p;
        while (*p && !isspace((unsigned char)*p) && *p != '>' && *p != '/') ++p;
        out.name.assign(ns, p - ns);
        for (;;)
        {
            skipWs(p);
            if (*p == '>') { ++p; break; }
            if (*p == '/' && p[1] == '>') { p += 2; return true; }  // self-closing
            const char* an = p;
            while (*p && *p != '=' && !isspace((unsigned char)*p)) ++p;
            std::string aname(an, p - an);
            skipWs(p);
            if (*p == '=')
            {
                ++p; skipWs(p);
                char q = *p == '"' ? '"' : '\'';
                if (*p == q)
                {
                    ++p;
                    const char* av = p;
                    while (*p && *p != q) ++p;
                    out.attrs.emplace_back(aname, std::string(av, p - av));
                    if (*p == q) ++p;
                }
            }
        }
        // children until matching close tag
        for (;;)
        {
            skipWs(p);
            if (p[0] == '<' && p[1] == '!')   // comment inside the element
            {
                const char* e = strstr(p, "-->");
                if (!e) return true;
                p = e + 3;
                continue;
            }
            if (p[0] == '<' && p[1] == '/')
            {
                p += 2;
                while (*p && *p != '>') ++p;
                if (*p == '>') ++p;
                return true;
            }
            if (*p == 0) return true;
            if (*p != '<')
            {
                // element text content (e.g. <COUNTER>\Memory\...</COUNTER>)
                const char* ts = p;
                while (*p && *p != '<') ++p;
                out.text.append(ts, p - ts);
                continue;
            }
            const char* before = p;
            Node child;
            if (!parseNode(p, child)) return true;
            if (p == before) { ++p; continue; }   // safety: always advance
            out.children.push_back(std::move(child));
        }
    }

    static const Node* find(const Node& n, const char* name)
    {
        if (n.name == name) return &n;
        for (auto& c : n.children)
        {
            if (const Node* r = find(c, name)) return r;
        }
        return nullptr;
    }
    static const Node* child(const Node& n, const char* name)
    {
        for (auto& c : n.children) if (c.name == name) return &c;
        return nullptr;
    }

    static bool getBool(const Node& n, const char* a, bool dflt)
    {
        const char* v = n.attr(a);
        if (!v) return dflt;
        return _stricmp(v, "true") == 0 || _stricmp(v, "t") == 0 || v[0] == '1';
    }
    static int32_t getInt(const Node& n, const char* a, int32_t dflt)
    {
        const char* v = n.attr(a);
        return v ? (int32_t)atoi(v) : dflt;
    }
    static void getStr(const Node& n, const char* a, char* dst, size_t cap)
    {
        const char* v = n.attr(a);
        if (!v) { dst[0] = 0; return; }
        strncpy(dst, v, cap - 1); dst[cap - 1] = 0;
    }
    static void getWStr(const Node& n, const char* a, wchar_t* dst, size_t cap)
    {
        const char* v = n.attr(a);
        if (!v) { dst[0] = 0; return; }
        // the config files are UTF-8; convert properly instead of truncating bytes
        int w = MultiByteToWideChar(CP_UTF8, 0, v, -1, dst, (int)cap);
        if (w <= 0) { size_t i = 0; for (; v[i] && i + 1 < cap; ++i) dst[i] = (wchar_t)(unsigned char)v[i]; dst[i] = 0; }
    }
    static std::wstring elementText(const Node& n)
    {
        size_t b = 0, e = n.text.size();
        while (b < e && isspace((unsigned char)n.text[b])) ++b;
        while (e > b && isspace((unsigned char)n.text[e - 1])) --e;
        std::string s = n.text.substr(b, e - b);
        if (s.empty()) return L"";
        int w = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
        if (w <= 0) return L"";
        std::wstring out((size_t)w, 0);
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &out[0], w);
        return out;
    }
}

ChannelChattingServerConfigParser& ChannelChattingServerConfigParser::GetInstance()
{
    static ChannelChattingServerConfigParser inst;
    return inst;
}

bool ChannelChattingServerConfigParser::Load(const char* xmlPath)
{
    // Load() may be called twice on the boot path (main.cpp wiring +
    // ChatServer::Initialize). Clear accumulated containers to stay idempotent.
    m_modules.clear();
    m_aionLog.clear();
    m_perfMon.counters.clear();
    FILE* f = fopen(xmlPath, "rb");
    if (!f) { LogErrorA("config: cannot open %s", xmlPath); return false; }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    std::string buf((size_t)sz, 0);
    fread(&buf[0], 1, (size_t)sz, f);
    fclose(f);

    xml::Node root;
    const char* p = buf.c_str();
    if (!xml::parseNode(p, root)) { LogErrorA("config: parse failed"); return false; }
    const xml::Node* cfg = &root;
    if (root.name != "CONFIG")
    {
        cfg = xml::find(root, "CONFIG");
        if (!cfg)
            for (auto& c : root.children)
                if (c.name == "CONFIG") { cfg = &c; break; }
    }
    if (!cfg) { LogErrorA("config: no CONFIG root element (root name='%s')", root.name.c_str()); return false; }

    if (const xml::Node* n = xml::child(*cfg, "NETWORK"))
    {
        m_network.maxIocpThreads = xml::getInt(*n, "MAX_IOCP_THREADS", 2);
        m_network.maxThreads = xml::getInt(*n, "MAX_THREADS", 256);
        m_network.maxIocpThreadsExternal = xml::getInt(*n, "MAX_IOCP_THREADS_EXTERNAL", 3);
        m_network.maxThreadsExternal = xml::getInt(*n, "MAX_THREADS_EXTERNAL", 256);
    }
    if (const xml::Node* n = xml::child(*cfg, "MINI_DUMP"))
    {
        const char* v = n->attr("DUMP_LEVEL");
        m_minidump.dumpLevel = v && _stricmp(v, "MEDIUM") == 0 ? DUMP_LEVEL_MEDIUM
                             : v && _stricmp(v, "HEAVY") == 0 ? DUMP_LEVEL_HEAVY : DUMP_LEVEL_LIGHT;
    }
    if (const xml::Node* n = xml::child(*cfg, "MAIL_REPORT"))
    {
        m_mail.enable = xml::getBool(*n, "ENABLE", false);
        xml::getStr(*n, "MAIL_SERVER_ADDR", m_mail.mailServerAddr, sizeof(m_mail.mailServerAddr));
        m_mail.mailServerPort = (uint16_t)xml::getInt(*n, "MAIL_SERVER_PORT", 25);
        xml::getStr(*n, "MAIL_SENDER", m_mail.mailSender, sizeof(m_mail.mailSender));
        xml::getStr(*n, "MAIL_RECEIVER", m_mail.mailReceiver, sizeof(m_mail.mailReceiver));
    }
    if (const xml::Node* n = xml::child(*cfg, "SIGNATURE_LOGIN"))
    {
        xml::getStr(*n, "KEY", m_signatureLogin.key, sizeof(m_signatureLogin.key));
        xml::getStr(*n, "SIGNATURE", m_signatureLogin.signature, sizeof(m_signatureLogin.signature));
        m_signatureLogin.allowedDiffTime = xml::getInt(*n, "ALLOWED_DIFFTIME", 3000);
    }
    if (const xml::Node* n = xml::child(*cfg, "NP_AUTHENTICATION"))
    {
        xml::getStr(*n, "APPID", m_npAuth.appId, sizeof(m_npAuth.appId));
        xml::getStr(*n, "APPSECRET", m_npAuth.appSecret, sizeof(m_npAuth.appSecret));
        if (const xml::Node* wg = xml::child(*n, "WEB_GATE"))
        {
            m_npAuth.webGate.enable = xml::getBool(*wg, "ENABLE", false);
            xml::getStr(*wg, "IP", m_npAuth.webGate.ip, sizeof(m_npAuth.webGate.ip));
            m_npAuth.webGate.port = (uint16_t)xml::getInt(*wg, "PORT", 6601);
            m_npAuth.webGate.connectSessionCount = xml::getInt(*wg, "CONNECT_SESSION_COUNT", 2);
            m_npAuth.webGate.receiveBufferSize = xml::getInt(*wg, "RECEIVE_BUFFER_SIZE", 4096);
            m_npAuth.webGate.sendBufferSize = xml::getInt(*wg, "SEND_BUFFER_SIZE", 4096);
            m_npAuth.webGate.appIndex = xml::getInt(*wg, "APPINDEX", 1);
            m_npAuth.webGate.programId = xml::getInt(*wg, "PROGRAMID", 1);
            m_npAuth.webGate.buildId = xml::getInt(*wg, "BUILDID", 1000);
        }
    }
    if (const xml::Node* n = xml::child(*cfg, "SESSION_MGT")) m_sessionMgt.checkSeq = xml::getBool(*n, "CHECK_SEQ", false);
    if (const xml::Node* n = xml::child(*cfg, "UNIT_TEST")) m_unitTest.enable = xml::getBool(*n, "ENABLE", false);
    if (const xml::Node* n = xml::child(*cfg, "VOICE_CHAT")) m_voiceChat.enable = xml::getBool(*n, "ENABLE", false);
    if (const xml::Node* n = xml::child(*cfg, "TENCENT_EXTENTION"))
    {
        m_tencentExt.enable = xml::getBool(*n, "ENABLE", false);
        const char* delim = n->attr("MESSAGE_PREFIX_DELIMITER");
        m_tencentExt.msgPrefixDelimiter = delim && delim[0] ? delim[0] : '\t';
        m_tencentExt.messageCodePage = xml::getInt(*n, "MESSAGE_CODE_PAGE", 65001);
        xml::getStr(*n, "TENCENT_SDK_VERSION", m_tencentExt.sdkVersion, sizeof(m_tencentExt.sdkVersion));
        if (!m_tencentExt.sdkVersion[0]) strcpy_s(m_tencentExt.sdkVersion, "2.0.0.800");
        if (const xml::Node* t = xml::child(*n, "TLOG"))
        {
            m_tencentExt.tLogServer.enable = xml::getBool(*t, "ENABLE", false);
            m_tencentExt.tLogServer.isNetworkMode = xml::getBool(*t, "TLOG_IS_NETWORK_MODE", false);
            xml::getStr(*t, "TLOG_CONFIG_FILE", m_tencentExt.tLogServer.configFile, sizeof(m_tencentExt.tLogServer.configFile));
            xml::getStr(*t, "TLOG_CATEGORY_NAME", m_tencentExt.tLogServer.categoryName, sizeof(m_tencentExt.tLogServer.categoryName));
            m_tencentExt.tLogServer.threadCount = xml::getInt(*t, "TLOG_THREAD_COUNT", 1);
        }
        if (const xml::Node* r = xml::child(*n, "TLOG_ROOM_CREATE_CHECK"))
            m_tencentExt.roomCreateCheck = xml::getBool(*r, "ENABLE", false);
    }
    if (const xml::Node* n = xml::child(*cfg, "LOG_SERVER_USE")) m_logServerUse.enable = xml::getBool(*n, "ENABLE", false);
    // AION_LOG_SERVER may appear more than once; the original creates one client per entry.
    for (const auto& c : cfg->children)
    {
        if (c.name != "AION_LOG_SERVER") continue;
        AION_LOG_SERVER_CONFIG a{};
        a.isLogServer = xml::getBool(c, "ENABLE", false);
        xml::getStr(c, "IP", a.serverAddress, sizeof(a.serverAddress));
        a.port = xml::getInt(c, "PORT", 0);
        a.connectSessionCount = xml::getInt(c, "CONNECT_SESSION_COUNT", 1);
        a.rcvBufSize = xml::getInt(c, "RECEIVE_BUFFER_SIZE", 4096);
        a.sendBufSize = xml::getInt(c, "SEND_BUFFER_SIZE", 4096);
        a.groupId = xml::getInt(c, "GROUP_ID", 0);
        m_aionLog.push_back(a);
    }
    if (const xml::Node* n = xml::child(*cfg, "LOG"))
    {
        static const char* names[] = { "NONE","EMERGENCY","ALERT","CRITICAL","ERROR","STARTUP","WARNING","NOTICE","INFO","DEBUG","TRACE" };
        const char* v = n->attr("LEVEL");
        m_log.level = 0;
        for (int i = 0; i <= LOG_LEVEL_TRACE; ++i) if (v && _stricmp(v, names[i]) == 0) m_log.level = i;
        m_log.consoleLog = xml::getBool(*n, "CONSOLE_LOG", false);
        m_log.fileLog = xml::getBool(*n, "FILE_LOG", true);
        xml::getWStr(*n, "LOG_FILE_DIRECTORY", m_log.logFileDirectory, 260);
        m_log.logFilePeriod = xml::getInt(*n, "LOG_FILE_PERIOD", 60);    }
    if (const xml::Node* n = xml::child(*cfg, "CHANNEL_PAPERING_RULE"))
    {
        m_channelPapering.enable = true;
        m_channelPapering.blockingTime = xml::getInt(*n, "BLOCKING_TIME", 120);
        m_channelPapering.paperingMax = xml::getInt(*n, "PAPERING_MAX", 4);
        m_channelPapering.paperingTerm = xml::getInt(*n, "PAPERING_TERM", 4);
    }
    if (const xml::Node* n = xml::child(*cfg, "USER_PAPERING_RULE"))
    {
        m_userPapering.enable = xml::getBool(*n, "ENABLE", false);
        m_userPapering.blockingTime = xml::getInt(*n, "BLOCKING_TIME", 120);
        m_userPapering.paperingMax = xml::getInt(*n, "PAPERING_MAX", 4);
        m_userPapering.paperingTerm = xml::getInt(*n, "PAPERING_TERM", 12);
    }
    if (const xml::Node* n = xml::child(*cfg, "CHAT_SERVER_LIST"))
    {
        m_chatServerList.enable = xml::getBool(*n, "ENABLE", false);
        xml::getWStr(*n, "WEB_SERVER", m_chatServerList.webServer, 260);
        xml::getWStr(*n, "LIST_FILE", m_chatServerList.listFile, 260);
    }
    if (const xml::Node* n = xml::child(*cfg, "GAME_SERVER_CONNECTION_RULE"))
    {
        m_gameServerRule.enable = xml::getBool(*n, "ENABLE", true);
        m_gameServerRule.connectionForceDisconnect = xml::getBool(*n, "CONNECTION_FORCE_DISCONNECT", true);
        m_gameServerRule.detailLogEnable = xml::getBool(*n, "DETAIL_LOG_ENABLE", true);
        m_gameServerRule.connectionOverwrite = xml::getBool(*n, "CONNECTION_OVERWRITE", false);
    }
    if (const xml::Node* n = xml::child(*cfg, "OPEN_CHANNEL_SPAMMER_PROTECT"))
        m_openSpammer.enable = xml::getBool(*n, "ENABLE", false);
    if (const xml::Node* n = xml::child(*cfg, "USER_SPAM_REPORTING"))
    {
        // REPORT_interserver.md §7.1 attribute set
        m_userSpam.enable = xml::getBool(*n, "ENABLE", false);
        xml::getStr(*n, "IP", m_userSpam.serverAddress, sizeof(m_userSpam.serverAddress));
        m_userSpam.port = (uint16_t)xml::getInt(*n, "PORT", 0);
        xml::getStr(*n, "GAME_TYPE", m_userSpam.gameType, sizeof(m_userSpam.gameType));
        xml::getStr(*n, "LOCATION", m_userSpam.location, sizeof(m_userSpam.location));
        m_userSpam.registrarType = xml::getInt(*n, "REGISTRAR_TYPE", 0);
        m_userSpam.sendLogCount = xml::getInt(*n, "SEND_LOG_COUNT", 0);
        m_userSpam.workerThreadCount = xml::getInt(*n, "WORK_THREAD_COUNT", 2);
        if (m_userSpam.workerThreadCount <= 0) m_userSpam.workerThreadCount = 2;
        m_userSpam.queueLogEnable = xml::getBool(*n, "QUEUE_LOG_ENABLE", false);
    }
    if (const xml::Node* n = xml::child(*cfg, "PERFORMANCE_MONITOR"))
    {
        m_perfMon.enable = xml::getBool(*n, "ENABLE", false);
        m_perfMon.samplingRate = xml::getInt(*n, "SAMPLING_RATE", 15);
        xml::getWStr(*n, "LOG_FILE_DIRECTORY", m_perfMon.logFileDirectory, 260);
        if (!m_perfMon.logFileDirectory[0]) wcscpy_s(m_perfMon.logFileDirectory, L"./log");
        m_perfMon.logFilePeriod = xml::getInt(*n, "LOG_FILE_PERIOD", 60);
        for (auto& c : n->children)
            if (c.name == "COUNTER")
            {
                std::wstring name = xml::elementText(c);
                if (!name.empty()) m_perfMon.counters.push_back(name);
            }
    }
    if (const xml::Node* mods = xml::child(*cfg, "MODULES"))
    {
        LogInfoA("config: MODULES element found, %zu children", mods->children.size());        for (auto& m : mods->children)
        {
            SERVER_MODULE_CONFIG mc{};
            mc.connectionId = xml::getInt(m, "CONNECTION_ID", 0);
            mc.connectionType = xml::getInt(m, "CONNECTION_TYPE", 0);
            mc.port = (uint16_t)xml::getInt(m, "PORT", 0);
            mc.maxSessions = xml::getInt(m, "MAX_SESSIONS", 0);
            mc.connectSessionCount = xml::getInt(m, "CONNECT_SESSION_COUNT", 0);
            mc.receiveBufferSize = xml::getInt(m, "RECEIVE_BUFFER_SIZE", 4096);
            mc.sendBufferSize = xml::getInt(m, "SEND_BUFFER_SIZE", 4096);
            m_modules.push_back(mc);
        }
    }
    else
    {
        // debug: list what children we did see
        std::string names;
        for (auto& c : cfg->children) { names += c.name; names += ' '; }
        LogErrorA("config: no MODULES child; CONFIG children: %s", names.c_str());
    }
    m_loaded = true;    return true;
}

// ---- getters -------------------------------------------------------------------
#define DEF_GET(Field, Type, member) \
    bool ChannelChattingServerConfigParser::Get##Field(Type& out) const \
    { if (!m_loaded) return false; out = member; return true; }
DEF_GET(NetworkConfig, NETWORK_CONFIG, m_network)
DEF_GET(MinidumpConfig, MINIDUMP_CONFIG, m_minidump)
DEF_GET(MailReportConfig, MAIL_REPORT_CONFIG, m_mail)
DEF_GET(SignatureLoginConfig, SIGNATURE_LOGIN_CONFIG, m_signatureLogin)
DEF_GET(NpAuthenticationConfig, NP_AUTHENTICATION_CONFIG, m_npAuth)
DEF_GET(SessionMgtConfig, SESSION_MGT_CONFIG, m_sessionMgt)
DEF_GET(UnitTestConfig, UNIT_TEST_CONFIG, m_unitTest)
DEF_GET(VoiceChatConfig, VOICE_CHAT_CONFIG, m_voiceChat)
DEF_GET(TencentExtConfig, TENCENT_EXTENTION_CONFIG, m_tencentExt)
DEF_GET(LogServerUseConfig, LOG_SERVER_USE_CONFIG, m_logServerUse)
DEF_GET(LogConfig, LOG_CONFIG, m_log)
DEF_GET(GameServerConnectionRuleConfig, GAME_SERVER_CONNECTION_RULE_CONFIG, m_gameServerRule)
DEF_GET(PerformanceMonitorConfig, PERFORMANCE_MONITOR_CONFIG, m_perfMon)
DEF_GET(ChannelUserLimitConfig, CHANNEL_USER_LIMIT_CONFIG, m_channelUserLimit)
DEF_GET(OpenChannelSpammerProtectConfig, OPEN_CHANNEL_SPAMMER_PROTECT_CONFIG, m_openSpammer)
DEF_GET(UserSpamReportingConfig, USER_SPAM_REPORTING_CONFIG, m_userSpam)
#undef DEF_GET

bool ChannelChattingServerConfigParser::GetChannelPaperingRule(PAPERING_RULE_CONFIG& out) const
{ if (!m_loaded) return false; out = m_channelPapering; return true; }
bool ChannelChattingServerConfigParser::GetUserPaperingRule(PAPERING_RULE_CONFIG& out) const
{ if (!m_loaded) return false; out = m_userPapering; return true; }
bool ChannelChattingServerConfigParser::GetChatServerListConfig(CHAT_SERVER_LIST_CONFIG& out) const
{ if (!m_loaded) return false; out = m_chatServerList; return true; }
bool ChannelChattingServerConfigParser::GetAionLogServerConfig(AION_LOG_SERVER_CONFIG& out) const
{ if (!m_loaded || m_aionLog.empty()) return false; out = m_aionLog.front(); return true; }
bool ChannelChattingServerConfigParser::GetAionLogServerConfigs(std::vector<AION_LOG_SERVER_CONFIG>& out) const
{ if (!m_loaded) return false; out = m_aionLog; return true; }
bool ChannelChattingServerConfigParser::GetModules(std::vector<SERVER_MODULE_CONFIG>& out) const
{ if (!m_loaded) return false; out = m_modules; return true; }

// ---- LogClient.xml parser (separate file, report §11.2) ----------------------
bool LogClientConfigParser::Load(const char* xmlPath)
{
    FILE* f = fopen(xmlPath, "rb");
    if (!f) { LogErrorA("LogClient %s Parsing fail.", xmlPath); return false; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    std::string buf((size_t)sz, 0);
    if (sz > 0) fread(&buf[0], 1, (size_t)sz, f);
    fclose(f);
    xml::Node root;
    const char* p = buf.c_str();
    if (!xml::parseNode(p, root)) { LogErrorA("LogClient %s Parsing fail.", xmlPath); return false; }
    const xml::Node* cfg = root.name == "CONFIG" ? &root : xml::find(root, "CONFIG");
    if (!cfg) cfg = &root;

    for (const auto& c : cfg->children)
    {
        if (c.name == "LOG_CLIENT" || c.name == "LOG_CLIENT_MODULE")
        {
            LOG_CLIENT_CONFIG m{};
            m.connectionCount = xml::getInt(c, "CONNECTION_COUNT", 1);
            m.serviceCode = xml::getInt(c, "SERVICE_CODE", 0);
            m.serverType = xml::getInt(c, "SERVER_TYPE", 0);
            m.serverNo = xml::getInt(c, "SERVER_NO", 0);
            xml::getStr(c, "UNSENT_PATH", m.unsentFolder, sizeof(m.unsentFolder));
            if (!m.unsentFolder[0]) xml::getStr(c, "UNSENT_FOLDER", m.unsentFolder, sizeof(m.unsentFolder));
            m_modules.push_back(m);
        }
        else if (c.name == "LOG_SERVER")
        {
            m_server.port = xml::getInt(c, "PORT", 0);
            m_server.receiveBufferSize = xml::getInt(c, "RECV_BUFFER_SIZE", 4096);
            m_server.sendBufferSize = xml::getInt(c, "SEND_BUFFER_SIZE", 4096);
            m_server.connectionTimeout = xml::getInt(c, "CONNECTION_TIMEOUT", 5000);
            m_server.minAvailableMemory = xml::getInt(c, "MIN_AVAILABLE_MEMORY_SIZE", 0);
        }
        else if (c.name == "LOG_AGENT")
        {
            xml::getStr(c, "ADDR", m_agent.addr, sizeof(m_agent.addr));
            if (!m_agent.addr[0]) strcpy_s(m_agent.addr, "127.0.0.1");
            m_agent.port = xml::getInt(c, "PORT", 0);
            m_agent.receiveBufferSize = xml::getInt(c, "RECV_BUFFER_SIZE", 4096);
            m_agent.sendBufferSize = xml::getInt(c, "SEND_BUFFER_SIZE", 4096);
            m_agent.connectionTimeout = xml::getInt(c, "CONNECTION_TIMEOUT", 5000);
            m_agent.unsentInterval = xml::getInt(c, "UNSENET_INTERVAL", 60);
        }
    }
    m_loaded = true;
    return true;
}
bool LogClientConfigParser::GetLogClientModulesConfig(std::vector<LOG_CLIENT_CONFIG>& out) const
{ if (!m_loaded) return false; out = m_modules; return true; }
bool LogClientConfigParser::GetLogServerConfig(LOG_SERVER_CONFIG& out) const
{ if (!m_loaded) return false; out = m_server; return true; }
bool LogClientConfigParser::GetLogAgentConfig(LOG_AGENT_CONFIG& out) const
{ if (!m_loaded) return false; out = m_agent; return true; }
