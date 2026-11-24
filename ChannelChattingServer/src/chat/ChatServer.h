// ============================================================================
// ChatServer.h — the reconstructed application object.
//
// Layout mirrors the original (PDB, sizeof=0x3D8):
//   +0x0000 ServerFramework base            (128 bytes)
//   +0x0080 AutoDestroyWrapper<IoThreadPool>& m_ioThreadPool_external
//   +0x0088 AutoDestroyWrapper<IoThreadPool>& m_ioThreadPool_internal
//   +0x0090 UserCache          userCache
//   +0x0100 SessionMng         sessionMng
//   +0x0170 LoginReqSessionMng  loginReqsessionMng
//   +0x01D8 Directory          directory
//   +0x0240 ChannelMng         channelMng
// ============================================================================
#pragma once
#include <cstdint>
#include "../framework/ServerFramework.h"
#include "Registries.h"

class ChatServer : public ServerFramework
{
public:
    ChatServer(IoThreadPool& ioThreadPoolExternal, IoThreadPool& ioThreadPoolInternal);
    ~ChatServer() override;

    // ServerFramework overrides
    IConnection* MakeConnectionObject(int connectionId) override;
    void         KeepAlive() override;

    // Boot / service entry points (names preserved from the original)
    static int  Initialize(int argc, char* argv[]);
    static void Finialize();
    static void service_main(int argc, char* argv[]);
    static unsigned long service_handler(unsigned long controlType, unsigned long eventType,
                                         void* eventData, void* context);

    UserCache&          userCache;
    SessionMng&         sessionMng;
    LoginReqSessionMng& loginReqsessionMng;
    Directory&          directory;
    ChannelMng&         channelMng;

    static bool gIsC2SEnablePacketLog;   // "Packet Log C2S [DISABLED]"
    static bool gIsS2CEnablePacketLog;   // "Packet Log S2C [DISABLED]"
};

extern ChatServer* g_chatServer;
extern volatile bool g_serviceStop;
