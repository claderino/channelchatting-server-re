// rt2.cpp — find where blockEncrypt diverges from being the inverse of blockDecrypt
#include <cstdio>
#include <cstring>
#include <cstdint>
#include "../ChannelChattingServer/src/protocol/TwoFish.h"

// duplicate of internals for tracing: we just use public API and test KAT first
int main()
{
    // Official Twofish-128 KAT: key=0, pt=0 -> ct=57FF739A21A85EC3652D52BD43D1C3FE (verify from memory; just print)
    unsigned char zkey[16] = { 0 }, zpt[16] = { 0 }, out[16];
    TwoFishDecrypter tf;
    tf.makeKey(zkey, 16); tf.cipherInit();
    unsigned char kat[16] = { 0x57,0xFF,0x73,0x9A,0x21,0xA8,0x5E,0xC3,0x65,0x2D,0x52,0xBD,0x43,0xD1,0xC3,0xFE };
    tf.blockDecrypt(kat, out);
    printf("D(KAT):"); for (int i = 0; i < 16; i++) printf(" %02X", out[i]); printf("  (expect zeros if KAT right)\n");
    tf.blockEncrypt(zpt, out);
    printf("E(0)  :"); for (int i = 0; i < 16; i++) printf(" %02X", out[i]); printf("\n");
    printf("KAT ct:"); for (int i = 0; i < 16; i++) printf(" %02X", kat[i]); printf("\n");

    // random roundtrips
    unsigned char key[16] = { 0x0A,0x1B,0x2C,0x3D,0x4E,0x5F,0x6A,0x7B,0x8C,0x9D,0x0E,0x1F,0x33,0x72,0x01,0x1F };
    tf.makeKey(key, 16); tf.cipherInit();
    int bad = 0;
    for (int t = 0; t < 100; t++)
    {
        unsigned char pt[16], ct[16], back[16];
        for (int i = 0; i < 16; i++) pt[i] = (unsigned char)(t * 31 + i * 7);
        tf.blockEncrypt(pt, ct);
        tf.blockDecrypt(ct, back);
        if (memcmp(pt, back, 16)) bad++;
    }
    printf("roundtrip bad: %d/100\n", bad);
    return 0;
}
