// rt3.cpp — include TwoFish.cpp directly to access internals and trace
#include <cstdio>
#include <cstring>
#include <cstdint>
#define private public
#include "../ChannelChattingServer/src/protocol/TwoFish.cpp"
#undef private

static void pr(const char* tag, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    printf("%-10s %08X %08X %08X %08X\n", tag, a, b, c, d);
}

int main()
{
    unsigned char key[16] = { 0x0A,0x1B,0x2C,0x3D,0x4E,0x5F,0x6A,0x7B,0x8C,0x9D,0x0E,0x1F,0x33,0x72,0x01,0x1F };
    TwoFishDecrypter tf;
    tf.makeKey(key, 16); tf.cipherInit();

    unsigned char pt[16], ct[16], back[16];
    for (int i = 0; i < 16; i++) pt[i] = (unsigned char)(i * 17 + 3);
    tf.blockEncrypt(pt, ct);
    tf.blockDecrypt(ct, back);
    pr("pt", Load32L(pt), Load32L(pt+4), Load32L(pt+8), Load32L(pt+12));
    pr("ct", Load32L(ct), Load32L(ct+4), Load32L(ct+8), Load32L(ct+12));
    pr("back", Load32L(back), Load32L(back+4), Load32L(back+8), Load32L(back+12));

    // manual trace of decrypt on ct:
    uint32_t ta = Load32L(ct), tb = Load32L(ct+4), tc = Load32L(ct+8), td = Load32L(ct+12);
    uint32_t a = tc ^ tf.m_K[6], b = td ^ tf.m_K[7], c = ta ^ tf.m_K[4], d = tb ^ tf.m_K[5];
    pr("D prologue", a, b, c, d);
    const uint32_t* k = tf.m_K + 36;
    for (int r = 0; r != 8; ++r)
    {
        uint32_t t2 = G1Func(tf.m_S, d);
        uint32_t t1 = GFunc(tf.m_S, c) + t2;
        a = ROL32(a, 1) ^ (t1 + k[2]);
        b = ROR32(b ^ (t2 + t1 + k[3]), 1);
        t2 = G1Func(tf.m_S, b);
        t1 = GFunc(tf.m_S, a) + t2;
        c = ROL32(c, 1) ^ (t1 + k[0]);
        d = ROR32(d ^ (t2 + t1 + k[1]), 1);
        char tag[16]; sprintf(tag, "D r%d", r);
        pr(tag, a, b, c, d);
        k -= 4;
    }
    a ^= tf.m_K[0]; b ^= tf.m_K[1]; c ^= tf.m_K[2]; d ^= tf.m_K[3];
    pr("D final", a, b, c, d);
    return 0;
}
