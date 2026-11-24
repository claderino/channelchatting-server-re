// rt4.cpp — verify inverse-round vs decrypt-round directly
#include <cstdio>
#include <cstring>
#include <cstdint>
#define private public
#include "../ChannelChattingServer/src/protocol/TwoFish.cpp"
#undef private

// one decrypt round (k points at 4 subkeys), copied from blockDecrypt
static void decRound(uint32_t& a, uint32_t& b, uint32_t& c, uint32_t& d, const uint32_t* k, const uint32_t S[4][256])
{
    uint32_t t2 = G1Func(S, d);
    uint32_t t1 = GFunc(S, c) + t2;
    a = ROL32(a, 1) ^ (t1 + k[2]);
    b = ROR32(b ^ (t2 + t1 + k[3]), 1);
    t2 = G1Func(S, b);
    t1 = GFunc(S, a) + t2;
    c = ROL32(c, 1) ^ (t1 + k[0]);
    d = ROR32(d ^ (t2 + t1 + k[1]), 1);
}

// my inverse round
static void encRound(uint32_t& a, uint32_t& b, uint32_t& c, uint32_t& d, const uint32_t* k, const uint32_t S[4][256])
{
    uint32_t t2 = G1Func(S, b);
    uint32_t t1 = GFunc(S, a) + t2;
    uint32_t c2 = ROR32(c ^ (t1 + k[0]), 1);
    uint32_t d2 = ROL32(d, 1) ^ (t2 + t1 + k[1]);
    t2 = G1Func(S, d2);
    t1 = GFunc(S, c2) + t2;
    uint32_t a2 = ROR32(a ^ (t1 + k[2]), 1);
    uint32_t b2 = ROL32(b, 1) ^ (t2 + t1 + k[3]);
    a = a2; b = b2; c = c2; d = d2;
}

int main()
{
    unsigned char key[16] = { 0x0A,0x1B,0x2C,0x3D,0x4E,0x5F,0x6A,0x7B,0x8C,0x9D,0x0E,0x1F,0x33,0x72,0x01,0x1F };
    TwoFishDecrypter tf;
    tf.makeKey(key, 16); tf.cipherInit();
    int bad = 0;
    for (int t = 0; t < 1000; t++)
    {
        uint32_t a = t * 2654435761u, b = t * 40503u + 7, c = t * 97u + 13, d = t * 193u + 29;
        uint32_t A = a, B = b, C = c, D = d;
        const uint32_t* k = tf.m_K + 20;
        decRound(A, B, C, D, k, tf.m_S);
        encRound(A, B, C, D, k, tf.m_S);
        if (A != a || B != b || C != c || D != d) bad++;
    }
    printf("round-inverse bad: %d/1000\n", bad);
    return 0;
}
