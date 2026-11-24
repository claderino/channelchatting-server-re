// ============================================================================
// voice/RelayClientConfig.cpp - TinyXML-free reader for RelayClient.xml.
// ============================================================================
#include "RelayClientConfig.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>

namespace
{
// Case-insensitive ASCII comparison (the original TinyXML attribute lookup is
// case sensitive; accepting both is harmless and helps hand-written files).
bool ieq(const std::string& a, const char* b)
{
    size_t i = 0;
    for (; i < a.size() && b[i]; ++i)
        if (std::tolower((unsigned char)a[i]) != std::tolower((unsigned char)b[i])) return false;
    return i == a.size() && b[i] == 0;
}

// Attribute value from a start tag.  The name must be preceded by whitespace
// or '<' and followed by optional spaces then '='; this prevents "PORT" from
// matching "RELAY_SVR_PORT" while still finding every real attribute.
std::string attrOf(const std::string& tag, const char* name)
{
    const size_t n = std::strlen(name);
    size_t pos = 0;
    while ((pos = tag.find(name, pos)) != std::string::npos)
    {
        const bool leftOk = (pos == 0) ||
            std::isspace((unsigned char)tag[pos - 1]) || tag[pos - 1] == '<';
        const size_t after = pos + n;
        if (!leftOk || after >= tag.size() ||
            !(std::isspace((unsigned char)tag[after]) || tag[after] == '='))
        {
            pos = after;
            continue;
        }
        size_t eq = tag.find('=', after);
        if (eq == std::string::npos) return {};
        while (eq + 1 < tag.size() && std::isspace((unsigned char)tag[eq + 1])) ++eq;
        if (eq + 1 >= tag.size() || (tag[eq + 1] != '"' && tag[eq + 1] != '\'')) return {};
        const char quote = tag[++eq];
        const size_t end = tag.find(quote, eq + 1);
        if (end == std::string::npos) return {};
        return tag.substr(eq + 1, end - eq - 1);
    }
    return {};
}

int intOf(const std::string& tag, const char* name)
{
    const std::string v = attrOf(tag, name);
    if (v.empty()) return 0;
    return (int)std::strtol(v.c_str(), nullptr, 10);
}

void copyAddr(char* dst, const std::string& s)
{
    const size_t n = std::min<size_t>(s.size(), 16); // char[17]: 16 chars + NUL
    std::memcpy(dst, s.c_str(), n);
    dst[n] = 0;
}

// Skip XML comments and the UTF-8 BOM so the tag search cannot be confused.
std::string sanitize(std::string xml)
{
    if (xml.size() >= 3 && (unsigned char)xml[0] == 0xEF &&
        (unsigned char)xml[1] == 0xBB && (unsigned char)xml[2] == 0xBF)
        xml.erase(0, 3);
    for (;;)
    {
        const size_t b = xml.find("<!--");
        if (b == std::string::npos) break;
        const size_t e = xml.find("-->", b + 4);
        if (e == std::string::npos) break;
        xml.erase(b, e + 3 - b);
    }
    return xml;
}

// True when `p` points at a start tag whose name is exactly `name`.
bool isTagAt(const std::string& xml, size_t p, const char* name)
{
    const size_t n = std::strlen(name);
    if (xml.compare(p, n, name) != 0) return false;
    if (p + n >= xml.size()) return false;
    const char c = xml[p + n];
    return std::isspace((unsigned char)c) || c == '>' || c == '/';
}
} // namespace

bool LoadRelayClientConfig(const char* path,
                           std::vector<RelayClientConfig>& out,
                           RelayClientGlobalConfig& globals)
{
    if (!path || !*path) return false;
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    const std::string xml = sanitize(std::string(
        std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()));
    if (xml.empty()) return false;

    size_t pos = 0;
    while ((pos = xml.find("<RELAY_SERVER_INFO", pos)) != std::string::npos)
    {
        if (!isTagAt(xml, pos, "<RELAY_SERVER_INFO")) { pos += 18; continue; }
        size_t end = xml.find('>', pos);
        if (end == std::string::npos) break;
        const std::string tag = xml.substr(pos, end - pos + 1);

        RelayClientConfig c{};
        copyAddr(c.rendezvousServerAddr, attrOf(tag, "RENDEZVOUS_SVR_ADDR"));
        c.rendezvousServerPort = intOf(tag, "RENDEZVOUS_SVR_PORT");
        copyAddr(c.relayServerAddr, attrOf(tag, "RELAY_SVR_ADDR"));
        c.relayServerPort = intOf(tag, "RELAY_SVR_PORT");
        copyAddr(c.adminServerAddr, attrOf(tag, "ADMIN_SVR_ADDR"));
        c.adminServerPort = intOf(tag, "ADMIN_SVR_PORT");
        const std::string tt = attrOf(tag, "TRANSPORT_TYPE");
        c.transportType = (!tt.empty() && ieq(tt, "RELAY")) ? 2 : 1;
        out.push_back(c);
        pos = end + 1;
    }

    size_t g = 0;
    while ((g = xml.find("<RELAY_SERVER", g)) != std::string::npos)
    {
        if (!isTagAt(xml, g, "<RELAY_SERVER")) { g += 13; continue; }
        size_t end = xml.find('>', g);
        if (end == std::string::npos) break;
        const std::string tag = xml.substr(g, end - g + 1);
        globals.connectTimeout = intOf(tag, "CONNECT_TIMEOUT");
        globals.responseTimeout = intOf(tag, "RESPONSE_TIMEOUT");
        break;
    }
    return !out.empty();
}

bool LoadRelayClientConfigAuto(std::vector<RelayClientConfig>& out,
                               RelayClientGlobalConfig& globals,
                               std::string* usedPath)
{
    static const char* kCandidates[] = {
        "RelayClient.xml",
        "config/RelayClient.xml",
        "config\\RelayClient.xml",
        "./config/RelayClient.xml",
    };
    for (const char* p : kCandidates)
    {
        const size_t before = out.size();
        if (LoadRelayClientConfig(p, out, globals))
        {
            if (usedPath) *usedPath = p;
            return true;
        }
        out.resize(before); // a readable file with no relay entries: keep trying
    }
    return false;
}
