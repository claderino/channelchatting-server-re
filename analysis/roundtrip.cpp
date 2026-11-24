// roundtrip.cpp — debug TwoFish blockEncrypt vs blockDecrypt
#include <cstdio>
#include <cstring>
#include <cstdint>
#include "../ChannelChattingServer/src/protocol/TwoFish.h"

int main()
{
    unsigned char key[16] = { 0x0A,0x1B,0x2C,0x3D,0x4E,0x5F,0x6A,0x7B,0x8C,0x9D,0x0E,0x1F,0x33,0x72,0x01,0x1F };
    unsigned char pt[16]; for (int i = 0; i < 16; i++) pt[i] = (unsigned char)(i * 17 + 3);
    unsigned char ct[16], back[16];
    TwoFishDecrypter tf;
    tf.makeKey(key, 16);
    tf.cipherInit();
    tf.blockEncrypt(pt, ct);
    tf.blockDecrypt(ct, back);
    printf("pt :"); for (int i = 0; i < 16; i++) printf(" %02X", pt[i]); printf("\n");
    printf("ct :"); for (int i = 0; i < 16; i++) printf(" %02X", ct[i]); printf("\n");
    printf("back:"); for (int i = 0; i < 16; i++) printf(" %02X", back[i]); printf("\n");
    printf("roundtrip %s\n", memcmp(pt, back, 16) == 0 ? "OK" : "MISMATCH");
    unsigned char ct2[16];
    tf.blockDecrypt(pt, back);
    tf.blockEncrypt(back, ct2);
    printf("E(D(pt))==pt: %s\n", memcmp(ct2, pt, 16) == 0 ? "OK" : "MISMATCH");
    return 0;
}
