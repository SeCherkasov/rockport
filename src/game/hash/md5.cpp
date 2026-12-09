#include "game/hash/md5.h"

#include "core/hook.h"
#include "game/string/string.h"
#if !defined(NFS_HOST_TEST) && !defined(__x86_64__)
#include "game/frontend/original_data/objects.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#endif

// See md5.h for how this was identified. What follows is the RFC's own shape:
// the compiler unrolled it, and unrolling it again by hand would be sixty-four
// copies of four lines with nothing gained and every chance of a typo in the
// middle one.

namespace nfs::hash {

#if !defined(NFS_HOST_TEST) && !defined(__x86_64__)
__attribute__((naked, noipa))
Md5* NFS_THISCALL DeleteMd5State(Md5*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_008A071C), &memory::runtime::ReleaseUnspecified);
}
#endif

void NFS_THISCALL Md5ResetDispatch(Md5* self) {
#if defined(NFS_HOST_TEST) || defined(__x86_64__)
    self->unknown_00 = 0x008a071cu;
#else
    self->unknown_00 = NFS_AT(rdata_008A071C);
#endif
}

namespace {

constexpr unsigned kA = 0x67452301u;
constexpr unsigned kB = 0xefcdab89u;
constexpr unsigned kC = 0x98badcfeu;
constexpr unsigned kD = 0x10325476u;

// The original table at 0x008F850C has sixteen digits and four trailing zeros.
#if !defined(NFS_ORIGINAL_ADDRESS_CONTRACT) || defined(NFS_HOST_TEST)
constexpr char kHexDigits[20] = "0123456789abcdef";
#else
// Compare against the table from the original image.
const char* const kHexDigits = reinterpret_cast<const char*>(0x008f850cu);
#endif

inline unsigned Rotate(unsigned value, int bits) {
    return (value << bits) | (value >> (32 - bits));
}

inline unsigned F(unsigned x, unsigned y, unsigned z) {
    return (x & y) | (~x & z);
}
inline unsigned G(unsigned x, unsigned y, unsigned z) {
    return (x & z) | (y & ~z);
}
inline unsigned H(unsigned x, unsigned y, unsigned z) {
    return x ^ y ^ z;
}
inline unsigned I(unsigned x, unsigned y, unsigned z) {
    return y ^ (x | ~z);
}

// The sixty-four constants, in order. Written out rather than computed: the
// original has them as immediates, and a sine at build time is not what a
// transcription should introduce.
const unsigned kT[64] = {
    0xd76aa478u, 0xe8c7b756u, 0x242070dbu, 0xc1bdceeeu,
    0xf57c0fafu, 0x4787c62au, 0xa8304613u, 0xfd469501u,
    0x698098d8u, 0x8b44f7afu, 0xffff5bb1u, 0x895cd7beu,
    0x6b901122u, 0xfd987193u, 0xa679438eu, 0x49b40821u,
    0xf61e2562u, 0xc040b340u, 0x265e5a51u, 0xe9b6c7aau,
    0xd62f105du, 0x02441453u, 0xd8a1e681u, 0xe7d3fbc8u,
    0x21e1cde6u, 0xc33707d6u, 0xf4d50d87u, 0x455a14edu,
    0xa9e3e905u, 0xfcefa3f8u, 0x676f02d9u, 0x8d2a4c8au,
    0xfffa3942u, 0x8771f681u, 0x6d9d6122u, 0xfde5380cu,
    0xa4beea44u, 0x4bdecfa9u, 0xf6bb4b60u, 0xbebfbc70u,
    0x289b7ec6u, 0xeaa127fau, 0xd4ef3085u, 0x04881d05u,
    0xd9d4d039u, 0xe6db99e5u, 0x1fa27cf8u, 0xc4ac5665u,
    0xf4292244u, 0x432aff97u, 0xab9423a7u, 0xfc93a039u,
    0x655b59c3u, 0x8f0ccc92u, 0xffeff47du, 0x85845dd1u,
    0x6fa87e4fu, 0xfe2ce6e0u, 0xa3014314u, 0x4e0811a1u,
    0xf7537e82u, 0xbd3af235u, 0x2ad7d2bbu, 0xeb86d391u,
};

const int kShift[64] = {
    7, 12, 17, 22,  7, 12, 17, 22,  7, 12, 17, 22,  7, 12, 17, 22,
    5,  9, 14, 20,  5,  9, 14, 20,  5,  9, 14, 20,  5,  9, 14, 20,
    4, 11, 16, 23,  4, 11, 16, 23,  4, 11, 16, 23,  4, 11, 16, 23,
    6, 10, 15, 21,  6, 10, 15, 21,  6, 10, 15, 21,  6, 10, 15, 21,
};

}  // namespace

// The block is read little-endian, and the original reads it backwards — from
// byte 63 down to byte 0, filling word 15 first. The direction is a scheduling
// choice and nothing depends on it; the words come out the same either way.
void NFS_THISCALL Md5Transform(Md5* self) {
    unsigned x[16];
    for (int i = 0; i < 16; ++i) {
        x[i] = static_cast<unsigned>(self->block[i * 4]) |
               (static_cast<unsigned>(self->block[i * 4 + 1]) << 8) |
               (static_cast<unsigned>(self->block[i * 4 + 2]) << 16) |
               (static_cast<unsigned>(self->block[i * 4 + 3]) << 24);
    }

    unsigned a = self->state[0];
    unsigned b = self->state[1];
    unsigned c = self->state[2];
    unsigned d = self->state[3];

    for (int i = 0; i < 64; ++i) {
        unsigned mixed;
        int k;
        if (i < 16) {
            mixed = F(b, c, d);
            k = i;
        } else if (i < 32) {
            mixed = G(b, c, d);
            k = (5 * i + 1) & 15;
        } else if (i < 48) {
            mixed = H(b, c, d);
            k = (3 * i + 5) & 15;
        } else {
            mixed = I(b, c, d);
            k = (7 * i) & 15;
        }
        const unsigned temp = d;
        d = c;
        c = b;
        b = b + Rotate(a + mixed + x[k] + kT[i], kShift[i]);
        a = temp;
    }

    self->state[0] += a;
    self->state[1] += b;
    self->state[2] += c;
    self->state[3] += d;
}

// The state is reset here rather than in a constructor, and the trigger is the
// finished flag. That is why an object is usable straight out of whatever
// allocates it only if that flag came up set: the first Update on a context
// whose flag is clear keeps the state it found. Nothing in the cluster clears
// the flag except this function, so in practice the first call after a Finish
// starts a new digest and the first call after a raw allocation does not.
void NFS_THISCALL Md5Update(Md5* self, const char* data, int length) {
    if (self->finished == 1) {
        self->length = 0;
        self->state[0] = kA;
        self->state[1] = kB;
        self->state[2] = kC;
        self->state[3] = kD;
        self->finished = 0;
    }

    if (length < 0) {
#if defined(__x86_64__)
        length = 0;
        while (data[length] != '\0') ++length;
#else
        length = str::Length(data);
#endif
    }

    unsigned index = self->length & 0x3f;
    while (length > 0) {
        self->block[index] = static_cast<unsigned char>(*data);
        ++self->length;
        ++index;
        ++data;
        if (index == 64) {
            Md5Transform(self);
            index = 0;
        }
        --length;
    }
}

// Padding, then the bit count, then the last block, then the two output forms.
//
// The bit count is written as five bytes and three zeros rather than as a
// 64-bit store: the counter is 32 bits, so the count of bits needs 35 and the
// top three bytes are always zero. The shifts are 3, -5, -13, -21, -29 —
// a left shift for the first byte and right shifts after it, which is the same
// arithmetic as (length * 8) >> (8 * i) without ever forming the 64-bit value.
void NFS_THISCALL Md5Finish(Md5* self) {
    unsigned index = self->length & 0x3f;

    unsigned char pad = 0x80;
    for (;;) {
        self->block[index] = pad;
        pad = 0;
        ++index;
        if (index == 64) {
            Md5Transform(self);
            index = 0;
            continue;
        }
        if (index == 56) {
            break;
        }
    }

    const unsigned length = self->length;
    self->block[0x38] = static_cast<unsigned char>(length << 3);
    self->block[0x39] = static_cast<unsigned char>(length >> 5);
    self->block[0x3a] = static_cast<unsigned char>(length >> 13);
    self->block[0x3b] = static_cast<unsigned char>(length >> 21);
    self->block[0x3c] = static_cast<unsigned char>(length >> 29);
    self->block[0x3d] = 0;
    self->block[0x3e] = 0;
    self->block[0x3f] = 0;

    Md5Transform(self);

    // One walk writes both forms. The state word is refreshed every fourth
    // byte and shifted down in between, which is the little-endian byte order
    // MD5 asks for; the hex is written high nibble first, so the text reads the
    // way the bytes do.
    char* text = self->text;
    unsigned word = 0;
    for (int i = 0; i < 16; ++i) {
        if ((i & 3) == 0) {
            word = self->state[i >> 2];
        }
        self->digest[i] = static_cast<unsigned char>(word);
        *text++ = kHexDigits[(word >> 4) & 0xf];
        *text++ = kHexDigits[word & 0xf];
        word >>= 8;
    }
    *text = '\0';

    self->finished = 1;
}

// Nothing fed, nothing to answer. Note that this is a test of the byte count,
// not of the flag: a context that was finished and then reset by an Update
// that fed nothing would answer null, and that is the original's behaviour.
const unsigned char* NFS_THISCALL Md5Digest(Md5* self) {
    if (self->length == 0) {
        return nullptr;
    }
    if (self->finished == 0) {
        Md5Finish(self);
    }
    return self->digest;
}

const char* NFS_THISCALL Md5DigestText(Md5* self) {
    if (self->length == 0) {
        return nullptr;
    }
    if (self->finished == 0) {
        Md5Finish(self);
    }
    return self->text;
}

}  // namespace nfs::hash

NFS_BIND_CODE(0x0056d360, nfs::hash::Md5ResetDispatch);
NFS_DIAGNOSTIC_CODE(0x0056d360, nfs::hash::Md5ResetDispatch);

NFS_BIND_CODE(0x00650410, nfs::hash::Md5Transform);
NFS_DIAGNOSTIC_CODE(0x00650410, nfs::hash::Md5Transform);
NFS_BIND_CODE(0x0065b6e0, nfs::hash::Md5Update);
NFS_DIAGNOSTIC_CODE(0x0065b6e0, nfs::hash::Md5Update);
NFS_BIND_CODE(0x00650cb0, nfs::hash::Md5Finish);
NFS_DIAGNOSTIC_CODE(0x00650cb0, nfs::hash::Md5Finish);
NFS_BIND_CODE(0x0065b760, nfs::hash::Md5Digest);
NFS_DIAGNOSTIC_CODE(0x0065b760, nfs::hash::Md5Digest);
NFS_BIND_CODE(0x0065b790, nfs::hash::Md5DigestText);
NFS_DIAGNOSTIC_CODE(0x0065b790, nfs::hash::Md5DigestText);

#if !defined(NFS_HOST_TEST) && !defined(__x86_64__)
NFS_BIND_CODE(0x0057f4b0, nfs::hash::DeleteMd5State);
NFS_DIAGNOSTIC_CODE(0x0057f4b0, nfs::hash::DeleteMd5State);
#endif
