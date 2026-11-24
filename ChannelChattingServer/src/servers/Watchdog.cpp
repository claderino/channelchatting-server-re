// ============================================================================
// servers/Watchdog.cpp — passive runtime-statistics responder (report §5).
//
// M2A_GET_RUN_TIME_INFO (0x0803) -> A2M_GET_RUN_TIME_INFO_RESULT (same type id).
// Error path: result=0xFFFF, msgIndex left 0, info.alloc(0).  Success path:
// 11 u32 counters in the order documented at REPORT_interserver.md:1072-1081.
// subWCRev is the build revision constant (1.0.0.37 -> 37).
//
// EXTERN DEPENDENCIES (declared locally): SessionMng / CriticalSection /
// ChannelMng / ChattingPacketParserHandler / RelayClientAgent stat getters.
// ============================================================================
#include "Servers.h"
#include "../protocol/Packets.h"
#include "../util/Log.h"

namespace WatchdogInterop
{
    extern int           GetSessionSize();
    extern int           GetSessionObjectCount();
    extern unsigned long GetCriticalSectionLockGlobal();   // CriticalSection::nLockGlobal
    extern int           GetChannelSize();
    extern unsigned int  GetChannelCreated();
    extern unsigned int  GetChannelDestroyed();
    extern unsigned int  GetChannelChatting();
    extern unsigned int  GetProcessedPackets();            // ChattingPacketParserHandler
    extern void          GetRoomIndex(unsigned& a, unsigned& b, unsigned& c);  // RelayClientAgent
}

namespace {
    static Watchdog* g_watchdog = nullptr;
    static const uint32_t s_svnRev = 37;   // build revision (1.0.0.37)
}

Watchdog::Watchdog(uint16_t port, int32_t maxSessions, int32_t recvBuf, int32_t sendBuf)
    : ListenerServer(port, maxSessions, recvBuf, sendBuf)
{
    g_watchdog = this;
    m_timeoutMs = 7200000;                 // 2 h, report §5.1
    LogInfoA("Watchdog::NEW succeeded");
}

Watchdog::~Watchdog() { if (g_watchdog == this) g_watchdog = nullptr; }

Watchdog* Watchdog::GetInstance() { return g_watchdog; }

void Watchdog::OnConnected(ServerConnection* c)
{
    c->appData = new WatchdogSession(c);
}

void Watchdog::OnDisconnected(ServerConnection* c)
{
    delete static_cast<WatchdogSession*>(c->appData);
    c->appData = nullptr;
}

void Watchdog::OnFrame(ServerConnection* c, const unsigned char* buf, int len)
{
    (void)len;
    auto* s = static_cast<WatchdogSession*>(c->appData);
    if (!s) return;
    if ((int16_t)((uint16_t)buf[2] | ((uint16_t)buf[3] << 8)) != 0x0803) return;  // only this type

    WritePacket_A2M_GET_RUN_TIME_INFO_RESULT res;
    ReadPacket_M2A_GET_RUN_TIME_INFO req;
    if (!req.Read(buf))
    {
        LogWriteW(LOG_LEVEL_WARNING, L"ReadPacket_M2A_GET_RUN_TIME_INFO::Read failed.");
        res.result = 0xFFFF;
        res.info.alloc(0);
        if (!SendPacket(c, res))
            LogWriteW(LOG_LEVEL_WARNING, L"Sending WritePacket_A2M_GET_RUN_TIME_INFO_RESULT failed.");
        return;
    }

    unsigned roomA = 0, roomB = 0, roomC = 0;
    WatchdogInterop::GetRoomIndex(roomA, roomB, roomC);

    res.msgIndex  = req.msgIndex;
    res.result    = 0;
    res.subWCRev  = s_svnRev;
    res.tickCount = GetTickCount();
    res.time      = (int64_t)_time64(nullptr);
    res.info.alloc(11);
    res.info[0].value  = (uint32_t)WatchdogInterop::GetSessionSize();
    res.info[1].value  = (uint32_t)WatchdogInterop::GetSessionObjectCount();
    res.info[2].value  = (uint32_t)WatchdogInterop::GetCriticalSectionLockGlobal();
    res.info[3].value  = (uint32_t)WatchdogInterop::GetChannelSize();
    res.info[4].value  = WatchdogInterop::GetChannelCreated();
    res.info[5].value  = WatchdogInterop::GetChannelDestroyed();
    res.info[6].value  = WatchdogInterop::GetChannelChatting();
    res.info[7].value  = WatchdogInterop::GetProcessedPackets();
    res.info[8].value  = roomA;
    res.info[9].value  = roomB;
    res.info[10].value = roomC;

    if (!SendPacket(c, res))
        LogWriteW(LOG_LEVEL_WARNING, L"Sending WritePacket_A2M_GET_RUN_TIME_INFO_RESULT failed.");
}
