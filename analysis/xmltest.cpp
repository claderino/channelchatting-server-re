// standalone check of the xml parser used in Config.cpp
#include <cstdio>
#include <cstring>
#include <cctype>
#include <string>
#include <vector>
#include <cstdlib>

namespace xml
{
    struct Node
    {
        std::string name;
        std::vector<std::pair<std::string, std::string>> attrs;
        std::vector<Node> children;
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
        if (p[1] == '?' || p[1] == '!')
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
            if (*p == '/' && p[1] == '>') { p += 2; return true; }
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
        for (;;)
        {
            skipWs(p);
            if (p[0] == '<' && p[1] == '!')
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
            Node child;
            if (!parseNode(p, child)) return true;
            out.children.push_back(std::move(child));
        }
    }
    static const Node* child(const Node& n, const char* name)
    {
        for (auto& c : n.children) if (c.name == name) return &c;
        return nullptr;
    }
}

int main()
{
    FILE* f = fopen("C:\\serverside_re\\channelchatting\\ChannelChattingServer\\config\\ChannelChattingServer.xml", "rb");
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    std::string buf((size_t)sz, 0);
    fread(&buf[0], 1, (size_t)sz, f); fclose(f);
    xml::Node root;
    const char* p = buf.c_str();
    bool ok = xml::parseNode(p, root);
    printf("parse ok=%d root name='%s' children=%zu\n", ok, root.name.c_str(), root.children.size());
    for (auto& c : root.children) printf("  child '%s' children=%zu\n", c.name.c_str(), c.children.size());
    if (const xml::Node* cfg = xml::child(root, "CONFIG")) {} // root IS config here
    const xml::Node* mods = xml::child(root, "MODULES");
    printf("MODULES found=%d\n", mods != nullptr);
    if (mods) for (auto& m : mods->children) printf("  module '%s' PORT=%s\n", m.name.c_str(), m.attr("PORT") ? m.attr("PORT") : "?");
    return 0;
}
