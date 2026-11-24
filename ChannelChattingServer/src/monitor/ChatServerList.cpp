// ============================================================================
// monitor/ChatServerList.cpp -- CHAT_SERVER_LIST loader / lookup.
// WinHTTP is used for WEB_SERVER (build.bat already lists winhttp.lib; the
// pragma below makes this file self-sufficient).
// ============================================================================
#include "ChatServerList.h"
#include <windows.h>
#include <winhttp.h>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <fstream>
#include <sstream>
#include <string>
#include "../util/Log.h"

#pragma comment(lib, "winhttp.lib")

namespace
{
    ChannelChattingServerIpListContainer g_container;

    bool Attr(const std::string& tag, const char* name, std::string& out)
    {
        size_t pos = tag.find(name);
        if (pos == std::string::npos) return false;
        pos += strlen(name);
        size_t a = tag.find_first_not_of(" \t", pos);
        if (a == std::string::npos || tag[a] != '=') return false;
        a = tag.find_first_not_of(" \t", a + 1);
        if (a == std::string::npos || (tag[a] != '"' && tag[a] != '\'')) return false;
        char q = tag[a++];
        size_t b = tag.find(q, a);
        if (b == std::string::npos) return false;
        out = tag.substr(a, b - a);
        return true;
    }

    size_t FindOpenTag(const std::string& s, size_t from, const char* name)
    {
        const size_t n = strlen(name);
        for (size_t p = s.find('<', from); p != std::string::npos; p = s.find('<', p + 1))
        {
            if (s.compare(p + 1, n, name) != 0) continue;
            char c = p + 1 + n < s.size() ? s[p + 1 + n] : 0;
            if (c == 0 || c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '>' || c == '/')
                return p;
        }
        return std::string::npos;
    }

    void AddEntry(ChannelChattingServerIpListContainer& c, uint32_t gameId,
                  uint64_t serverId, const std::string& ip, uint32_t ingame, uint32_t gate)
    {
        if (ip.empty()) return;
        int w = MultiByteToWideChar(CP_UTF8, 0, ip.c_str(), (int)ip.size(), nullptr, 0);
        if (w <= 0) return;
        std::wstring wide((size_t)w, 0);
        MultiByteToWideChar(CP_UTF8, 0, ip.c_str(), (int)ip.size(), &wide[0], w);
        const uint64_t key = ((uint64_t)gameId << 32) | (uint32_t)serverId;
        ChannelChattingServerIpListContainer::Entry e;
        e.ip = wide;
        e.ingamePort = ingame;
        e.gatePort = gate;
        // std::unordered_map has no direct replacement in this header, so the
        // container exposes Insert() through the free helper below.
        c.Insert(key, e);
    }

    bool ParseXml(const std::string& text, ChannelChattingServerIpListContainer& c)
    {
        size_t game = FindOpenTag(text, 0, "GAME");
        if (game == std::string::npos) return false;
        size_t games = 0;
        while (game != std::string::npos)
        {
            size_t gameEnd = text.find('>', game);
            if (gameEnd == std::string::npos) break;
            std::string gameTag = text.substr(game, gameEnd - game + 1);
            std::string gameIdStr;
            uint32_t gameId = 0;
            if (Attr(gameTag, "Id", gameIdStr)) gameId = (uint32_t)strtoul(gameIdStr.c_str(), nullptr, 10);

            size_t close = text.find("</GAME>", gameEnd + 1);
            if (close == std::string::npos) close = text.size();
            size_t cs = FindOpenTag(text, gameEnd + 1, "CHAT_SERVER");
            while (cs != std::string::npos && cs < close)
            {
                size_t csEnd = text.find('>', cs);
                if (csEnd == std::string::npos) break;
                std::string csTag = text.substr(cs, csEnd - cs + 1);
                std::string ip, in, gate;
                Attr(csTag, "Ip", ip);
                Attr(csTag, "IngamePort", in);
                Attr(csTag, "GatePort", gate);
                uint32_t ingamePort = (uint32_t)strtoul(in.c_str(), nullptr, 10);
                uint32_t gatePort = (uint32_t)strtoul(gate.c_str(), nullptr, 10);

                size_t csClose = text.find("</CHAT_SERVER>", csEnd + 1);
                if (csClose == std::string::npos || csClose > close) csClose = close;
                size_t gs = FindOpenTag(text, csEnd + 1, "GAME_SERVER");
                while (gs != std::string::npos && gs < csClose)
                {
                    size_t gsEnd = text.find('>', gs);
                    if (gsEnd == std::string::npos) break;
                    std::string gsTag = text.substr(gs, gsEnd - gs + 1);
                    std::string idStr;
                    if (Attr(gsTag, "Id", idStr))
                        AddEntry(c, gameId, strtoull(idStr.c_str(), nullptr, 10), ip, ingamePort, gatePort);
                    gs = FindOpenTag(text, gsEnd + 1, "GAME_SERVER");
                }
                cs = FindOpenTag(text, csEnd + 1, "CHAT_SERVER");
            }
            ++games;
            game = FindOpenTag(text, close == text.size() ? close : close + 7, "GAME");
        }
        return games > 0 && c.Size() > 0;
    }

    bool ParseLines(const std::string& text, ChannelChattingServerIpListContainer& c)
    {
        std::istringstream in(text);
        std::string line;
        size_t before = c.Size();
        while (std::getline(in, line))
        {
            if (line.empty() || line[0] == '#') continue;
            for (char& ch : line) if (ch == ',' || ch == '\t' || ch == ';') ch = ' ';
            std::istringstream ls(line);
            std::string gameIdStr, serverIdStr, ip, inPort, gatePort;
            if (!(ls >> gameIdStr >> serverIdStr >> ip >> inPort)) continue;
            uint32_t gameId = (uint32_t)strtoul(gameIdStr.c_str(), nullptr, 10);
            uint64_t serverId = strtoull(serverIdStr.c_str(), nullptr, 10);
            uint32_t p1 = (uint32_t)strtoul(inPort.c_str(), nullptr, 10);
            uint32_t p2 = (uint32_t)(ls >> gatePort ? strtoul(gatePort.c_str(), nullptr, 10) : 0);
            AddEntry(c, gameId, serverId, ip, p1, p2);
        }
        return c.Size() > before;
    }

    bool ReadAll(const wchar_t* path, std::string& out)
    {
        FILE* f = _wfopen(path, L"rb");
        if (!f) return false;
        fseek(f, 0, SEEK_END);
        long n = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (n < 0) { fclose(f); return false; }
        out.resize((size_t)n);
        if (n && fread(&out[0], 1, (size_t)n, f) != (size_t)n) { fclose(f); return false; }
        fclose(f);
        return true;
    }

    // Splits "http://host:port/path" into its pieces.
    bool SplitUrl(const std::wstring& url, std::wstring& host, uint16_t& port,
                  std::wstring& path, bool& secure)
    {
        std::wstring u = url;
        secure = false;
        if (u.rfind(L"https://", 0) == 0) { secure = true; u.erase(0, 8); }
        else if (u.rfind(L"http://", 0) == 0) u.erase(0, 7);
        if (u.empty()) return false;
        size_t slash = u.find(L'/');
        path = slash == std::wstring::npos ? L"/" : u.substr(slash);
        std::wstring auth = slash == std::wstring::npos ? u : u.substr(0, slash);
        port = secure ? 443 : 80;
        size_t colon = auth.rfind(L':');
        if (colon != std::wstring::npos)
        {
            port = (uint16_t)wcstoul(auth.c_str() + colon + 1, nullptr, 10);
            auth.erase(colon);
        }
        host = auth;
        return !host.empty() && port != 0;
    }

    bool Download(const std::wstring& url, const wchar_t* localPath)
    {
        std::wstring host, path;
        uint16_t port = 80;
        bool secure = false;
        if (!SplitUrl(url, host, port, path, secure)) return false;
        HINTERNET session = WinHttpOpen(L"ChannelChattingServer", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (!session) return false;
        HINTERNET connect = WinHttpConnect(session, host.c_str(), port, 0);
        if (!connect) { WinHttpCloseHandle(session); return false; }
        HINTERNET request = WinHttpOpenRequest(connect, L"GET", path.c_str(), nullptr,
                                               WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                               secure ? WINHTTP_FLAG_SECURE : 0);
        if (!request || !WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                                            WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
            !WinHttpReceiveResponse(request, nullptr))
        {
            if (request) WinHttpCloseHandle(request);
            WinHttpCloseHandle(connect);
            WinHttpCloseHandle(session);
            return false;
        }
        FILE* f = _wfopen(localPath, L"wb");
        if (!f)
        {
            WinHttpCloseHandle(request); WinHttpCloseHandle(connect); WinHttpCloseHandle(session);
            return false;
        }
        DWORD total = 0;
        for (;;)
        {
            DWORD avail = 0;
            if (!WinHttpQueryDataAvailable(request, &avail) || avail == 0) break;
            std::string chunk(avail, 0);
            DWORD got = 0;
            if (!WinHttpReadData(request, &chunk[0], avail, &got) || got == 0) break;
            fwrite(chunk.data(), 1, got, f);
            total += got;
        }
        fclose(f);
        WinHttpCloseHandle(request); WinHttpCloseHandle(connect); WinHttpCloseHandle(session);
        return total > 0;
    }
}

ChannelChattingServerIpListContainer& ChannelChattingServerIpListContainer::GetInstance()
{
    return g_container;
}

bool ChannelChattingServerIpListContainer::Initialize(const CHAT_SERVER_LIST_CONFIG& cfg)
{
    Clear();
    if (cfg.enable && cfg.webServer[0])
    {
        if (Download(cfg.webServer, cfg.listFile))
            LogNoticeA("Succeed in ChannelChattingServerIpList DownLoad.");
        else
            LogNoticeA("Faild to ChannelChattingServerIpList DownLoad, I'll use the Local File.");
    }
    return Initialize(cfg.listFile);
}

bool ChannelChattingServerIpListContainer::Initialize(const wchar_t* file)
{
    if (!file || !*file) { LogErrorA("Failed to load the ChannelChattingServer list file."); return false; }
    std::string buf;
    if (!ReadAll(file, buf))
    {
        LogErrorA("Failed to load the ChannelChattingServer list file.");
        return false;
    }
    if (!ParseXml(buf, *this) && !ParseLines(buf, *this))
    {
        LogErrorA("Failed in loading the chatServerList config.");
        return false;
    }
    return true;
}

bool ChannelChattingServerIpListContainer::GetServerAddressAndPort(
    uint32_t gameId, uint64_t gameServerId, wchar_t* ip, int ipCap, uint32_t* port, int portType) const
{
    if (ip && ipCap > 0) ip[0] = 0;
    if (port) *port = 0;
    if (ip && ipCap <= 0) return false;

    // Try the full 64-bit server id first (when it fits), then the low 32 bits
    // (the original's _KEY union stores gameId/serverId as two u32 halves).
    uint64_t keys[3] = {
        ((uint64_t)gameId << 32) | gameServerId,
        ((uint64_t)gameId << 32) | (uint32_t)gameServerId,
        gameServerId
    };
    const Entry* found = nullptr;
    for (uint64_t key : keys)
    {
        auto it = m_entries.find(key);
        if (it != m_entries.end()) { found = &it->second; break; }
    }
    if (!found) return false;

    int which = portType;
    if (which == 400 /* CLIGATE */ || which == 402 /* WEBGATE */) which = PORT_TYPE_GATE;
    else if (which == 401 /* GAMEGATE */) which = PORT_TYPE_INGAME;
    const uint32_t chosen = which == PORT_TYPE_GATE ? found->gatePort : found->ingamePort;
    if (chosen == 0) return false;

    if (ip && ipCap > 0 && !found->ip.empty())
        wcsncpy_s(ip, (size_t)ipCap, found->ip.c_str(), _TRUNCATE);
    if (port) *port = chosen;
    return true;
}

size_t ChannelChattingServerIpListContainer::Size() const { return m_entries.size(); }
void ChannelChattingServerIpListContainer::Clear() { m_entries.clear(); }
void ChannelChattingServerIpListContainer::Insert(uint64_t key, const Entry& e) { m_entries[key] = e; }

// Free-function façade -------------------------------------------------------
bool ChatServerList_InitializeQuiet(const CHAT_SERVER_LIST_CONFIG& cfg)
{
    if (!cfg.enable) return false;
    return g_container.Initialize(cfg);
}

bool ChatServerList_Initialize(const CHAT_SERVER_LIST_CONFIG& cfg)
{
    LogNoticeA("Chat Server List[%s]", cfg.enable ? "ENABLED" : "DISABLED");
    return ChatServerList_InitializeQuiet(cfg);
}

bool ChatServerList_Initialize()
{
    CHAT_SERVER_LIST_CONFIG cfg{};
    ChannelChattingServerConfigParser::GetInstance().GetChatServerListConfig(cfg);
    return ChatServerList_Initialize(cfg);
}

void ChatServerList_Shutdown() { g_container.Clear(); }
size_t ChatServerList_Size() { return g_container.Size(); }

bool ChatServerList_GetServerAddressAndPort(uint32_t gameId, uint64_t gameServerId,
                                            wchar_t* ip, int ipCap, uint32_t* port, int connType)
{
    return g_container.GetServerAddressAndPort(gameId, gameServerId, ip, ipCap, port, connType);
}
