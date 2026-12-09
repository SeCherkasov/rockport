#include "core/hook.h"
#include "core/original.h"

// More one-step leaves of the Csis sound bank records, next to
// audio/csisrecords4.cpp (Bit2_831b7b and its neighbours), and a bit
// test of the kind ReadRowBit_83325a (audio/readrowbit.cpp) makes.
// None has a caller or a reference in the image; the placement is by
// the unit (unassigned_22.obj) and those siblings.

namespace nfs::audio {
namespace {

template <class T>
T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<T*>(
        const_cast<unsigned char*>(static_cast<const unsigned char*>(base)) +
        offset);
}

}  // namespace

// 0x00831B5B, 8 bytes. The byte at +0x7, in al only (the rest of eax is
// the record's address). Cdecl, one word, bare `ret`.
unsigned char Byte7_831b5b(const void* record) {
    return At<unsigned char>(record, 0x7);
}

// 0x00831B6F, 12 bytes. Bit 1 of the byte at +0xA, in al only. Cdecl,
// one word, bare `ret`.
unsigned char Bit1_831b6f(const void* record) {
    return static_cast<unsigned char>(At<unsigned char>(record, 0xa) >> 1) &
           1u;
}

// 0x00831B88, 13 bytes. Bit 3 of the byte at +0xA, in al only. Cdecl,
// one word, bare `ret`.
unsigned char Bit3_831b88(const void* record) {
    return static_cast<unsigned char>(At<unsigned char>(record, 0xa) >> 3) &
           1u;
}

// 0x00831BA2, 13 bytes. Bit 5 of the byte at +0xA, in al only. Cdecl,
// one word, bare `ret`.
unsigned char Bit5_831ba2(const void* record) {
    return static_cast<unsigned char>(At<unsigned char>(record, 0xa) >> 5) &
           1u;
}

// 0x00831BC3, 20 bytes. `base` plus four times the half-word `index` of
// `table`. Cdecl, three words, bare `ret`.
const unsigned char* Entry_831bc3(const unsigned char* base,
                                  const unsigned short* table, int index) {
    return base + static_cast<unsigned>(table[index]) * 4u;
}

// 0x0083323C, 30 bytes. Bit `index` of the bitmap `bits`: the byte
// index / 8 masked with 1 << index % 8, both from a signed `idiv`, the
// shift made on a byte by the low five bits of the remainder (a negative
// remainder leaves no bit). The index comes in eax, the bitmap on the
// stack; edx and ecx are written before they are read. The answer is
// the masked byte, not a boolean. Regparm(3) with the index in eax,
// dummies for edx and ecx, one stack word, caller cleans, bare `ret`.
int NFS_REGPARM3 TestBit_83323c(int index, int /*edx*/, int /*ecx*/,
                                const unsigned char* bits) {
    const int byte = bits[index / 8];
    const unsigned char mask =
        static_cast<unsigned char>(1u << ((index % 8) & 31));
    return byte & mask;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00831b5b, nfs::audio::Byte7_831b5b);
NFS_DIAGNOSTIC_CODE(0x00831b5b, nfs::audio::Byte7_831b5b);
NFS_BIND_CODE(0x00831b6f, nfs::audio::Bit1_831b6f);
NFS_DIAGNOSTIC_CODE(0x00831b6f, nfs::audio::Bit1_831b6f);
NFS_BIND_CODE(0x00831b88, nfs::audio::Bit3_831b88);
NFS_DIAGNOSTIC_CODE(0x00831b88, nfs::audio::Bit3_831b88);
NFS_BIND_CODE(0x00831ba2, nfs::audio::Bit5_831ba2);
NFS_DIAGNOSTIC_CODE(0x00831ba2, nfs::audio::Bit5_831ba2);
NFS_BIND_CODE(0x00831bc3, nfs::audio::Entry_831bc3);
NFS_DIAGNOSTIC_CODE(0x00831bc3, nfs::audio::Entry_831bc3);
NFS_BIND_CODE(0x0083323c, nfs::audio::TestBit_83323c);
NFS_DIAGNOSTIC_CODE(0x0083323c, nfs::audio::TestBit_83323c);
