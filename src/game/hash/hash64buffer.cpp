#include "core/hook.h"
#include "core/original.h"

// 0x00451A30, the buffer half of the 64-bit hash: Bob Jenkins' lookup8
// hash(), 2144 bytes of it because MSVC 7.1 unrolled every byte of every
// 24-byte block and every arm of the tail switch.
//
// The original assembles each 64-bit word one byte at a time -- movzx of a
// BYTE PTR, then a call into _allmul (0x007C5F30) against 0x100, 0x10000,
// ... 0x0100000000000000. Those calls are the compiler's, not the source's:
// a byte shifted left by a constant is a multiply by a power of two, and
// MSVC had no inline 64-bit shift-by-constant for a value it had just
// sign-extended with cdq. Two consequences worth stating, because both are
// invisible in the C below: the buffer is read byte-wise, so alignment
// never enters into it, and the assembly is little-endian regardless of
// what the machine would have done with a 64-bit load.
//
// The convention is the one hash64.cpp already names: the buffer arrives in
// eax and the rest on the stack, caller cleaning. The two seed words are not
// two seeds -- they are the halves of lookup8's single 64-bit `level`, low
// first, and the parameter list keeps them apart only because that is how
// the original's callers push them.
//
// Verified against the original by tests/diff/hash64buffer_diff.cpp on every
// tail length 0..25, on multi-block lengths, and on both seed extremes.

namespace nfs::hash {
namespace {

// The golden ratio, 2^64 / phi, the arbitrary constant lookup8 starts c at.
// The original holds it as the pair (0x7F4A7C13, 0x9E3779B9) in edi:ebx.
constexpr unsigned long long kGolden = 0x9e3779b97f4a7c13ull;

unsigned long long ByteAt(const unsigned char* k, unsigned index,
                          unsigned shift) {
    return static_cast<unsigned long long>(k[index]) << shift;
}

// Eight bytes, little-endian, the way the original's Horner chain builds
// them: it starts at the high byte and folds downwards, which comes to the
// same word.
unsigned long long Word64(const unsigned char* k, unsigned first) {
    return ByteAt(k, first + 0, 0) | ByteAt(k, first + 1, 8) |
           ByteAt(k, first + 2, 16) | ByteAt(k, first + 3, 24) |
           ByteAt(k, first + 4, 32) | ByteAt(k, first + 5, 40) |
           ByteAt(k, first + 6, 48) | ByteAt(k, first + 7, 56);
}

// lookup8's mix64, unchanged: twelve rounds, shift amounts 43, 9, 8, 38, 23,
// 5, 35, 49, 11, 12, 18, 22. Each one is two instructions in the original --
// shld/shl for a left shift under 32, shrd/shr for a right one, and for the
// shifts of 32 and over a single shift of the far half with the near half
// zeroed, which is where the bare `xor eax,eax` pairs come from.
void Mix64(unsigned long long& a, unsigned long long& b,
           unsigned long long& c) {
    a -= b; a -= c; a ^= (c >> 43);
    b -= c; b -= a; b ^= (a << 9);
    c -= a; c -= b; c ^= (b >> 8);
    a -= b; a -= c; a ^= (c >> 38);
    b -= c; b -= a; b ^= (a << 23);
    c -= a; c -= b; c ^= (b >> 5);
    a -= b; a -= c; a ^= (c >> 35);
    b -= c; b -= a; b ^= (a << 49);
    c -= a; c -= b; c ^= (b >> 11);
    a -= b; a -= c; a ^= (c >> 12);
    b -= c; b -= a; b ^= (a << 18);
    c -= a; c -= b; c ^= (b >> 22);
}

}  // namespace

unsigned long long __attribute__((regparm(1)))
Hash64Buffer(const void* buffer, unsigned length, unsigned seedLow,
             unsigned seedHigh) {
    const unsigned char* k = static_cast<const unsigned char*>(buffer);

    const unsigned long long level =
        (static_cast<unsigned long long>(seedHigh) << 32) | seedLow;

    unsigned long long a = level;
    unsigned long long b = level;
    unsigned long long c = kGolden;

    // The original counts the blocks up front -- a multiply by 0xAAAAAAAB
    // and a shift by four, which is length / 24 -- and then runs the body
    // that many times, decrementing the remaining length by 24 alongside.
    unsigned len = length;
    while (len >= 24) {
        a += Word64(k, 0);
        b += Word64(k, 8);
        c += Word64(k, 16);
        Mix64(a, b, c);
        k += 24;
        len -= 24;
    }

    // The full length, not what is left of it: the original reloads the
    // stack argument here rather than the counter it has been decrementing.
    // The top byte of c is thereby spoken for, which is why the tail below
    // stops shifting c at 56 and moves on to b.
    c += length;

    switch (len) {
        case 23: c += ByteAt(k, 22, 56); [[fallthrough]];
        case 22: c += ByteAt(k, 21, 48); [[fallthrough]];
        case 21: c += ByteAt(k, 20, 40); [[fallthrough]];
        case 20: c += ByteAt(k, 19, 32); [[fallthrough]];
        case 19: c += ByteAt(k, 18, 24); [[fallthrough]];
        case 18: c += ByteAt(k, 17, 16); [[fallthrough]];
        case 17: c += ByteAt(k, 16, 8);  [[fallthrough]];
        case 16: b += ByteAt(k, 15, 56); [[fallthrough]];
        case 15: b += ByteAt(k, 14, 48); [[fallthrough]];
        case 14: b += ByteAt(k, 13, 40); [[fallthrough]];
        case 13: b += ByteAt(k, 12, 32); [[fallthrough]];
        case 12: b += ByteAt(k, 11, 24); [[fallthrough]];
        case 11: b += ByteAt(k, 10, 16); [[fallthrough]];
        case 10: b += ByteAt(k, 9, 8);   [[fallthrough]];
        case 9:  b += ByteAt(k, 8, 0);   [[fallthrough]];
        case 8:  a += ByteAt(k, 7, 56);  [[fallthrough]];
        case 7:  a += ByteAt(k, 6, 48);  [[fallthrough]];
        case 6:  a += ByteAt(k, 5, 40);  [[fallthrough]];
        case 5:  a += ByteAt(k, 4, 32);  [[fallthrough]];
        case 4:  a += ByteAt(k, 3, 24);  [[fallthrough]];
        case 3:  a += ByteAt(k, 2, 16);  [[fallthrough]];
        case 2:  a += ByteAt(k, 1, 8);   [[fallthrough]];
        case 1:  a += ByteAt(k, 0, 0);   break;
        default: break;  // nothing left to add
    }

    Mix64(a, b, c);
    return c;
}

}  // namespace nfs::hash

NFS_BIND_CODE(0x00451a30, nfs::hash::Hash64Buffer);
NFS_DIAGNOSTIC_CODE(0x00451a30, nfs::hash::Hash64Buffer);
// 0x005CC2D0 is the same body a second time. The two differ in forty-three
// places and forty-two of them are the rel32 of a call that lands on the very
// same _allmul at 0x007C5F30; the forty-third is the jump table of the tail
// switch, which each copy keeps inside itself. Nothing observable, and this
// function holds no address constant of its own, so one implementation is
// honest on both.
NFS_BIND_CODE(0x005cc2d0, nfs::hash::Hash64Buffer);
NFS_DIAGNOSTIC_CODE(0x005cc2d0, nfs::hash::Hash64Buffer);
