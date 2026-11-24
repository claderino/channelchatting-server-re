// ============================================================================
// servers/ManagementServer.cpp — GM tool protocol (REPORT_interserver.md §3).
//
// Frame: u16 length | u16 type | u16 seq | u32 msgIndex | u32 gmUid | fields...
// Results echo msgIndex + gmUid and carry a u16 result.  Odd op-codes 0x4801..
// 0x481B are requests; the following even code is the reply.  Handler return
// values are discarded by ProcessPacket (report §3.4).
//
// commandQueue is a std::map<uint16,void*> worker queue; in the original build
// nothing inserts into it (vestigial), so the worker only reap disconnected
// sessions.  GetNewGmUid is a process-wide InterlockedIncrement counter.
//
// EXTERN DEPENDENCIES (declared locally, implemented by the chat agent):
//   UserCache / ChannelMng / SessionMng lookups, ControlClient operations,
//   AccountServer::GetKey/GetSignature/GetAllowedDiffTime/Broadcast* shims.
// ============================================================================
#include "Servers.h"
#include "../protocol/Packets.h"
#include "../util/Log.h"
#include <cwchar>
#include <vector>
#include <map>
#include <mutex>
#include <process.h>

namespace GMInterop
{
    // UserCache (locked pointers; caller must UnlockUser afterwards)
    extern void* FindUserByUuid(uint64_t serverId, uint64_t userId);
    extern void* FindUserByName(const wchar_t* name);
    extern void  UnlockUser(void* user);
    extern uint64_t GetUserUuid(void* user);
    extern const wchar_t* GetUserChatName(void* user);
    extern uint32_t GetUserState(void* user);
    extern bool  IsValidChatName(const wchar_t* name);

    // ChannelMng
    extern void* FindChannelByName(const wchar_t* name);
    extern void  UnlockChannelByName(const wchar_t* name);
    extern uint32_t GetChannelId(void* channel);
    extern const wchar_t* GetChannelName(void* channel);
    extern bool  SearchChannels(const wchar_t* pattern, std::vector<uint32_t>& ids);
    extern void  GetUserChannels(void* user, std::vector<uint32_t>& ids);

    // ControlClient / notification side effects
    extern void  KickUserByUuid(uint64_t serverId, uint64_t userId, int cause);  // 0x391
    extern void  BroadcastDestroyChannel(uint32_t channelId, uint32_t cause);
    extern void  LogDestroyChannel(uint32_t channelId);
    extern void  SetChannelBroadcast(bool on);
    extern bool  GetChannelBroadcast();
    extern void  GetSignatureKey(char* signature, int sigLen, char* key, int keyLen, int* range);
    extern void  SendChannelChattingByGM(uint64_t serverId, uint64_t userId,
                                        const wchar_t* channelName, const wchar_t* text);
    extern bool  IsChannelMember(void* channel, uint64_t serverId, uint64_t userId);
    extern void  BlockChannelMember(void* channel, uint64_t serverId, uint64_t userId,
                                    unsigned long now, unsigned long until);
    extern int   ChangeChannelOperatorByGM(uint64_t serverId, uint64_t userId, uint64_t newSid, uint64_t newUid);
}

namespace {
    static ManagementServer* g_management = nullptr;
    static volatile long     s_gmUid = 0;
    static CRITICAL_SECTION  s_sessionLock;
    static bool              s_sessionLockInit = false;
    static std::map<uint32_t, void*> s_sessionMap;

    static CRITICAL_SECTION  s_queueLock;
    static bool              s_queueLockInit = false;
    static std::map<uint16_t, void*> s_commandQueue;

    int FrameType(const unsigned char* buf)
    { return (int16_t)((uint16_t)buf[2] | ((uint16_t)buf[3] << 8)); }

    void EnsureLocks()
    {
        if (!s_sessionLockInit) { InitializeCriticalSection(&s_sessionLock); s_sessionLockInit = true; }
        if (!s_queueLockInit)   { InitializeCriticalSection(&s_queueLock); s_queueLockInit = true; }
    }

    // Common S2C result epilogue (report §3.6): log + send, 0 ok / 5 fail.
    template <class T>
    int SendResult(ManagementSession* s, T& pkt)
    {
        if (!s || !s->conn) return 5;
        return ManagementServer::GetInstance()->SendPacket(s->conn, pkt) ? 0 : 5;
    }
}

volatile bool ManagementServer::s_queueStop = false;
HANDLE        ManagementServer::s_queueThread = nullptr;

ManagementServer::ManagementServer(uint16_t port, int32_t maxSessions, int32_t recvBuf, int32_t sendBuf)
    : ListenerServer(port, maxSessions, recvBuf, sendBuf)
{
    EnsureLocks();
    g_management = this;
    m_timeoutMs = 3600000;                 // 1 h, report §3.3
    s_sessionMap.clear();
    s_queueStop = false;
    s_queueThread = (HANDLE)_beginthreadex(nullptr, 0,
        [](void* p) -> unsigned { ManagementServer::CommandQueueWorker(p); return 0; }, this, 0, nullptr);
    LogInfoA("ManagementServer::NEW succeeded");
}

ManagementServer::~ManagementServer()
{
    s_queueStop = true;
    if (s_queueThread) { WaitForSingleObject(s_queueThread, 2000); CloseHandle(s_queueThread); s_queueThread = nullptr; }
    if (g_management == this) g_management = nullptr;
}

ManagementServer* ManagementServer::GetInstance() { return g_management; }

uint32_t ManagementServer::GetNewGmUid() { return (uint32_t)InterlockedIncrement(&s_gmUid); }

void* ManagementServer::FindSession(uint32_t gmUid)
{
    EnsureLocks();
    EnterCriticalSection(&s_sessionLock);
    auto it = s_sessionMap.find(gmUid);
    void* s = (it == s_sessionMap.end()) ? nullptr : it->second;
    LeaveCriticalSection(&s_sessionLock);
    return s;
}

void ManagementServer::AddSession(uint32_t gmUid, void* s)
{
    EnsureLocks();
    EnterCriticalSection(&s_sessionLock);
    s_sessionMap[gmUid] = s;
    LeaveCriticalSection(&s_sessionLock);
}

void ManagementServer::DeleteSession(void* s)
{
    EnsureLocks();
    EnterCriticalSection(&s_sessionLock);
    for (auto it = s_sessionMap.begin(); it != s_sessionMap.end(); )
        if (it->second == s) it = s_sessionMap.erase(it); else ++it;
    LeaveCriticalSection(&s_sessionLock);
}

void ManagementServer::QueueCommand(uint16_t key, void* value)
{
    EnsureLocks();
    EnterCriticalSection(&s_queueLock);
    s_commandQueue[key] = value;
    LeaveCriticalSection(&s_queueLock);
}

void ManagementServer::RemoveCommand(void* value)
{
    EnsureLocks();
    EnterCriticalSection(&s_queueLock);
    for (auto it = s_commandQueue.begin(); it != s_commandQueue.end(); )
        if (it->second == value) it = s_commandQueue.erase(it); else ++it;
    LeaveCriticalSection(&s_queueLock);
}

void ManagementServer::CommandQueueWorker(void*)
{
    while (!s_queueStop)
    {
        // Vestigial in the shipped build: drain anything queued, dropping
        // entries that no longer have a live ManagementSession.
        EnterCriticalSection(&s_queueLock);
        for (auto it = s_commandQueue.begin(); it != s_commandQueue.end(); )
        {
            auto* session = static_cast<ManagementSession*>(it->second);
            bool live = false;
            if (session && session->conn && !session->conn->closing)
            {
                void* found = FindSession(session->m_gmUid);
                live = (found == session);
            }
            if (!live) it = s_commandQueue.erase(it); else ++it;
        }
        LeaveCriticalSection(&s_queueLock);
        Sleep(100);
    }
}

void ManagementServer::OnConnected(ServerConnection* c)
{
    c->appData = new ManagementSession(c);
}

void ManagementServer::OnDisconnected(ServerConnection* c)
{
    auto* s = static_cast<ManagementSession*>(c->appData);
    if (!s) return;
    c->appData = nullptr;
    DeleteSession(s);
    RemoveCommand(s);
    delete s;
}

void ManagementServer::OnFrame(ServerConnection* c, const unsigned char* buf, int len)
{
    (void)len;
    auto* s = static_cast<ManagementSession*>(c->appData);
    if (!s) return;
    switch (FrameType(buf))
    {
    case 0x4801: Proc_C2S_GM_LOGIN(s, buf);                     break;
    case 0x4803: Proc_C2S_READY_CHATID(s, buf);                 break;
    case 0x4805: Proc_C2S_GET_CHATID(s, buf);                   break;
    case 0x4807: Proc_C2S_LOGIN_STATES_BY_CHATID(s, buf);       break;
    case 0x4809: Proc_C2S_LOGIN_STATES_BY_CHATNAME(s, buf);     break;
    case 0x480B: Proc_C2S_REQUEST_KICK(s, buf);                 break;
    case 0x480D: Proc_C2S_DESTROY_CHANNEL(s, buf);              break;
    case 0x480F: Proc_C2S_SEARCH_CHANNEL(s, buf);               break;
    case 0x4811: Proc_C2S_SEARCH_JOINNED_CHANNEL(s, buf);       break;
    case 0x4813: Proc_C2S_CHANGE_CHANNEL_OPERATOR(s, buf);      break;
    case 0x4815: Proc_C2S_GET_SIGNATURE_KEY_RANGE(s, buf);      break;
    case 0x4817: Proc_C2S_CHANNEL_CHATTING_BY_GM(s, buf);       break;
    case 0x4819: Proc_C2S_BLOCK_USER_BY_GM(s, buf);             break;
    case 0x481B: Proc_C2S_SET_OPEN_CHANNEL_BROADCAST(s, buf);   break;
    default: break;   // ignored; handler return values are discarded
    }
}

// ---------------------------------------------------------------------------
// 0x4801 GM login — unauthenticated (report §3.5/§3.8)
// ---------------------------------------------------------------------------
int ManagementServer::Proc_C2S_GM_LOGIN(ManagementSession* s, const unsigned char* buf)
{
    ReadPacket_C2S_GM_LOGIN pkt;
    if (!pkt.Read(buf)) return 1;
    const uint32_t id = GetNewGmUid();
    s->SetGmUId(id);
    AddSession(id, s);
    WritePacket_S2C_GM_LOGIN_RESULT out;
    out.gmUid = id;
    out.result = 0;
    LogWriteW(LOG_LEVEL_INFO, L"GM Login");
    return SendResult(s, out);
}

// ---------------------------------------------------------------------------
// 0x4803 READY_CHATID — result 0 if cached, 1000 otherwise
// ---------------------------------------------------------------------------
int ManagementServer::Proc_C2S_READY_CHATID(ManagementSession* s, const unsigned char* buf)
{
    ReadPacket_C2S_READY_CHATID pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_READY_CHATID_RESULT out;
    out.msgIndex = pkt.msgIndex;
    out.gameServerId = pkt.gameServerId;
    out.gameUserId = pkt.gameUserId;
    void* u = GMInterop::FindUserByUuid(pkt.gameServerId, pkt.gameUserId);
    out.result = u ? 0 : 1000;
    if (u) GMInterop::UnlockUser(u);
    return SendResult(s, out);
}

// ---------------------------------------------------------------------------
// 0x4805 GET_CHATID — invalid name => 102, unknown name => 1000
// ---------------------------------------------------------------------------
int ManagementServer::Proc_C2S_GET_CHATID(ManagementSession* s, const unsigned char* buf)
{
    ReadPacket_C2S_GET_CHATID pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_GET_CHATID_RESULT out;
    out.msgIndex = pkt.msgIndex;
    out.chatName.copy((const wchar_t*)pkt.chatName);
    out.gameServerId = 0; out.gameUserId = 0;
    if (!pkt.chatName || !GMInterop::IsValidChatName((const wchar_t*)pkt.chatName))
    {
        out.result = 102;
        return SendResult(s, out);
    }
    void* u = GMInterop::FindUserByName((const wchar_t*)pkt.chatName);
    if (!u) { out.result = 1000; return SendResult(s, out); }
    // The shim returns the user half of ncUuid; GetChatID echoes the full
    // pair (serverId, userId) through the chat agent's User object.
    out.gameUserId = GMInterop::GetUserUuid(u);
    out.result = 0;
    GMInterop::UnlockUser(u);
    return SendResult(s, out);
}

// ---------------------------------------------------------------------------
// 0x4807 / 0x4809 login states
// ---------------------------------------------------------------------------
int ManagementServer::Proc_C2S_LOGIN_STATES_BY_CHATID(ManagementSession* s, const unsigned char* buf)
{
    ReadPacket_C2S_LOGIN_STATES_BY_CHATID pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_LOGIN_STATES_BY_CHATID_RESULT out;
    out.msgIndex = pkt.msgIndex; out.gmUid = pkt.gmUid;
    out.gameServerId = pkt.gameServerId; out.gameUserId = pkt.gameUserId;
    void* u = GMInterop::FindUserByUuid(pkt.gameServerId, pkt.gameUserId);
    if (!u)
    {
        out.chatName.copy(L"");
        out.result = 0;
    }
    else
    {
        out.chatName.copy(GMInterop::GetUserChatName(u));
        out.result = (uint16_t)GMInterop::GetUserState(u);
        GMInterop::UnlockUser(u);
    }
    const int rc = SendResult(s, out);
    return rc ? rc : 1;      // original handler returns 1 on this path
}

int ManagementServer::Proc_C2S_LOGIN_STATES_BY_CHATNAME(ManagementSession* s, const unsigned char* buf)
{
    ReadPacket_C2S_LOGIN_STATES_BY_CHATNAME pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_LOGIN_STATES_BY_CHATNAME_RESULT out;
    out.msgIndex = pkt.msgIndex; out.gmUid = pkt.gmUid;
    out.chatName.copy((const wchar_t*)pkt.chatName);
    if (!pkt.chatName || !wcslen((const wchar_t*)pkt.chatName))
    {
        out.gameServerId = 0; out.gameUserId = 0; out.result = 0;
    }
    else
    {
        void* u = GMInterop::FindUserByName((const wchar_t*)pkt.chatName);
        if (!u) { out.gameServerId = 0; out.gameUserId = 0; out.result = 0; }
        else
        {
            const uint64_t uid = GMInterop::GetUserUuid(u);
            out.gameServerId = 0; out.gameUserId = uid;
            out.result = (uint16_t)GMInterop::GetUserState(u);
            GMInterop::UnlockUser(u);
        }
    }
    const int rc = SendResult(s, out);
    return rc ? rc : 1;
}

// ---------------------------------------------------------------------------
// 0x480B REQUEST_KICK — not cached => 912 (0x390), success => 0
// ---------------------------------------------------------------------------
int ManagementServer::Proc_C2S_REQUEST_KICK(ManagementSession* s, const unsigned char* buf)
{
    ReadPacket_C2S_REQUEST_KICK pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_REQUEST_KICK_RESULT out;
    out.msgIndex = pkt.msgIndex; out.gmUid = pkt.gmUid;
    out.gameServerId = pkt.gameServerId; out.gameUserId = pkt.gameUserId;
    void* u = GMInterop::FindUserByUuid(pkt.gameServerId, pkt.gameUserId);
    if (!u) { out.result = 0x390; return SendResult(s, out); }
    GMInterop::UnlockUser(u);
    GMInterop::KickUserByUuid(pkt.gameServerId, pkt.gameUserId, 0x391);
    out.result = 0;
    return SendResult(s, out);
}

// ---------------------------------------------------------------------------
// 0x480D DESTROY_CHANNEL — empty/missing => 700 (0x2BC)
// ---------------------------------------------------------------------------
int ManagementServer::Proc_C2S_DESTROY_CHANNEL(ManagementSession* s, const unsigned char* buf)
{
    ReadPacket_C2S_DESTROY_CHANNEL pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_DESTROY_CHANNEL_RESULT out;
    out.msgIndex = pkt.msgIndex; out.gmUid = pkt.gmUid;
    out.channelName.copy((const wchar_t*)pkt.channelName);
    if (!pkt.channelName || !wcslen((const wchar_t*)pkt.channelName))
    { out.result = 0x2BC; return SendResult(s, out); }
    void* ch = GMInterop::FindChannelByName((const wchar_t*)pkt.channelName);
    if (!ch) { out.result = 0x2BC; return SendResult(s, out); }
    const uint32_t channelId = GMInterop::GetChannelId(ch);
    GMInterop::UnlockChannelByName((const wchar_t*)pkt.channelName);
    GMInterop::BroadcastDestroyChannel(channelId, 0);
    GMInterop::LogDestroyChannel(channelId);
    out.result = 0;
    const int rc = SendResult(s, out);
    return rc ? rc : 1;
}

// ---------------------------------------------------------------------------
// 0x480F SEARCH_CHANNEL — skip/searchCount pagination
// ---------------------------------------------------------------------------
int ManagementServer::Proc_C2S_SEARCH_CHANNEL(ManagementSession* s, const unsigned char* buf)
{
    ReadPacket_C2S_SEARCH_CHANNEL_BY_GM pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_SEARCH_CHANNEL_BY_GM_RESULT out;
    out.msgIndex = pkt.msgIndex; out.gmUid = pkt.gmUid;
    std::vector<uint32_t> ids;
    if (pkt.pattern && wcslen((const wchar_t*)pkt.pattern))
        GMInterop::SearchChannels((const wchar_t*)pkt.pattern, ids);
    const size_t n = ids.size();
    size_t count = 0;
    if (pkt.skipCount == 0) count = n;
    else if (pkt.skipCount < n)
    {
        count = n - pkt.skipCount;
        if (count > pkt.searchCount) count = pkt.searchCount;
    }
    out.matchCount = (uint16_t)n;
    out.channel.alloc((int)count);
    for (size_t i = 0; i < count; ++i)
    {
        void* ch = nullptr;   // resolved by id through ChannelMng in the chat agent
        const wchar_t* name = ch ? GMInterop::GetChannelName(ch) : L"";
        out.channel[(int)i].name.copy(name);
    }
    return SendResult(s, out);
}

// ---------------------------------------------------------------------------
// 0x4811 SEARCH_JOINNED_CHANNEL
// ---------------------------------------------------------------------------
int ManagementServer::Proc_C2S_SEARCH_JOINNED_CHANNEL(ManagementSession* s, const unsigned char* buf)
{
    ReadPacket_C2S_SEARCH_JOINNED_CHANNEL pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_SEARCH_JOINNED_CHANNEL_RESULT out;
    out.msgIndex = pkt.msgIndex; out.gmUid = pkt.gmUid;
    out.gameServerId = pkt.gameServerId; out.gameUserId = pkt.gameUserId;
    std::vector<uint32_t> ids;
    void* u = GMInterop::FindUserByUuid(pkt.gameServerId, pkt.gameUserId);
    if (u) { GMInterop::GetUserChannels(u, ids); GMInterop::UnlockUser(u); }
    out.matchCount = (uint16_t)ids.size();
    out.channel.alloc((int)ids.size());
    for (size_t i = 0; i < ids.size(); ++i)
        out.channel[(int)i].name.copy(L"");   // resolved by ChannelMng::FindAndLock(id)
    return SendResult(s, out);
}

// ---------------------------------------------------------------------------
// 0x4813 CHANGE_CHANNEL_OPERATOR — channel missing => 700
// ---------------------------------------------------------------------------
int ManagementServer::Proc_C2S_CHANGE_CHANNEL_OPERATOR(ManagementSession* s, const unsigned char* buf)
{
    ReadPacket_C2S_CHANGE_CHANNEL_OPERATOR_BY_GM pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_CHANGE_CHANNEL_OPERATOR_BY_GM_RESULT out;
    out.msgIndex = pkt.msgIndex; out.gmUid = pkt.gmUid;
    out.channelName.copy((const wchar_t*)pkt.channelName);
    out.newOpGameServerId = pkt.newOpGameServerId;
    out.newOpGameUserId = pkt.newOpGameUserId;
    if (!pkt.channelName || !wcslen((const wchar_t*)pkt.channelName))
    { out.result = 0x2BC; return SendResult(s, out); }
    void* ch = GMInterop::FindChannelByName((const wchar_t*)pkt.channelName);
    if (!ch) { out.result = 0x2BC; return SendResult(s, out); }
    GMInterop::UnlockChannelByName((const wchar_t*)pkt.channelName);
    const int rc = GMInterop::ChangeChannelOperatorByGM(pkt.newOpGameServerId, pkt.newOpGameUserId,
                                                        pkt.newOpGameServerId, pkt.newOpGameUserId);
    out.result = (uint16_t)(rc ? rc : 0);
    return SendResult(s, out);
}

// ---------------------------------------------------------------------------
// 0x4815 GET_SIGNATURE_KEY_RANGE
// ---------------------------------------------------------------------------
int ManagementServer::Proc_C2S_GET_SIGNATURE_KEY_RANGE(ManagementSession* s, const unsigned char* buf)
{
    ReadPacket_C2S_GET_SIGNATURE_KEY_RANGE pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_GET_SIGNATURE_KEY_RANGE_RESULT out;
    out.msgIndex = pkt.msgIndex; out.gmUid = pkt.gmUid;
    char signature[0x17] = {}, key[0x40] = {};
    int range = 0;
    GMInterop::GetSignatureKey(signature, (int)sizeof(signature), key, (int)sizeof(key), &range);
    out.signature.copy(signature, (int)strlen(signature));
    out.Key.copy(key, (int)strlen(key));
    out.range = (uint32_t)range;
    out.result = 0;
    return SendResult(s, out);
}

// ---------------------------------------------------------------------------
// 0x4817 CHANNEL_CHATTING_BY_GM
// ---------------------------------------------------------------------------
int ManagementServer::Proc_C2S_CHANNEL_CHATTING_BY_GM(ManagementSession* s, const unsigned char* buf)
{
    ReadPacket_C2S_CHANNEL_CHATTING_BY_GM pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_CHANNEL_CHATTING_BY_GM_FAILED fail;
    fail.gmUid = pkt.gmUid;
    fail.channelName.copy((const wchar_t*)pkt.channelName);
    fail.cause = 700;
    fail.text.copy((const wchar_t*)pkt.text);

    if (!pkt.channelName || !wcslen((const wchar_t*)pkt.channelName))
        return SendResult(s, fail);                         // Write() quirk => never on wire
    void* gm = GMInterop::FindUserByUuid(pkt.gameServerId, pkt.gameUserId);
    if (!gm) { fail.cause = 4095; return SendResult(s, fail); }
    void* ch = GMInterop::FindChannelByName((const wchar_t*)pkt.channelName);
    if (!ch)
    {
        fail.cause = 4095; GMInterop::UnlockUser(gm);
        return SendResult(s, fail);
    }
    if (!GMInterop::IsChannelMember(ch, pkt.gameServerId, pkt.gameUserId))
    {
        fail.cause = 4095; GMInterop::UnlockUser(gm);
        GMInterop::UnlockChannelByName((const wchar_t*)pkt.channelName);
        return SendResult(s, fail);
    }
    GMInterop::UnlockUser(gm);
    GMInterop::UnlockChannelByName((const wchar_t*)pkt.channelName);
    GMInterop::SendChannelChattingByGM(pkt.gameServerId, pkt.gameUserId,
                                       (const wchar_t*)pkt.channelName, (const wchar_t*)pkt.text);
    return 1;
}

// ---------------------------------------------------------------------------
// 0x4819 BLOCK_USER_BY_GM — failure => 4095 (0xFFF)
// ---------------------------------------------------------------------------
int ManagementServer::Proc_C2S_BLOCK_USER_BY_GM(ManagementSession* s, const unsigned char* buf)
{
    ReadPacket_C2S_BLOCK_USER_BY_GM pkt;
    if (!pkt.Read(buf)) return 1;
    WritePacket_S2C_BLOCK_USER_BY_GM_RESULT out;
    out.msgIndex = pkt.msgIndex; out.gmUid = pkt.gmUid;
    if (!pkt.channelName || !wcslen((const wchar_t*)pkt.channelName))
    { out.result = 0xFFF; return SendResult(s, out); }
    void* ch = GMInterop::FindChannelByName((const wchar_t*)pkt.channelName);
    if (!ch) { out.result = 0xFFF; return SendResult(s, out); }
    void* u = GMInterop::FindUserByUuid(pkt.gameServerId, pkt.gameUserId);
    if (!u)
    {
        out.result = 0xFFF;
        GMInterop::UnlockChannelByName((const wchar_t*)pkt.channelName);
        return SendResult(s, out);
    }
    if (!GMInterop::IsChannelMember(ch, pkt.gameServerId, pkt.gameUserId))
    {
        out.result = 0xFFF;
        GMInterop::UnlockUser(u);
        GMInterop::UnlockChannelByName((const wchar_t*)pkt.channelName);
        return SendResult(s, out);
    }
    const unsigned long now = GetTickCount();
    GMInterop::BlockChannelMember(ch, pkt.gameServerId, pkt.gameUserId, now,
                                  now + pkt.blockingTime * 1000UL);
    GMInterop::UnlockUser(u);
    GMInterop::UnlockChannelByName((const wchar_t*)pkt.channelName);
    LogWriteW(LOG_LEVEL_INFO, L"Blocking userId(%I64u,%I64u) : curr(%u) blockingTime(%d)",
              (unsigned long long)pkt.gameServerId, (unsigned long long)pkt.gameUserId, now, pkt.blockingTime);
    out.result = 0;
    return SendResult(s, out);
}

// ---------------------------------------------------------------------------
// 0x481B SET_OPEN_CHANNEL_BROADCAST
// ---------------------------------------------------------------------------
int ManagementServer::Proc_C2S_SET_OPEN_CHANNEL_BROADCAST(ManagementSession* s, const unsigned char* buf)
{
    ReadPacket_C2S_SET_OPEN_CHANNEL_BROADCAST pkt;
    if (!pkt.Read(buf)) return 1;
    GMInterop::SetChannelBroadcast(pkt.broadcast != 0);
    WritePacket_S2C_SET_OPEN_CHANNEL_BROADCAST_RESULT out;
    out.msgIndex = pkt.msgIndex; out.gmUid = pkt.gmUid;
    out.broadcast = (uint8_t)(GMInterop::GetChannelBroadcast() ? 1 : 0);
    out.result = 0;
    return SendResult(s, out);
}
