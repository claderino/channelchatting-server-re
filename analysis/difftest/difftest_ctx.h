// ============================================================================
// difftest_ctx.h — shared by the differential-test harnesses.
// Rng must be defined before this header (see difftest_main.cpp / readtest_main.cpp).
// ============================================================================
#pragma once
#include <string>
#include <vector>
#include <deque>

struct Ctx   // owns every random buffer so pointers into them stay valid
{
    std::deque<std::wstring> w;                 // wide strings
    std::deque<std::string> a;                  // ANSI strings
    std::deque<std::vector<unsigned char> > b;  // byte blobs
    std::deque<std::vector<unsigned char> > e;  // contiguous _P_VarArray element storage
    Rng* rng;

    const std::wstring& Wide()  { w.push_back(rng->WideS());  return w.back(); }
    const std::string&  Ansi()  { a.push_back(rng->AnsiS());  return a.back(); }
    const std::vector<unsigned char>& Bytes() { b.push_back(rng->ByteVec()); return b.back(); }
};
