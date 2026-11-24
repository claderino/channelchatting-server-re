// ============================================================================
// readtest_main.cpp — differential test of the reconstructed ReadPacket_*::Read()
// against the ORIGINAL ChannelChattingServer.exe.
//
// The original Read() functions allocate with malloc(), so the CRT heap of the
// loaded original image is brought up first by calling its _heap_init() by rva.
//
// Per packet class, per random trial:
//   1. the reconstructed mirror WritePacket_* object is filled with random
//      values and serialised to wire bytes
//   2. original Read()  -> raw buffer laid out like the original class (PDB)
//      reconstructed Read() -> reconstructed object
//   3. both return values must be equal; if both succeeded, every field compared
//   4. the same bytes with the header length shortened by 1..6 bytes: it must
//      never happen that the original rejects and the reconstruction accepts.
//      (The original accepting a packet shorter than it reads is counted: the
//      reconstruction bounds-checks scalars where the original reads past the end.)
//
// usage: readtest <exe> <trials> <rva_heap_init_hex> <rva_crtheap_hex>
// exit code: number of packet classes that failed (capped at 255)
// ============================================================================
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

struct Rng   // splitmix64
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
            ch = (r % 4 == 0) ? (wchar_t)(0xAC00 + (r >> 8) % 0x100) : (wchar_t)(0x20 + (r >> 8) % 0x5E);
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

#include "PacketReadDiffTest.inc"

typedef bool (*OrigRead)(void*, const unsigned char*);
typedef bool (*HeapInit)(int);

struct RTrial { unsigned char* rawObj; void* me; const unsigned char* wire; bool okO, okM; };

// Guarded helpers own nothing destructible (MSVC C2712 forbids __try beside objects needing unwinding).
static bool GuardedFill(const ReadCase& c, void* mirror, unsigned char* scratch, Rng& rng, Ctx& ctx)
{
    __try { return c.fillMirror(mirror, scratch, rng, ctx); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static bool GuardedMirrorWrite(const ReadCase& c, void* mirror, unsigned char* wire)
{
    __try { return c.mirrorWrite(mirror, wire); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// Returns: 0 = both ran, 1 = original faulted, 2 = reconstruction faulted.
// On fault, g_faultAddr/g_faultRip describe where.
static void* g_faultAddr = nullptr; static void* g_faultRip = nullptr; static DWORD g_faultCode = 0;
static HMODULE g_imgBase = nullptr;
static LONG CALLBACK FaultVecHandler(PEXCEPTION_POINTERS ep)
{
    if (ep->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION)
    {
        g_faultCode = (DWORD)ep->ExceptionRecord->ExceptionInformation[0];
        g_faultAddr = (void*)ep->ExceptionRecord->ExceptionInformation[1];
        g_faultRip = (void*)ep->ContextRecord->Rip;
        void* retAddr = *(void**)ep->ContextRecord->Rsp;
        printf("  [VEH] AV %s at rip %p (img rva 0x%llx, in-image=%d) touching %p; caller retaddr %p (img rva 0x%llx)\n",
               g_faultCode == 0 ? "read" : g_faultCode == 8 ? "exec" : "write",
               g_faultRip,
               g_imgBase ? (unsigned long long)((char*)g_faultRip - (char*)g_imgBase) : 0ull,
               g_imgBase ? ((char*)g_faultRip >= (char*)g_imgBase) : 0,
               g_faultAddr, retAddr,
               g_imgBase ? (unsigned long long)((char*)retAddr - (char*)g_imgBase) : 0ull);
        fflush(stdout);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
static int RunReadOnce(const ReadCase& c, OrigRead origRead, RTrial& t)
{
    __try { t.okO = origRead(t.rawObj, t.wire); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return 1; }
    __try { t.okM = c.read(t.me, t.wire); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return 2; }
    return 0;
}

struct ReadStats { long truncTested = 0, truncOrigAccepted = 0, truncReconRejectedOnly = 0; };

static int RunCase(const ReadCase& c, OrigRead origRead, int trials, size_t caseIndex,
                   std::vector<std::string>& whys, ReadStats& st, HMODULE base)
{
    int bad = 0;
    for (int t = 0; t < trials; ++t)
    {
        int rc = 0, rc2 = 0;
        Rng rng(0xBADC0DE5678ull * (caseIndex + 1) + (uint64_t)t * 104729u + 31u);
        Ctx ctx; ctx.rng = &rng;
        __declspec(align(16)) static unsigned char storageM[8192], storageR[8192];
        static unsigned char scratchRaw[8192];
        std::vector<unsigned char> rawObj(c.origSize + 64, 0), wire(4096 + 64, 0);
        std::string why;

        void* mirror = c.ctorMirror(storageM);
        void* me = c.ctor(storageR);
        RTrial T; T.me = me; T.rawObj = rawObj.data(); T.wire = wire.data(); T.okO = T.okM = false;

        const bool filled = GuardedFill(c, mirror, scratchRaw, rng, ctx);
        const int L = filled ? c.mirrorGetLength(mirror) : -1;

        if (!filled)                  why = "access violation while building the wire bytes";
        else if (L < 4)               why = "mirror GetLength() produced an invalid length";
        else if (!GuardedMirrorWrite(c, mirror, wire.data())) why = "mirror Write() failed or faulted";

        if (why.empty())
        {
            rc = RunReadOnce(c, origRead, T); if (rc == 1) { char b[220]; sprintf_s(b, "access violation inside the ORIGINAL Read(): code %lu at rip %p (rva 0x%llx) touching %p", g_faultCode, g_faultRip, (unsigned long long)((char*)g_faultRip - (char*)base), g_faultAddr); why = b; } else if (rc == 2) why = "access violation inside the RECONSTRUCTED Read()";
            else if (T.okO != T.okM) { char b[120]; sprintf_s(b, "on a well-formed packet: original Read() returned %d, reconstructed %d", T.okO, T.okM); why = b; }
            else if (T.okO && !c.compare(me, rawObj.data(), why)) { }
            else
            {
                // truncated packets: the original must never reject what the reconstruction accepts
                for (int k = 1; k <= 6 && why.empty(); ++k)
                {
                    const int Lk = L - k;
                    if (Lk < 4) break;
                    std::vector<unsigned char> wire2(wire.begin(), wire.begin() + L);
                    wire2.resize(L + 64, 0);
                    wire2[0] = (unsigned char)(Lk & 0xFF); wire2[1] = (unsigned char)(Lk >> 8);
                    std::vector<unsigned char> rawObj2(c.origSize + 64, 0);
                    RTrial T2; T2.me = me; T2.rawObj = rawObj2.data(); T2.wire = wire2.data(); T2.okO = T2.okM = false;
                    rc2 = RunReadOnce(c, origRead, T2); if (rc2 == 1) { char b[120]; sprintf_s(b, "access violation inside the ORIGINAL Read() on a packet truncated by %d", k); why = b; break; } else if (rc2 == 2) { char b[120]; sprintf_s(b, "access violation inside the RECONSTRUCTED Read() on a packet truncated by %d", k); why = b; break; }
                    ++st.truncTested;
                    if (T2.okO) ++st.truncOrigAccepted;
                    if (!T2.okO && T2.okM) { ++st.truncReconRejectedOnly; char b[140]; sprintf_s(b, "packet truncated by %d (of %d bytes): original Read() rejected it, reconstructed accepted it", k, L); why = b; }
                    if (T2.okO && T2.okM && !c.compare(me, rawObj2.data(), why)) break;
                }
            }
        }

        c.dtor(me);
        c.dtorMirror(mirror);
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

typedef int (__cdecl *NewHandlerFn)(size_t);
static int __cdecl noop_new_handler(size_t) { return 0; }
static void* EncodePtrSafe(void* p)
{
    static void* (__stdcall *enc)(void*) =
        (void* (__stdcall *)(void*))GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "EncodePointer");
    return enc ? enc(p) : p;
}

int main(int argc, char** argv)
{
    if (argc < 5)
    {
        printf("usage: readtest <original.exe> <trials> <rva_heap_init_hex> <rva_crtheap_hex>\n");
        return 254;
    }
    const char* exe = argv[1];
    int trials = atoi(argv[2]);
    uint32_t rvaHeapInit = (uint32_t)strtoul(argv[3], nullptr, 16);
    uint32_t rvaCrtheap = (uint32_t)strtoul(argv[4], nullptr, 16);

    AddVectoredExceptionHandler(1, FaultVecHandler);
    HMODULE base = LoadLibraryExA(exe, nullptr, 0);
    g_imgBase = base;
    if (!base) { printf("LoadLibraryEx(%s) failed, error %lu\n", exe, GetLastError()); return 255; }
    printf("image loaded at %p\n", (void*)base); fflush(stdout);

    // The original Read() functions allocate with malloc() on the image's own CRT
    // heap, so give the loaded original a heap (same two calls its _heap_init makes).
    HANDLE h = HeapCreate(0, 0x1000, 0);
    if (h)
    {
        DWORD compat = 2;
        HeapSetInformation(h, HeapCompatibilityInformation, &compat, sizeof(compat));
    }
    *(void**)((char*)base + rvaCrtheap) = h;
    // The static CRT's malloc calls the imported HeapAlloc through the image's IAT
    // slot __imp_HeapAlloc (call at rva 0x80031: FF 15 <disp32>, next insn 0x80037).
    // In a LoadLibrary-loaded image the loader DOES resolve imports, so this slot
    // should already be valid - but verify and report it.
    {
        unsigned char* callSite = (unsigned char*)base + 0x80031;
        int disp = *(int*)(callSite + 2);
        uint32_t iatRva = 0x80037 + disp;
        void** iat = (void**)((char*)base + iatRva);
        DWORD old;
        VirtualProtect(iat, 8, PAGE_READWRITE, &old);
        *iat = (void*)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "HeapAlloc");
        VirtualProtect(iat, 8, old, &old);
        printf("__imp_HeapAlloc IAT slot at rva 0x%x -> %p\n", iatRva, *iat);
        fflush(stdout);
    }
    // The static CRT's malloc also consults the new-handler pointer (_pnhHeap,
    // read through DecodePointer) when HeapAlloc fails; point it at a no-op that
    // returns 0 so malloc simply returns NULL instead of jumping through a null
    // pointer when the heap is exhausted.
    // The static CRT's malloc calls _callnewh on HeapAlloc failure, and _callnewh
    // calls through DecodePointer(_pnhHeap); that chain is not initialised in a
    // LoadLibrary-loaded image. Patch _callnewh (rva 0x8BB74) to "xor eax,eax; ret"
    // = "no new handler", so malloc just returns NULL.
    {
        unsigned char* pnh = (unsigned char*)base + 0x8BB74;
        DWORD old;
        VirtualProtect(pnh, 8, PAGE_EXECUTE_READWRITE, &old);
        pnh[0] = 0x31; pnh[1] = 0xC0;   // xor eax, eax
        pnh[2] = 0xC3;                  // ret
        VirtualProtect(pnh, 8, old, &old);
        printf("patched _callnewh (rva 0x8BB74) -> xor eax,eax; ret\n");
    }
    void* crtheap = *(void**)((char*)base + rvaCrtheap);
    printf("original image at %p; its CRT heap: %s\n", (void*)base, crtheap ? "initialised" : "NOT initialised");
    fflush(stdout);
    // Redirect the loaded image's malloc/calloc/realloc/free (IAT) to OUR CRT,
    // so its Read() allocates on a heap we own and we can safely free/compare.
    // (Its own CRT's malloc would use _crtheap, which we just set — but routing
    // through our CRT keeps everything on one heap and avoids version issues.)
    struct { const char* dll; const char* fn; void* repl; } iat[] = {
        { "api-ms-win-crt-heap-l1-1-0.dll", "malloc",  (void*)malloc },
        { "api-ms-win-crt-heap-l1-1-0.dll", "calloc",  (void*)calloc },
        { "api-ms-win-crt-heap-l1-1-0.dll", "realloc", (void*)realloc },
        { "api-ms-win-crt-heap-l1-1-0.dll", "free",    (void*)free },
        { "ucrtbase.dll", "malloc",  (void*)malloc },
        { "ucrtbase.dll", "calloc",  (void*)calloc },
        { "ucrtbase.dll", "realloc", (void*)realloc },
        { "ucrtbase.dll", "free",    (void*)free },
    };
    IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)base;
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)((char*)base + dos->e_lfanew);
    IMAGE_IMPORT_DESCRIPTOR* imp = (IMAGE_IMPORT_DESCRIPTOR*)((char*)base + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    int patched = 0;
    for (; imp->Name; ++imp)
    {
        const char* dll = (const char*)base + imp->Name;
        for (auto& e : iat)
        {
            if (_stricmp(dll, e.dll) != 0) continue;
            IMAGE_THUNK_DATA* oft = (IMAGE_THUNK_DATA*)((char*)base + imp->OriginalFirstThunk);
            IMAGE_THUNK_DATA* ft = (IMAGE_THUNK_DATA*)((char*)base + imp->FirstThunk);
            for (; oft->u1.AddressOfData; ++oft, ++ft)
            {
                if (IMAGE_SNAP_BY_ORDINAL(oft->u1.Ordinal)) continue;
                IMAGE_IMPORT_BY_NAME* ibn = (IMAGE_IMPORT_BY_NAME*)((char*)base + oft->u1.AddressOfData);
                if (_stricmp((const char*)ibn->Name, e.fn) == 0)
                {
                    DWORD old;
                    VirtualProtect(&ft->u1.Function, sizeof(void*), PAGE_EXECUTE_READWRITE, &old);
                    ft->u1.Function = (ULONG_PTR)e.repl;
                    VirtualProtect(&ft->u1.Function, sizeof(void*), old, &old);
                    ++patched;
                }
            }
        }
    }
    printf("patched %d IAT entries (malloc/calloc/realloc/free) in the loaded original\n", patched);
    fflush(stdout);
    printf("original image at %p; its CRT heap: %s\n", (void*)base, crtheap ? "initialised" : "NOT initialised");
    fflush(stdout);
    if (!crtheap) { printf("cannot run read tests without the original heap\n"); return 254; }
    printf("%zu packet classes, %d random trials each\n\n", kReadCaseCount, trials);
    fflush(stdout);

    ReadStats st;
    int failedClasses = 0, failedTrials = 0, totalTrials = 0;
    for (size_t i = 0; i < kReadCaseCount; ++i)
    {
        OrigRead origRead = (OrigRead)((char*)base + kReadCases[i].rvaRead);
        std::vector<std::string> whys;
        int bad = RunCase(kReadCases[i], origRead, trials, i, whys, st, base);
        totalTrials += trials; failedTrials += bad;
        if (bad) ++failedClasses;
        printf("%-50s %s (%d/%d trials ok)\n", kReadCases[i].name, bad ? "FAIL" : "ok  ", trials - bad, trials);
        for (size_t k = 0; k < whys.size(); ++k)
            printf("    %s%s\n", k ? "               " : "first failure: ", whys[k].c_str());
    }
    printf("\n%d classes, %d trials: %d class failures, %d trial failures\n", (int)kReadCaseCount, totalTrials, failedClasses, failedTrials);
    printf("truncated packets tried: %ld; of those the ORIGINAL accepted despite reading past the declared length: %ld\n",
           st.truncTested, st.truncOrigAccepted);
    return failedClasses > 255 ? 255 : failedClasses;
}
