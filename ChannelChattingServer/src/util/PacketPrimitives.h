// ============================================================================
// PacketPrimitives.h — wire-serialization primitives of the original
// ChannelChattingServer protocol.
//
// Layouts (member names, order, offsets) come from the binary's PDB; the wire
// behaviour comes from the disassembly of the original Read()/Write() code:
//
//   ncUuid          128-bit account identifier {serverId, userId}.
//                   Wire: uint64 serverId + uint64 userId.
//   _P_String       UTF-16 string, NUL-terminated in memory.
//                   Wire: uint16 charCount + charCount*2 bytes (no NUL).
//   _P_StringA      ANSI string, NUL-terminated in memory.
//                   Wire: uint16 byteCount + bytes (no NUL).
//   _P_Binary       raw byte blob.  Wire: uint16 byteCount + bytes.
//   _P_VarArray<T>  heap array of T.
//                   Wire: uint16 elementCount + elements in order.
//
// All multi-byte values are little-endian, matching the original x64 build.
// ============================================================================
#pragma once
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <cwchar>

// ---------------------------------------------------------------------------
// ncUuid
// ---------------------------------------------------------------------------
class ncUuid
{
public:
    ncUuid() : m_serverId(0), m_userId(0) {}
    ncUuid(uint64_t serverId, uint64_t userId) : m_serverId(serverId), m_userId(userId) {}

    uint64_t GetServerId() const { return m_serverId; }
    uint64_t GetUserId()   const { return m_userId; }

    bool IsZero()   const { return m_serverId == 0 && m_userId == 0; }
    bool operator!() const { return IsZero(); }

    bool operator==(const ncUuid& r) const { return m_serverId == r.m_serverId && m_userId == r.m_userId; }
    bool operator!=(const ncUuid& r) const { return !(*this == r); }
    bool operator< (const ncUuid& r) const
    {
        if (m_serverId != r.m_serverId) return m_serverId < r.m_serverId;
        return m_userId < r.m_userId;
    }
    bool operator> (const ncUuid& r) const { return r < *this; }
    bool operator<=(const ncUuid& r) const { return !(r < *this); }
    bool operator>=(const ncUuid& r) const { return !(*this < r); }

    // Despite the name this renders DECIMAL, not hex: the original format string
    // (rva 0x13C020) is L"%I64u,%I64u" -> e.g. L"7801,281474976710660", which is
    // the "uuid(7801,281474976710660)" seen in the log files.
    // bufferLength is the size of outBuffer in wchar_t units; the original
    // refuses buffers smaller than 0x40.
    bool GetHexString(int bufferLength, wchar_t* outBuffer) const
    {
        if (bufferLength < 0x40 || !outBuffer) return false;
        swprintf(outBuffer, (size_t)bufferLength, L"%llu,%llu",
                 (unsigned long long)m_serverId, (unsigned long long)m_userId);
        return true;
    }

    uint64_t m_serverId;   // +0x00
    uint64_t m_userId;     // +0x08
};

// ---------------------------------------------------------------------------
// _P_String — UTF-16 protocol string
// ---------------------------------------------------------------------------
class _P_String
{
public:
    _P_String() : str(nullptr), len(0), alloced(false) {}
    ~_P_String() { Release(); }
    _P_String(const _P_String&) = delete;
    _P_String& operator=(const _P_String&) = delete;

    operator const wchar_t* () const { return str ? str : L""; }

    // From a NUL-terminated source.
    bool copy(const wchar_t* src)
    {
        Release();
        if (!src) return false;
        return assign(src, (uint32_t)wcslen(src));
    }

    // From wire data: 'count' characters that are not NUL-terminated on the wire.
    bool assign(const void* data, uint32_t count)
    {
        Release();
        len = (int32_t)count;
        str = new wchar_t[(size_t)count + 1];
        if (!str) { len = 0; return false; }
        alloced = true;
        if (count) memcpy(str, data, (size_t)count * 2);
        str[count] = L'\0';
        return true;
    }

    void Release()
    {
        if (alloced && str) delete[] str;
        str = nullptr; len = 0; alloced = false;
    }

    // The original truncates the stored length to 16 bits here.
    uint16_t getLength() const { return (uint16_t)(len & 0xFFFF); }

    wchar_t* str;        // +0x00
    int32_t  len;        // +0x08  character count, excluding the NUL
    bool     alloced;    // +0x0c
};

// ---------------------------------------------------------------------------
// _P_StringA — ANSI protocol string
// ---------------------------------------------------------------------------
class _P_StringA
{
public:
    _P_StringA() : str(nullptr), len(0), alloced(false) {}
    ~_P_StringA() { Release(); }
    _P_StringA(const _P_StringA&) = delete;
    _P_StringA& operator=(const _P_StringA&) = delete;

    operator const char* () const { return str ? str : ""; }

    bool copy(const char* src)
    {
        Release();
        if (!src) return false;
        return assign(src, (uint32_t)strlen(src));
    }

    bool assign(const void* data, uint32_t count)
    {
        Release();
        len = (int32_t)count;
        str = new char[(size_t)count + 1];
        if (!str) { len = 0; return false; }
        alloced = true;
        if (count) memcpy(str, data, (size_t)count);
        str[count] = '\0';
        return true;
    }

    void Release()
    {
        if (alloced && str) delete[] str;
        str = nullptr; len = 0; alloced = false;
    }

    uint16_t getLength() const { return (uint16_t)(len & 0xFFFF); }

    char*    str;        // +0x00
    int32_t  len;        // +0x08
    bool     alloced;    // +0x0c
};

// ---------------------------------------------------------------------------
// _P_Binary — raw byte blob
// ---------------------------------------------------------------------------
class _P_Binary
{
public:
    _P_Binary() : binary(nullptr), len(0), alloced(false) {}
    ~_P_Binary() { Release(); }
    _P_Binary(const _P_Binary&) = delete;
    _P_Binary& operator=(const _P_Binary&) = delete;

    operator const void* () const { return binary; }

    bool copy(const void* src, int srcLen)
    {
        Release();
        if (!src || srcLen <= 0) return false;
        return assignBytes(src, (uint32_t)srcLen);
    }

    bool assignBytes(const void* data, uint32_t count)
    {
        Release();
        len = (int32_t)count;
        binary = new unsigned char[count ? (size_t)count : 1];
        if (!binary) { len = 0; return false; }
        alloced = true;
        if (count) memcpy(binary, data, (size_t)count);
        return true;
    }

    void Release()
    {
        if (alloced && binary) delete[] static_cast<unsigned char*>(binary);
        binary = nullptr; len = 0; alloced = false;
    }

    uint16_t getLength() const { return (uint16_t)(len & 0xFFFF); }

    void*   binary;      // +0x00
    int32_t len;         // +0x08
    bool    alloced;     // +0x0c
};

// ---------------------------------------------------------------------------
// _P_VarArray<T>
// ---------------------------------------------------------------------------
template <class T>
class _P_VarArray
{
public:
    _P_VarArray() : size(0), buf(nullptr) {}
    ~_P_VarArray() { Release(); }
    _P_VarArray(const _P_VarArray&) = delete;
    _P_VarArray& operator=(const _P_VarArray&) = delete;

    // Allocates 'elementCount' default-constructed elements (zero is valid).
    bool alloc(int elementCount)
    {
        Release();
        if (elementCount < 0) return false;
        size = elementCount;
        if (size == 0) return true;
        buf = new T[(size_t)size];
        if (!buf) { size = 0; return false; }
        return true;
    }

    T&       operator[](int index)       { return buf[index]; }
    const T& operator[](int index) const { return buf[index]; }

    void Release()
    {
        delete[] buf;
        buf = nullptr; size = 0;
    }

    int32_t size;    // +0x00  element count
    T*      buf;     // +0x08
};

// ---------------------------------------------------------------------------
// Little-endian scalar access. The original used plain native stores; these
// make the generated code explicit.
// ---------------------------------------------------------------------------
inline uint8_t  ReadU8 (const unsigned char* p) { uint8_t  v; memcpy(&v, p, 1); return v; }
inline uint16_t ReadU16(const unsigned char* p) { uint16_t v; memcpy(&v, p, 2); return v; }
inline uint32_t ReadU32(const unsigned char* p) { uint32_t v; memcpy(&v, p, 4); return v; }
inline uint64_t ReadU64(const unsigned char* p) { uint64_t v; memcpy(&v, p, 8); return v; }
inline void WriteU8 (unsigned char* p, uint8_t  v) { memcpy(p, &v, 1); }
inline void WriteU16(unsigned char* p, uint16_t v) { memcpy(p, &v, 2); }
inline void WriteU32(unsigned char* p, uint32_t v) { memcpy(p, &v, 4); }
inline void WriteU64(unsigned char* p, uint64_t v) { memcpy(p, &v, 8); }
