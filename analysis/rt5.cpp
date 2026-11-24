// rt5.cpp — replicate the client's blob build and print plain + decrypted round-trip
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <ctime>
#define private public
#include "../ChannelChattingServer/src/protocol/TwoFish.cpp"
#undef private

static void PutU32(unsigned char* p, uint32_t v) { p[0]=(unsigned char)v; p[1]=(unsigned char)(v>>8); p[2]=(unsigned char)(v>>16); p[3]=(unsigned char)(v>>24); }
static void PutU64(unsigned char* p, uint64_t v) { for (int i=0;i<8;i++) p[i]=(unsigned char)(v>>(8*i)); }

int main()
{
    unsigned char plain[64] = { 0 };
    PutU32(plain + 0x00, 1);
    PutU64(plain + 0x04, 1);
    PutU64(plain + 0x0C, 0x1234);
    PutU32(plain + 0x14, (uint32_t)time(nullptr));
    strcpy_s((char*)plain + 0x20, 24, "BNS-CHATTING-START");

    printf("plain=");
    for (int i = 0; i < 64; i++) printf("%02X", plain[i]);
    printf("\n");
    printf("plain+0x20 as str: [%s]\n", (char*)(plain + 0x20));

    unsigned char key[16];
    TwoFishDecrypter tf;
    TwoFishDecrypter::HexToKey("0A1B2C3D4E5F6A7B8C9D0E1F3372011F", key);
    tf.makeKey(key, 16); tf.cipherInit();
    unsigned char ct[64], back[64];
    tf.Encrypt(plain, ct, 64);
    tf.Decrypt(ct, back, 64);
    printf("back+0x20 as str: [%s]\n", (char*)(back + 0x20));
    printf("roundtrip %s\n", memcmp(plain, back, 64) == 0 ? "OK" : "BAD");
    return 0;
}
