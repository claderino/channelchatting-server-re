// ============================================================================
// difftest_main.cpp — differential test of the reconstructed packet
// serializers against the ORIGINAL ChannelChattingServer.exe.
//
// The original image is loaded with LoadLibrary() (its entry point is not run)
// and its WritePacket_*::GetLength()/Write() are called directly by rva. Those
// are leaf functions, so this is safe. The __try guard only turns a bad case
// into a reported failure.
//
// Per packet class, per random trial:
//   1. the reconstructed object and a raw buffer laid out like the original
//      class (PDB offsets) receive the SAME random values
//   2. original GetLength() vs reconstructed GetLength()          -> equal
//   3. original Write() vs reconstructed Write(), run twice with two
//      different fill bytes                                  -> same bytes, same return value
//   4. with _length deliberately corrupted on both sides          -> same return value
//
// usage: difftest [path-to-original.exe] [trials-per-packet]
// exit code: number of packet classes that failed (capped at 255)
// ============================================================================
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <deque>
#include <new>

struct Rng   // splitmix64: every bit varies from the first output
{
    uint64_t s;
    explicit Rng(uint64_t seed) : s(seed) {}
    uint64_t Next()
    {
        uint64_t z = (s += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
    bool Null() { return (Next() % 5) == 0; }

    std::wstring WideS()
    {
        static const size_t lens[] = { 0, 1, 2, 3, 5, 8, 13, 21, 34 };
        std::wstring w(lens[Next() % 9], L'x');
        for (auto& ch : w)
        {
            uint64_t r = Next();
            ch = (r % 4 == 0) ? (wchar_t)(0xAC00 + (r >> 8) % 0x100)      // Hangul
                              : (wchar_t)(0x20 + (r >> 8) % 0x5E);        // printable ASCII
        }
        return w;
    }
    std::string AnsiS()
    {
        static const size_t lens[] = { 0, 1, 2, 3, 5, 8, 13, 21 };
        std::string a(lens[Next() % 8], 'x');
        for (auto& ch : a) ch = (char)(0x21 + (Next() >> 8) % 0x5E);
        return a;
    }
    std::vector<unsigned char> ByteVec()
    {
        std::vector<unsigned char> b((size_t)(Next() % 25));
        for (auto& x : b) x = (unsigned char)Next();
        return b;
    }
};

#include "PacketDiffTest.inc"

typedef int  (*OrigGetLength)(void*);
typedef bool (*OrigWrite)(void*, unsigned char*);

const size_t kOutSize = 65536;
const unsigned char kFillA = 0xA5, kFillB = 0x5A;

// Plain data shared with the guarded function (which may own nothing destructible: C2712).
struct Trial
{
    unsigned char* raw; void* me; unsigned char* o1; unsigned char* o2;
    int len1, len2; bool w1, w2, filled; unsigned char fill;
};

// Returns false if anything inside the original or reconstructed code faulted.
static bool RunOnce(const DiffCase& c, OrigGetLength origGetLength, OrigWrite origWrite,
                    Rng& rng, Ctx& ctx, Trial& t, int phase)
{
    __try
    {
        memset(t.o1, t.fill, kOutSize);
        memset(t.o2, t.fill, kOutSize);
        if (phase == 0)
        {
            t.filled = c.fill(t.me, t.raw, rng, ctx);
            if (!t.filled) return true;
            t.len1 = origGetLength(t.raw);
            t.len2 = c.getLength(t.me);
        }
        else if (phase == 2)
        {
            c.setLength(t.me, t.len2 + 1);
            *(int32_t*)t.raw = t.len1 + 1;
        }
        t.w1 = origWrite(t.raw, t.o1);
        t.w2 = c.write(t.me, t.o2);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return false;
    }
    return true;
}

// Bytes actually written: a byte is untouched iff it still equals fill A in run A and fill B in run B.
static size_t ExactExtent(const unsigned char* a, const unsigned char* b)
{
    for (size_t i = kOutSize; i-- > 0; )
        if (!(a[i] == kFillA && b[i] == kFillB)) return i + 1;
    return 0;
}

static int RunCase(const DiffCase& c, HMODULE base, int trials, size_t caseIndex, std::vector<std::string>& whys)
{
    OrigGetLength origGetLength = (OrigGetLength)((char*)base + c.rvaGetLength);
    OrigWrite     origWrite     = (OrigWrite)((char*)base + c.rvaWrite);
    int bad = 0;

    for (int t = 0; t < trials; ++t)
    {
        Rng rng(0xC0FFEE1234ull * (caseIndex + 1) + (uint64_t)t * 7919u + 17u);
        std::vector<unsigned char> raw(c.origSize + 16, 0);
        std::vector<unsigned char> o1(kOutSize), o2(kOutSize), o1b(kOutSize), o2b(kOutSize);
        __declspec(align(16)) static unsigned char storage[8192];
        Ctx ctx; ctx.rng = &rng;
        Trial T;
        T.raw = raw.data(); T.me = c.ctor(storage); T.o1 = o1.data(); T.o2 = o2.data();
        T.len1 = T.len2 = -1; T.w1 = T.w2 = T.filled = false;

        std::string why;
        T.fill = kFillA;
        if (!RunOnce(c, origGetLength, origWrite, rng, ctx, T, 0)) why = "access violation inside a serializer";
        else if (!T.filled)                 why = "filler could not build a value set";
        else if (T.len1 != T.len2) { char b[160]; sprintf_s(b, "GetLength: original %d, reconstructed %d", T.len1, T.len2); why = b; }
        else if (T.w1 != T.w2)              why = "Write returned different success values";
        else if (T.len1 > 0 && memcmp(o1.data(), o2.data(), (size_t)T.len1) != 0)
        {
            size_t i = 0; while (i < (size_t)T.len1 && o1[i] == o2[i]) ++i;
            char b[220];
            sprintf_s(b, "bytes differ at offset %zu (of %d): original %02X %02X %02X %02X, reconstructed %02X %02X %02X %02X",
                      i, T.len1, o1[i], o1[i + 1], o1[i + 2], o1[i + 3], o2[i], o2[i + 1], o2[i + 2], o2[i + 3]);
            why = b;
        }
        else
        {
            // second run with the other fill byte: same bytes, and the same span really written
            T.fill = kFillB; T.o1 = o1b.data(); T.o2 = o2b.data();
            if (!RunOnce(c, origGetLength, origWrite, rng, ctx, T, 1)) why = "access violation inside a serializer (second run)";
            else if (T.w1 != T.w2 || (T.len1 > 0 && memcmp(o1b.data(), o2b.data(), (size_t)T.len1) != 0))
                why = "second run differs";
            else if (!T.w1 && T.len1 >= 0) { char b[120]; sprintf_s(b, "original Write() returned false for a length it reported itself (%d)", T.len1); why = b; }
            else
            {
                size_t e1 = ExactExtent(o1.data(), o1b.data()), e2 = ExactExtent(o2.data(), o2b.data());
                if (e1 != e2) { char b[120]; sprintf_s(b, "span written: original %zu bytes, reconstructed %zu", e1, e2); why = b; }
                else
                {
                    // corrupted _length on both sides: both must react the same way
                    T.fill = kFillA; T.o1 = o1.data(); T.o2 = o2.data();
                    if (!RunOnce(c, origGetLength, origWrite, rng, ctx, T, 2)) why = "access violation inside a serializer (corrupt-length run)";
                    else if (T.w1 != T.w2) { char b[140]; sprintf_s(b, "with _length corrupted by +1: original Write() returned %d, reconstructed %d", T.w1, T.w2); why = b; }
                    else if (memcmp(o1.data(), o2.data(), (size_t)(T.len1 + 1)) != 0) why = "corrupt-length run bytes differ";
                }
            }
        }

        c.dtor(T.me);
        if (!why.empty())
        {
            ++bad;
            bool seen = false;
            for (auto& w : whys) if (w == why) seen = true;
            if (!seen && whys.size() < 3) whys.push_back(why);
        }
    }
    return bad;
}

int main(int argc, char** argv)
{
    const char* exe = argc > 1 ? argv[1] : "C:\\serverside_re\\channelchatting\\analysis\\ChannelChattingServer.exe";
    int trials = argc > 2 ? atoi(argv[2]) : 300;

    HMODULE base = LoadLibraryExA(exe, nullptr, 0);
    if (!base)
    {
        printf("LoadLibraryEx(%s) failed, error %lu\n", exe, GetLastError());
        return 255;
    }
    printf("original image loaded at %p; %zu packet classes, %d random trials each\n\n", (void*)base, kDiffCaseCount, trials);

    int failedClasses = 0, failedTrials = 0, totalTrials = 0;
    for (size_t i = 0; i < kDiffCaseCount; ++i)
    {
        std::vector<std::string> whys;
        int bad = RunCase(kDiffCases[i], base, trials, i, whys);
        totalTrials += trials; failedTrials += bad;
        if (bad) ++failedClasses;
        printf("%-58s %s (%d/%d trials ok)\n", kDiffCases[i].name, bad ? "FAIL" : "ok  ", trials - bad, trials);
        for (size_t k = 0; k < whys.size(); ++k)
            printf("    %s%s\n", k ? "               " : "first failure: ", whys[k].c_str());
    }
    printf("\n%d classes, %d trials: %d class failures, %d trial failures\n",
           (int)kDiffCaseCount, totalTrials, failedClasses, failedTrials);
    return failedClasses > 255 ? 255 : failedClasses;
}
