// ============================================================================
// ChatServer.cpp — reconstructed boot sequence. See main.cpp header for the
// full ordered list with the original's rvas. Behavioural details (login flow,
// papering, channel rules, result codes) are specified in
// analysis/REPORT_chatlogic.md and implemented in ChattingPacketParserHandler.
// ============================================================================
#include "ChatServer.h"
#include "Registries.h"
#include "../servers/Servers.h"
#include "../auxclients/AuxClients.h"
#include "../protocol/ChattingPacketParserHandler.h"
#include "../util/Log.h"
#include "../util/Config.h"
#include "../monitor/ChatServerList.h"
#include "../monitor/UnitTest.h"
#include "../monitor/SpamReport.h"

ChatServer* g_chatServer = nullptr;
bool ChatServer::gIsC2SEnablePacketLog = false;
bool ChatServer::gIsS2CEnablePacketLog = false;
volatile bool g_serviceStop = false;

// The original stores the managers BY VALUE inside ChatServer (offsets in the
// header comment). Their singleton instances and GetInstance()/seq definitions
// now live in Registries.cpp so the registry implementations own their state;
// the references in ChatServer.h remain valid and the boot sequence is unchanged.

ChatServer::ChatServer(IoThreadPool& ext, IoThreadPool& in)
    : ServerFramework(in, ext),
      userCache(UserCache::GetInstance()), sessionMng(SessionMng::GetInstance()),
      loginReqsessionMng(LoginReqSessionMng::GetInstance()),
      directory(Directory::GetInstance()), channelMng(ChannelMng::GetInstance())
{
}

ChatServer::~ChatServer() = default;

IConnection* ChatServer::MakeConnectionObject(int connectionId)
{
    // Original: switch on connectionId (rva 0x000ED440); the module config is
    // looked up by CONNECTION_ID. We re-read the config for the port.
    auto& cfg = ChannelChattingServerConfigParser::GetInstance();
    std::vector<SERVER_MODULE_CONFIG> mods;
    cfg.GetModules(mods);
    for (auto& m : mods)
    {
        if (m.connectionId != connectionId) continue;
        LogInfoA("ChatServer::MakeConnectionObject connection Type = %d.", m.connectionType);
        switch (connectionId)
        {
        case 1: return new AccountServer(m.port, m.maxSessions, m.receiveBufferSize, m.sendBufferSize);
        case 2: return new A2GServer(m.port, m.maxSessions, m.receiveBufferSize, m.sendBufferSize);
        case 3: return new GateServer(m.port, m.maxSessions, m.receiveBufferSize, m.sendBufferSize);
        case 4: return new Watchdog(m.port, m.maxSessions, m.receiveBufferSize, m.sendBufferSize);
        case 5: return new ManagementServer(m.port, m.maxSessions, m.receiveBufferSize, m.sendBufferSize);
        default: return nullptr;
        }
    }
    return nullptr;
}

void ChatServer::KeepAlive() {}

int ChatServer::Initialize(int argc, char* argv[])
{
    (void)argc; (void)argv;

    // 1. configuration
    if (!ChannelChattingServerConfigParser::GetInstance().Load("ChannelChattingServer.xml"))
    {
        printf("Failed in loading the configuration file(.xml).\n");
        return -1;
    }
    auto& cfg = ChannelChattingServerConfigParser::GetInstance();

    // 2. logging
    LOG_CONFIG logCfg{};
    cfg.GetLogConfig(logCfg);
    LogInit(logCfg);

    // 3. version banner (original reads its own VS_VERSIONINFO)
    LogNoticeA("FileVersion:1.0.0.37");
    LogNoticeA("ProductVersion:1.0.315.20161115");

    // 4. unit test mode
    UNIT_TEST_CONFIG ut{};
    cfg.GetUnitTestConfig(ut);
    if (ut.enable)
        return UnitTest_Run();   // built-in self-test (src/monitor/UnitTest.cpp)

    // 5. papering rule log lines (times are seconds in XML, stored as ms)
    PAPERING_RULE_CONFIG cp{}, up{};
    cfg.GetChannelPaperingRule(cp);
    cfg.GetUserPaperingRule(up);
    LogInfoA("-- PaperingRule configurations --");
    LogInfoA("Channel Papering Rule:BlockTime(%d ms), Max(%d), Term(%d ms)",
            cp.blockingTime * 1000, cp.paperingMax, cp.paperingTerm * 1000);
    LogInfoA("User    Papering Rule:Enable(%s), BlockTime(%d ms), Max(%d), Term(%d ms)",
            up.enable ? "ENABLED" : "DISABLED", up.blockingTime * 1000, up.paperingMax, up.paperingTerm * 1000);

    // 6. network framework + two IOCP thread pools
    NETWORK_CONFIG net{};
    if (!cfg.GetNetworkConfig(net)) { LogErrorA("Failed in loading the network config."); return -1; }
    NetworkFramework::MakeNetworkFramework();
    IoThreadPool* internal = IoThreadPool::Create(net.maxIocpThreads, net.maxThreads);
    IoThreadPool* external = IoThreadPool::Create(net.maxIocpThreadsExternal, net.maxThreadsExternal);
    if (!internal || !external) { LogErrorA("Failed to create the IO thread pool."); return -1; }

    // 7. minidump
    MINIDUMP_CONFIG md{};
    cfg.GetMinidumpConfig(md);
    LogInfoA("DumpLevel [%s]",
            md.dumpLevel == DUMP_LEVEL_LIGHT ? "LIGHT" : md.dumpLevel == DUMP_LEVEL_MEDIUM ? "MEDIUM" : "HEAVY");

    // 8. chat server list
    ChatServerList_Initialize();   // logs "Chat Server List[...]"; real impl in src/monitor

    // boot-time config dump (original: PrintConfiguration, REPORT_framework.md §2 step 4)
    LogInfoA("Network: maxIocpThreads=%d maxThreads=%d maxIocpThreadsExternal=%d maxThreadsExternal=%d",
             net.maxIocpThreads, net.maxThreads, net.maxIocpThreadsExternal, net.maxThreadsExternal);
    LogInfoA("Log: level=%d console=%s file=%s dir=%s period=%u",
             (int)logCfg.level, logCfg.consoleLog ? "true" : "false",
             logCfg.fileLog ? "true" : "false", logCfg.logFileDirectory, logCfg.logFilePeriod);

    // 9. auxiliary clients, each gated by its config toggle
    NP_AUTHENTICATION_CONFIG np{};
    cfg.GetNpAuthenticationConfig(np);
    if (np.webGate.enable)
        WebGateClient::CreateClients(internal, np.webGate.connectSessionCount);

    VOICE_CHAT_CONFIG vc{};
    cfg.GetVoiceChatConfig(vc);
    if (vc.enable)
        RelayClientAgent::CreateRelayClients(internal, net.maxIocpThreadsExternal);
    else
        LogNoticeA("Voice chatting [DISABLED]");

    TENCENT_EXTENTION_CONFIG te{};
    cfg.GetTencentExtConfig(te);
    if (te.enable) { UicClient::CreateClient(); TLogClient::CreateClient(internal); }
    else LogNoticeA("Tencent Extention [DISABLED]");

    // spam reporting (USER_SPAM_REPORTING) + open-channel spammer protect
    USER_SPAM_REPORTING_CONFIG us{};
    cfg.GetUserSpamReportingConfig(us);
    OPEN_CHANNEL_SPAMMER_PROTECT_CONFIG sp{};
    cfg.GetOpenChannelSpammerProtectConfig(sp);
    LogNoticeA("OpenChannelSpammerProtect [%s]", sp.enable ? "ENABLED" : "DISABLED");
    if (us.enable) SpamReport_Start(us);
    else LogNoticeA("User Spam Report [DISABLED]");

    // 10. the singleton app object, then framework init + start
    g_chatServer = new ChatServer(*external, *internal);
    // client packet handler init (TwoFish key, papering rules) — the original
    // runs this inside ChatServer::Initialize (rva 0xED800 region).
    ChattingPacketParserHandler::GetInstance().Init();
    if (ServerFramework::Init(cfg) != 0) return -1;
    if (ServerFramework::StartServer() != 0)
    {
        LogErrorA("Failed to start the server.");
        LogClient::StopService();
        return -1;
    }
    LogInfoA("ChannelChattingServer Initialize Finished");
    return 0;
}

void ChatServer::Finialize()
{
    ServerFramework::StopServer();
    delete g_chatServer;
    g_chatServer = nullptr;
    LogShutdown();
}

void ChatServer::service_main(int argc, char* argv[])
{
    Initialize(argc, argv);
    ServerFramework::MainLoop(1000);
    Finialize();
}

unsigned long ChatServer::service_handler(unsigned long controlType, unsigned long, void*, void*)
{
    LogInfoA("service_handler() ControlType:%lu", controlType);
    if (controlType == 1 /* SERVICE_CONTROL_STOP */) g_serviceStop = true;
    return 0;
}
