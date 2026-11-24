// ============================================================================
// monitor/ChatServerList.h -- CHAT_SERVER_LIST / dynamic chat-server IP list
// (REPORT_interserver.md §12.4, REPORT_chatlogic.md §5.2).
//
// Original symbols: DownloadIpListFile 0x546A0,
// ChannelChattingServerIpListParser::Parse 0x55990 / NextElement 0x55AD0,
// ChannelChattingServerIpListContainer::Initialize 0x54880 /
// LoadToContainer 0x54A10 / GetServerAddressAndPort 0x54930.
//
// PortType: PORT_TYPE_INGAME=0 -> IngamePort, PORT_TYPE_GATE=1 -> GatePort.
// ============================================================================
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <cstdint>
#include <cwchar>
#include <string>
#include <unordered_map>
#include "../util/Config.h"

class ChannelChattingServerIpListContainer
{
public:
    enum PortType { PORT_TYPE_INGAME = 0, PORT_TYPE_GATE = 1 };

    struct Entry
    {
        std::wstring ip;
        uint32_t ingamePort = 0;
        uint32_t gatePort = 0;
    };

    static ChannelChattingServerIpListContainer& GetInstance();

    // Clears the previous table, optionally downloads from cfg.WEB_SERVER
    // via WinHTTP, then parses cfg.LIST_FILE (XML) into the container.
    bool Initialize(const CHAT_SERVER_LIST_CONFIG& cfg);
    bool Initialize(const wchar_t* file);

    // Original semantics: returns false when the (gameId, gameServerId) pair
    // is absent (caller of 0x402D then answers result 0x334).
    bool GetServerAddressAndPort(uint32_t gameId, uint64_t gameServerId,
                                 wchar_t* ip, int ipCap, uint32_t* port,
                                 int portType) const;

    size_t Size() const;
    void   Clear();
    void   Insert(uint64_t key, const Entry& e);   // used by the file parser

private:
    std::unordered_map<uint64_t, Entry> m_entries;   // key = (gameId << 32) | (u32)gameServerId
};

// Free functions used by main.cpp / InteropGlue.cpp.
bool ChatServerList_Initialize(const CHAT_SERVER_LIST_CONFIG& cfg);
bool ChatServerList_Initialize();   // reads config from ConfigParser, logs status
bool ChatServerList_InitializeQuiet(const CHAT_SERVER_LIST_CONFIG& cfg); // no boot log line
void ChatServerList_Shutdown();
size_t ChatServerList_Size();

bool ChatServerList_GetServerAddressAndPort(uint32_t gameId, uint64_t gameServerId,
                                            wchar_t* ip, int ipCap, uint32_t* port,
                                            int connType);
