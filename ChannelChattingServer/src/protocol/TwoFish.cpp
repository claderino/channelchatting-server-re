// ============================================================================
// protocol/TwoFish.cpp — public-domain Twofish reference port (see TwoFish.h).
// Algorithm ported from the canonical LibTomCrypt twofish.c (Tom St Denis),
// non-table / non-"small" variant, which is itself the Schneier reference.
// ============================================================================
#include "TwoFish.h"
#include <cstring>

namespace
{
    const uint32_t MDS_POLY = 0x169;   // polynomial used by the MDS matrix
    const uint32_t RS_POLY  = 0x14D;   // polynomial used by the Reed-Solomon matrix

    // The 4x8 Reed-Solomon matrix (key schedule).
    const unsigned char RS[4][8] = {
        { 0x01, 0xA4, 0x55, 0x87, 0x5A, 0x58, 0xDB, 0x9E },
        { 0xA4, 0x56, 0x82, 0xF3, 0x1E, 0xC6, 0x68, 0xE5 },
        { 0x02, 0xA1, 0xFC, 0xC1, 0x47, 0xAE, 0x3D, 0x19 },
        { 0xA4, 0x55, 0x87, 0x5A, 0x58, 0xDB, 0x9E, 0x03 }
    };

    // The two 4x16 Q-boxes defining the fixed permutations.
    const unsigned char qbox[2][4][16] = {
    {
       { 0x8, 0x1, 0x7, 0xD, 0x6, 0xF, 0x3, 0x2, 0x0, 0xB, 0x5, 0x9, 0xE, 0xC, 0xA, 0x4 },
       { 0xE, 0xC, 0xB, 0x8, 0x1, 0x2, 0x3, 0x5, 0xF, 0x4, 0xA, 0x6, 0x7, 0x0, 0x9, 0xD },
       { 0xB, 0xA, 0x5, 0xE, 0x6, 0xD, 0x9, 0x0, 0xC, 0x8, 0xF, 0x3, 0x2, 0x4, 0x7, 0x1 },
       { 0xD, 0x7, 0xF, 0x4, 0x1, 0x2, 0x6, 0xE, 0x9, 0xB, 0x3, 0x0, 0x8, 0x5, 0xC, 0xA }
    },
    {
       { 0x2, 0x8, 0xB, 0xD, 0xF, 0x7, 0x6, 0xE, 0x3, 0x1, 0x9, 0x4, 0x0, 0xA, 0xC, 0x5 },
       { 0x1, 0xE, 0x2, 0xB, 0x4, 0xC, 0x3, 0x7, 0x6, 0xD, 0xA, 0x5, 0xF, 0x9, 0x0, 0x8 },
       { 0x4, 0xC, 0x7, 0x5, 0x1, 0x6, 0x9, 0xA, 0x0, 0xE, 0xD, 0x8, 0x2, 0xB, 0x3, 0xF },
       { 0xB, 0x9, 0x5, 0x1, 0xC, 0x3, 0xD, 0xE, 0x6, 0x4, 0x7, 0xF, 0x2, 0x0, 0x8, 0xA }
    }
    };

    inline uint32_t ROL32(uint32_t x, int n) { return (x << n) | (x >> (32 - n)); }
    inline uint32_t ROR32(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

    inline uint32_t Load32L(const unsigned char* p)
    {
        return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
               ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
    }
    inline void Store32L(uint32_t v, unsigned char* p)
    {
        p[0] = (unsigned char)(v & 0xFF);
        p[1] = (unsigned char)((v >> 8) & 0xFF);
        p[2] = (unsigned char)((v >> 16) & 0xFF);
        p[3] = (unsigned char)((v >> 24) & 0xFF);
    }

    // ab mod p, p = MDS_POLY or RS_POLY (9-bit reduction constant).
    uint32_t gf_mult(uint32_t a, uint32_t b, uint32_t p)
    {
        uint32_t r = 0;
        for (int i = 0; i < 8; ++i)
        {
            if (b & 1) r ^= a;
            b >>= 1;
            a = (a << 1) ^ ((a & 0x80) ? p : 0);
        }
        return r & 0xFF;
    }

    // S_i[x], i in {0,1} (the fixed, key-independent permutations).
    uint32_t FixedS(int i, uint32_t x)
    {
        unsigned char a0 = (unsigned char)((x >> 4) & 15);
        unsigned char b0 = (unsigned char)(x & 15);
        unsigned char a1 = a0 ^ b0;
        unsigned char b1 = (unsigned char)((a0 ^ ((b0 << 3) | (b0 >> 1)) ^ (a0 << 3)) & 15);
        unsigned char a2 = qbox[i][0][a1];
        unsigned char b2 = qbox[i][1][b1];
        unsigned char a3 = a2 ^ b2;
        unsigned char b3 = (unsigned char)((a2 ^ ((b2 << 3) | (b2 >> 1)) ^ (a2 << 3)) & 15);
        unsigned char a4 = qbox[i][2][a3];
        unsigned char b4 = qbox[i][3][b3];
        return (uint32_t)((b4 << 4) + a4);
    }

    uint32_t mds_column_mult(unsigned char in, int col)
    {
        uint32_t x01 = in;
        uint32_t x5B = gf_mult(in, 0x5B, MDS_POLY);
        uint32_t xEF = gf_mult(in, 0xEF, MDS_POLY);
        switch (col)
        {
        case 0: return (x01 << 0 ) | (x5B << 8 ) | (xEF << 16) | (xEF << 24);
        case 1: return (xEF << 0 ) | (xEF << 8 ) | (x5B << 16) | (x01 << 24);
        case 2: return (x5B << 0 ) | (xEF << 8 ) | (x01 << 16) | (xEF << 24);
        case 3: return (x5B << 0 ) | (x01 << 8 ) | (xEF << 16) | (x5B << 24);
        }
        return 0;
    }

    // [y0 y1 y2 y3] = MDS . [x0 x1 x2 x3]
    void mds_mult(const unsigned char* in, unsigned char* out)
    {
        uint32_t tmp = 0;
        for (int x = 0; x < 4; ++x) tmp ^= mds_column_mult(in[x], x);
        Store32L(tmp, out);
    }

    // [y0 y1 y2 y3] = RS . [x0 .. x7]
    void rs_mult(const unsigned char* in, unsigned char* out)
    {
        for (int x = 0; x < 4; ++x)
        {
            unsigned char v = 0;
            for (int y = 0; y < 8; ++y)
                v ^= (unsigned char)gf_mult(in[y], RS[x][y], RS_POLY);
            out[x] = v;
        }
    }

    void h_func(const unsigned char* in, unsigned char* out, const unsigned char* M, int k, int offset)
    {
        unsigned char y[4] = { in[0], in[1], in[2], in[3] };
        if (k == 4)
        {
            y[0] = (unsigned char)(FixedS(1, y[0]) ^ M[4 * (6 + offset) + 0]);
            y[1] = (unsigned char)(FixedS(0, y[1]) ^ M[4 * (6 + offset) + 1]);
            y[2] = (unsigned char)(FixedS(0, y[2]) ^ M[4 * (6 + offset) + 2]);
            y[3] = (unsigned char)(FixedS(1, y[3]) ^ M[4 * (6 + offset) + 3]);
        }
        if (k >= 3)
        {
            y[0] = (unsigned char)(FixedS(1, y[0]) ^ M[4 * (4 + offset) + 0]);
            y[1] = (unsigned char)(FixedS(1, y[1]) ^ M[4 * (4 + offset) + 1]);
            y[2] = (unsigned char)(FixedS(0, y[2]) ^ M[4 * (4 + offset) + 2]);
            y[3] = (unsigned char)(FixedS(0, y[3]) ^ M[4 * (4 + offset) + 3]);
        }
        if (k >= 2)
        {
            y[0] = (unsigned char)(FixedS(1, FixedS(0, FixedS(0, y[0]) ^ M[4 * (2 + offset) + 0]) ^ M[4 * (0 + offset) + 0]));
            y[1] = (unsigned char)(FixedS(0, FixedS(0, FixedS(1, y[1]) ^ M[4 * (2 + offset) + 1]) ^ M[4 * (0 + offset) + 1]));
            y[2] = (unsigned char)(FixedS(1, FixedS(1, FixedS(0, y[2]) ^ M[4 * (2 + offset) + 2]) ^ M[4 * (0 + offset) + 2]));
            y[3] = (unsigned char)(FixedS(0, FixedS(1, FixedS(1, y[3]) ^ M[4 * (2 + offset) + 3]) ^ M[4 * (0 + offset) + 3]));
        }
        mds_mult(y, out);
    }

    inline uint32_t GFunc(const uint32_t S[4][256], uint32_t x)
    {
        return S[0][ x        & 0xFF] ^
               S[1][(x >>  8) & 0xFF] ^
               S[2][(x >> 16) & 0xFF] ^
               S[3][(x >> 24) & 0xFF];
    }
    inline uint32_t G1Func(const uint32_t S[4][256], uint32_t x)
    {
        return GFunc(S, ROL32(x, 8));
    }
}

TwoFishDecrypter::TwoFishDecrypter() : m_initialized(false)
{
    std::memset(m_K, 0, sizeof(m_K));
    std::memset(m_S, 0, sizeof(m_S));
}

bool TwoFishDecrypter::makeKey(const unsigned char* key, int keyLenBytes)
{
    if (!key || (keyLenBytes != 16 && keyLenBytes != 24 && keyLenBytes != 32))
        return false;

    m_initialized = false;

    const int k = keyLenBytes / 8;   // number of 8-byte key groups (2 / 3 / 4)
    unsigned char M[32] = { 0 };
    std::memcpy(M, key, (size_t)keyLenBytes);

    // Four S-box keys, 4 bytes each.
    unsigned char S[16] = { 0 };
    for (int x = 0; x < k; ++x)
        rs_mult(M + (x * 8), S + (x * 4));

    // 40 subkeys.
    for (int x = 0; x < 20; ++x)
    {
        unsigned char tmp[4], tmp2[4];
        for (int y = 0; y < 4; ++y) tmp[y] = (unsigned char)(x + x);
        h_func(tmp, tmp2, M, k, 0);
        uint32_t A = Load32L(tmp2);

        for (int y = 0; y < 4; ++y) tmp[y] = (unsigned char)(x + x + 1);
        h_func(tmp, tmp2, M, k, 1);
        uint32_t B = ROL32(Load32L(tmp2), 8);

        m_K[x + x]     = A + B;
        m_K[x + x + 1] = ROL32(B + B + A, 9);
    }

    // Key-dependent S-boxes.
    for (int x = 0; x < 256; ++x)
    {
        unsigned char tmpx0 = (unsigned char)FixedS(0, (uint32_t)x);
        unsigned char tmpx1 = (unsigned char)FixedS(1, (uint32_t)x);
        if (k == 2)
        {
            m_S[0][x] = mds_column_mult((unsigned char)FixedS(1, FixedS(0, tmpx0 ^ S[0]) ^ S[4]), 0);
            m_S[1][x] = mds_column_mult((unsigned char)FixedS(0, FixedS(0, tmpx1 ^ S[1]) ^ S[5]), 1);
            m_S[2][x] = mds_column_mult((unsigned char)FixedS(1, FixedS(1, tmpx0 ^ S[2]) ^ S[6]), 2);
            m_S[3][x] = mds_column_mult((unsigned char)FixedS(0, FixedS(1, tmpx1 ^ S[3]) ^ S[7]), 3);
        }
        else if (k == 3)
        {
            m_S[0][x] = mds_column_mult((unsigned char)FixedS(1, FixedS(0, FixedS(0, tmpx1 ^ S[0]) ^ S[4]) ^ S[8]), 0);
            m_S[1][x] = mds_column_mult((unsigned char)FixedS(0, FixedS(0, FixedS(1, tmpx1 ^ S[1]) ^ S[5]) ^ S[9]), 1);
            m_S[2][x] = mds_column_mult((unsigned char)FixedS(1, FixedS(1, FixedS(0, tmpx0 ^ S[2]) ^ S[6]) ^ S[10]), 2);
            m_S[3][x] = mds_column_mult((unsigned char)FixedS(0, FixedS(1, FixedS(1, tmpx0 ^ S[3]) ^ S[7]) ^ S[11]), 3);
        }
        else
        {
            m_S[0][x] = mds_column_mult((unsigned char)FixedS(1, FixedS(0, FixedS(0, FixedS(1, tmpx1 ^ S[0]) ^ S[4]) ^ S[8]) ^ S[12]), 0);
            m_S[1][x] = mds_column_mult((unsigned char)FixedS(0, FixedS(0, FixedS(1, FixedS(1, tmpx0 ^ S[1]) ^ S[5]) ^ S[9]) ^ S[13]), 1);
            m_S[2][x] = mds_column_mult((unsigned char)FixedS(1, FixedS(1, FixedS(0, FixedS(0, tmpx0 ^ S[2]) ^ S[6]) ^ S[10]) ^ S[14]), 2);
            m_S[3][x] = mds_column_mult((unsigned char)FixedS(0, FixedS(1, FixedS(1, FixedS(0, tmpx1 ^ S[3]) ^ S[7]) ^ S[11]) ^ S[15]), 3);
        }
    }

    m_initialized = true;
    return true;
}

void TwoFishDecrypter::cipherInit()
{
    // ECB mode has no state to initialise; the reference cipherInit() selects
    // DIR_ENCRYPT/ECB and clears any mode context. Nothing to do here.
}

void TwoFishDecrypter::blockDecrypt(const unsigned char* ct, unsigned char* pt) const
{
    uint32_t a, b, c, d, ta, tb, tc, td, t1, t2;
    const uint32_t* k = m_K;

    ta = Load32L(&ct[0]);  tb = Load32L(&ct[4]);
    tc = Load32L(&ct[8]);  td = Load32L(&ct[12]);

    // Undo the "undo final swap".
    a = tc ^ m_K[6];
    b = td ^ m_K[7];
    c = ta ^ m_K[4];
    d = tb ^ m_K[5];

    k = m_K + 36;
    for (int r = 0; r != 8; ++r)
    {
        t2 = G1Func(m_S, d);
        t1 = GFunc(m_S, c) + t2;
        a  = ROL32(a, 1) ^ (t1 + k[2]);
        b  = ROR32(b ^ (t2 + t1 + k[3]), 1);

        t2 = G1Func(m_S, b);
        t1 = GFunc(m_S, a) + t2;
        c  = ROL32(c, 1) ^ (t1 + k[0]);
        d  = ROR32(d ^ (t2 + t1 + k[1]), 1);
        k -= 4;
    }

    // Pre-whitening.
    a ^= m_K[0];  b ^= m_K[1];  c ^= m_K[2];  d ^= m_K[3];

    Store32L(a, &pt[0]);  Store32L(b, &pt[4]);
    Store32L(c, &pt[8]);  Store32L(d, &pt[12]);
}

int TwoFishDecrypter::Decrypt(const void* in, void* out, int lengthBytes) const
{
    if (!m_initialized || !in || !out || lengthBytes <= 0 || (lengthBytes % 16) != 0)
        return 0;
    const unsigned char* src = (const unsigned char*)in;
    unsigned char* dst = (unsigned char*)out;
    for (int off = 0; off < lengthBytes; off += 16)
        blockDecrypt(src + off, dst + off);
    return lengthBytes * 8;   // original returns BITS; 64 bytes -> 0x200
}

// Exact inverse of blockDecrypt (reference Twofish encryption): whiten with
// K[0..3], run the 8 double-rounds with subkeys ascending from K+4, then apply
// the final word swap + K[4..7] whitening.
void TwoFishDecrypter::blockEncrypt(const unsigned char* pt, unsigned char* ct) const
{
    uint32_t a = Load32L(&pt[0])  ^ m_K[0];
    uint32_t b = Load32L(&pt[4])  ^ m_K[1];
    uint32_t c = Load32L(&pt[8])  ^ m_K[2];
    uint32_t d = Load32L(&pt[12]) ^ m_K[3];

    const uint32_t* k = m_K + 8;   // rounds use K8..K39; decrypt runs them K36..K8, so encrypt ascends from K+8
    for (int r = 0; r != 8; ++r)
    {
        uint32_t t2 = G1Func(m_S, b);
        uint32_t t1 = GFunc(m_S, a) + t2;
        uint32_t c2 = ROR32(c ^ (t1 + k[0]), 1);          // c' = ROL(c,1)^X  ->  c = ROR(c'^X,1)
        uint32_t d2 = ROL32(d, 1) ^ (t2 + t1 + k[1]);      // d' = ROR(d^Y,1)  ->  d = ROL(d',1)^Y

        t2 = G1Func(m_S, d2);
        t1 = GFunc(m_S, c2) + t2;
        uint32_t a2 = ROR32(a ^ (t1 + k[2]), 1);          // a' = ROL(a,1)^X  ->  a = ROR(a'^X,1)
        uint32_t b2 = ROL32(b, 1) ^ (t2 + t1 + k[3]);      // b' = ROR(b^Y,1)  ->  b = ROL(b',1)^Y

        a = a2; b = b2; c = c2; d = d2;
        k += 4;
    }

    // Final swap + output whitening (inverse of blockDecrypt's prologue).
    Store32L(c ^ m_K[4], &ct[0]);
    Store32L(d ^ m_K[5], &ct[4]);
    Store32L(a ^ m_K[6], &ct[8]);
    Store32L(b ^ m_K[7], &ct[12]);
}

int TwoFishDecrypter::Encrypt(const void* in, void* out, int lengthBytes) const
{
    if (!m_initialized || !in || !out || lengthBytes <= 0 || (lengthBytes % 16) != 0)
        return 0;
    const unsigned char* src = (const unsigned char*)in;
    unsigned char* dst = (unsigned char*)out;
    for (int off = 0; off < lengthBytes; off += 16)
        blockEncrypt(src + off, dst + off);
    return lengthBytes;
}

bool TwoFishDecrypter::HexToKey(const char* hex, unsigned char* out16)
{
    if (!hex || !out16) return false;
    auto nibble = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (int i = 0; i < 16; ++i)
    {
        int hi = nibble(hex[i * 2]);
        int lo = nibble(hex[i * 2 + 1]);
        if (hi < 0 || lo < 0) return false;
        out16[i] = (unsigned char)((hi << 4) | lo);
    }
    return true;
}
