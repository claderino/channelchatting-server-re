// ============================================================================
// protocol/TwoFish.h — reference Twofish block cipher (ECB) used by the
// original ChannelChattingServer to decrypt the SIGNATURE_LOGIN blob.
//
// The original (`TwoFishDecrypter`, rva 0x000D3550 / CreateInstance) uses the
// classic Twofish reference API: makeKey(16-byte key) -> cipherInit(ECB) ->
// blockDecrypt(16-byte blocks).  `Decrypt()` returns the number of *bits*
// produced (0x200 = 512 for the 64-byte login blob), which is what
// IsValidSignature (rva 0x000D3790, disasm:L238267) compares against 0x200.
//
// Self-contained public-domain port of the well-known Twofish reference
// algorithm (qbox S-box construction, RS+MDS key schedule, 16 rounds).
// ============================================================================
#pragma once
#include <cstdint>

class TwoFishDecrypter
{
public:
    TwoFishDecrypter();

    // Reference-style API (names preserved from the original library).
    bool makeKey(const unsigned char* key, int keyLenBytes); // 16 / 24 / 32
    void cipherInit();                                       // ECB: no mode state
    void blockDecrypt(const unsigned char* in, unsigned char* out) const;
    void blockEncrypt(const unsigned char* in, unsigned char* out) const;  // inverse of blockDecrypt (test tooling)

    // Decrypts 'lengthBytes' bytes (must be a multiple of 16) and returns the
    // number of decrypted BITS, i.e. lengthBytes * 8. Returns 0 on bad input.
    int  Decrypt(const void* in, void* out, int lengthBytes) const;
    // Encrypts 'lengthBytes' bytes (multiple of 16); returns bytes written.
    int  Encrypt(const void* in, void* out, int lengthBytes) const;

    bool IsInitialized() const { return m_initialized; }

    // Convenience: parse a 32-character hex string (the SIGNATURE_LOGIN KEY,
    // e.g. "0A1B2C3D4E5F6A7B8C9D0E1F3372011F") into 16 key bytes.
    static bool HexToKey(const char* hex, unsigned char* out16);

private:
    bool     m_initialized;
    uint32_t m_K[40];        // 20 round pairs * 2
    uint32_t m_S[4][256];    // four key-dependent S-boxes
};
