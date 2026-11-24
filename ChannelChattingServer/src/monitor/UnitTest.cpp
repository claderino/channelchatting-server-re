// ============================================================================
// monitor/UnitTest.cpp -- config parse + packet round-trip + container ops.
// No gtest: the original's testing::InitGoogleTest/RUN_ALL_TESTS call site is
// replaced by this self-contained test runner (REPORT_chatlogic.md §1.1).
// ============================================================================
#include "UnitTest.h"
#include <cstdio>
#include <cstring>
#include "../util/Config.h"
#include "../util/PacketPrimitives.h"
#include "../protocol/Packets.h"
#include "../chat/Hash.h"
#include "../chat/SuffixTree.h"

namespace
{
    int g_failures = 0;

    void Check(bool ok, const char* what)
    {
        printf("  [%s] %s\n", ok ? "PASS" : "FAIL", what);
        if (!ok) ++g_failures;
    }

    bool TestConfig()
    {
        auto& cfg = ChannelChattingServerConfigParser::GetInstance();
        // Load() is idempotent; in UNIT_TEST mode main.cpp calls it before us.
        const bool loaded = cfg.Load("ChannelChattingServer.xml");
        Check(loaded, "config: ChannelChattingServer.xml parsed");

        NETWORK_CONFIG net{};
        Check(cfg.GetNetworkConfig(net) && net.maxIocpThreads > 0 && net.maxThreads > 0,
              "config: NETWORK_CONFIG");
        MINIDUMP_CONFIG dump{};
        Check(cfg.GetMinidumpConfig(dump) && dump.dumpLevel >= 0 && dump.dumpLevel <= 2,
              "config: MINIDUMP_CONFIG");
        std::vector<SERVER_MODULE_CONFIG> mods;
        Check(cfg.GetModules(mods) && mods.size() == 5,
              "config: five MODULES entries");
        return true;
    }

    bool TestPackets()
    {
        unsigned char buf[64] = { 0 };
        WritePacket_A2G_PROTOCOL_VERSION out;
        out.protocolVersion = 0x12345678u;
        const int len = out.GetLength();
        Check(len == 8 && out.Write(buf), "packet: A2G_PROTOCOL_VERSION write");
        Check(ReadU16(buf) == 8 && ReadU16(buf + 2) == 0x0007 && ReadU32(buf + 4) == 0x12345678u,
              "packet: header + payload round-trip");

        ReadPacket_G2A_KEEP_ALIVE keepAlive;
        unsigned char ka[4] = { 4, 0, 2, 0 };
        Check(keepAlive.Read(ka) && keepAlive._length == 4 && keepAlive._type == 2,
              "packet: G2A_KEEP_ALIVE read");
        return true;
    }

    struct ProbeEntry
    {
        ncUuid m_key;
        const ncUuid& GetKey() const { return m_key; }
        void SetKey(const ncUuid& k) { m_key = k; }
        const wchar_t* GetKey2() const { return nullptr; }
    };

    bool TestContainers()
    {
        Hash<ProbeEntry, ncUuid, 1666727, 16, 0, 0, const wchar_t*> h;
        ncUuid key(7801ull, 281474976710660ull);
        bool added = false;
        ProbeEntry* e = h.AddAndLock(key, &added);
        Check(e && added && h.GetSize() == 1, "hash: AddAndLock");
        h.Unlock(key);
        ProbeEntry* f = h.FindAndLock(key);
        Check(f && f->GetKey().GetUserId() == key.GetUserId(), "hash: FindAndLock");
        h.Unlock(key);
        Check(h.Remove(key) && h.GetSize() == 0, "hash: Remove");

        SuffixTree tree;
        tree.Add(L"hello", 7);
        SuffixTree* node = tree.Find(L"ello");
        Check(node != nullptr, "suffix-tree: substring Find");
        return true;
    }
}

int UnitTest_Run()
{
    g_failures = 0;
    printf("UNIT_TEST: running built-in self-test\n");
    TestConfig();
    TestPackets();
    TestContainers();
    printf("UNIT_TEST: %d failure(s)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
