// ============================================================================
// framework/Session.cpp — ServerSession / ServerNodeHandler / timeout dispatch.
// REPORT_framework.md §4.7, §4.11, §4.12 (rvas 0xEEA0, 0xC910, 0x327D0, ...).
// ============================================================================
#include "Session.h"

// ---------------------------------------------------------------------------
// TimeoutManagerHandlerTemplate<ServerSession>::TimeoutHandler (rva 0xEEA0)
// ---------------------------------------------------------------------------
void SessionTimeoutHandler::TimeoutHandler(TimeoutManager* manager, Timeout* timeout)
{
    ServerSession* s = timeout ? timeout->Convert<ServerSession>() : nullptr;
    if (!s || s->timeoutManager_ != manager) return;
    s->DetachTimeout();
    s->Retain();
    s->Disconnect();   // app override sends S2C_KICK (ServerSession::Disconnect, 0x103F50)
    s->Release();
}

// ---------------------------------------------------------------------------
// ServerSession
// ---------------------------------------------------------------------------
ServerSession::ServerSession(TcpSession* ts, PacketParser* parser)
    : timeoutManager_(nullptr), timeoutTimeStamp_(0), prevTimeout_(nullptr), nextTimeout_(nullptr),
      m_refCount(0), m_session(ts), m_parser(nullptr)
{
    memset(_pad0x14, 0, sizeof(_pad0x14));
    memset(_refBase, 0, sizeof(_refBase));
    m_parser.Reset(parser);
    if (parser) parser->SetAppData(this);

    gameServerID = 0;
    memset(&uuid, 0, sizeof(uuid));
    memset(chatName, 0, sizeof(chatName));
    memset(playncName, 0, sizeof(playncName));
    memset(gameName, 0, sizeof(gameName));
    gameID = 0;
    memset(_pad0x1f2, 0, sizeof(_pad0x1f2));
    loginMsgIndex = 0;
    race = 0;
    chattingAvailable = 0;
    clientType = 0;
    memset(_pad0x202, 0, sizeof(_pad0x202));
    createdTick = GetTickCount();
    loginSeq = 0;
    logged = false;
    memset(_pad0x20d, 0, sizeof(_pad0x20d));
    seed = 0;
    penaltyCount = 0;
    countStartTick = 0;
    arrivedPacket = 0;
    lastChatTime = 0;
    blockedTime = 0;
    availableCount = 0;
    memset(_pad0x225, 0, sizeof(_pad0x225));
    channelLockIndex = 0;
    memset(_pad0x22c, 0, sizeof(_pad0x22c));
    memset(channel, 0, sizeof(channel));
    memset(m_guildChannelCreateReq, 0, sizeof(m_guildChannelCreateReq));
    memset(m_guildChannelJoinReq, 0, sizeof(m_guildChannelJoinReq));
}

ServerSession::~ServerSession()
{
    // m_parser is released by AutoDestroyWrapper<PacketParser>::~.
}

void ServerSession::Retain()
{
    InterlockedIncrement((volatile LONG*)&m_refCount);
}

void ServerSession::Release()
{
    if (InterlockedDecrement((volatile LONG*)&m_refCount) == 0) delete this;
}

int ServerSession::ParseData(char* data, int len)
{
    // SessionTemplate<ServerSession>::ParseData (rva 0x32390)
    PacketParser* p = m_parser.Get();
    return p ? p->ParseData(data, len) : -1;
}

void ServerSession::Disconnect()
{
    // SessionTemplate::Disconnect (rva 0x4F870): delegate to the TcpSession.
    if (m_session) m_session->Disconnect();
}

bool ServerSession::AttachTimeout(TimeoutManager* mgr)
{
    if (!mgr) return false;
    return mgr->AttachTimeout(GetTimeout()) == 0;
}

bool ServerSession::DetachTimeout()
{
    if (!timeoutManager_) return false;
    return timeoutManager_->DetachTimeout(GetTimeout()) == 0;
}

bool ServerSession::UpdateTimeout()
{
    if (!timeoutManager_) return false;
    return timeoutManager_->UpdateTimeout(GetTimeout()) == 0;
}

bool ServerSession::IsTimedOut(unsigned long period) const
{
    return (DWORD)(GetTickCount() - timeoutTimeStamp_) > period;
}

void ServerSession::PacketHandler(PacketParser* parser, Packet* packet)
{
    // PacketParserHandlerTemplate<ServerSession>::PacketHandler (rva 0x327D0, L50438).
    AutoReleaseWrapper<Packet> guard(packet);
    ServerSession* s = parser ? static_cast<ServerSession*>(parser->GetAppData()) : nullptr;
    if (!s) return;
    s->Retain();
    s->ProcessPacket(packet->GetPacketBuffer(), packet->GetPacketLength());
    s->Release();
}

// ---------------------------------------------------------------------------
// ServerNodeHandler (TcpNodeHandlerServerTemplate equivalent)
// ---------------------------------------------------------------------------
ServerSession* ServerNodeHandler::CreateSession(TcpSession* ts, PacketParser* parser)
{
    return new (std::nothrow) ServerSession(ts, parser);
}

void ServerNodeHandler::PacketHandler(PacketParser* parser, Packet* packet)
{
    ServerSession* s = parser ? static_cast<ServerSession*>(parser->GetAppData()) : nullptr;
    if (s) s->PacketHandler(parser, packet);
    else if (packet) packet->Release();
}

void ServerNodeHandler::ConnectTcpSessionHandler(TcpNode*, TcpSession* ts, int result)
{
    // rva 0xC910 (L11886).
    if (!ts || result == 0) return;
    PacketParser* parser = PacketParser::Create(2, m_parserHandler ? m_parserHandler : this, m_pool);
    if (!parser) { ts->Disconnect(); return; }
    ServerSession* s = CreateSession(ts, parser);
    if (!s) { parser->Destroy(); ts->Disconnect(); return; }
    s->Retain();
    ts->SetAppData(s);
    if (m_timeouts) m_timeouts->AttachTimeout(s->GetTimeout());
    s->OnConnect();
}

void ServerNodeHandler::DisconnectTcpSessionHandler(TcpNode*, TcpSession* ts)
{
    // rva 0xCA40 (L11961).
    if (!ts) return;
    ServerSession* s = static_cast<ServerSession*>(ts->GetAppData());
    if (!s) return;
    ts->SetAppData(nullptr);
    if (m_timeouts) m_timeouts->DetachTimeout(s->GetTimeout());
    s->OnDisconnect();
    OnDisconnectSession(s);
    s->Release();
}

void ServerNodeHandler::ReceiveDataHandler(TcpNode*, TcpSession* ts, char* data, int len)
{
    // rva 0xCB20 (L12014): touch timeout, parse; any non-zero result disconnects.
    if (!ts) return;
    ServerSession* s = static_cast<ServerSession*>(ts->GetAppData());
    if (!s) return;
    if (m_timeouts) m_timeouts->UpdateTimeout(s->GetTimeout());
    s->OnReceive(data, len);
    if (s->ParseData(data, len) != 0) s->Disconnect();
}

void ServerNodeHandler::SendPacketHandler(TcpNode*, TcpSession*, Packet* packet, int result)
{
    // rva 0xCBE0 (L12064): AutoReleaseWrapper<Packet> releases the transferred
    // reference whether the send succeeded or the queue was flushed on disconnect.
    (void)result;
    if (packet) packet->Release();
}

void ServerNodeHandler::UpdateTimeout(TcpSession* ts)
{
    // rva 0xCCB0 (L12117).
    if (!ts) return;
    ServerSession* s = static_cast<ServerSession*>(ts->GetAppData());
    if (s && m_timeouts) m_timeouts->UpdateTimeout(s->GetTimeout());
}

void ServerNodeHandler::DestroyTcpNodeHandler(TcpNode*)
{
}
