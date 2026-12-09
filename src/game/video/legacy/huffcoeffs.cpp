#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
unsigned NFS_REGPARM3 NextBit_8070c1(void* cursor);
}  // namespace nfs::video



// Coefficients of one 8x8 block read with the Huffman tables of the decoder
// (the other coefficient reader, 0x00800A34, is the arithmetic-coded one);
// its only caller is 0x008079C1, which picks between the two by the flag at
// decoder+0x4524.
//
// The bit reader lives at decoder+0x190: +0x0 the bits left in the current
// word (signed), +0x4 the word, +0x8 the next byte of the stream, read four
// bytes big-endian at a time. 0x008070C1 takes one bit and 0x00806FFE takes
// ecx bits, both with the reader in eax (MSVC's own convention: eax, then
// ecx; neither reads edx, both leave esi/edi/ebx alone). A symbol is looked
// up in a 64-entry table of words by the next six bits (length in the top
// four bits); an odd word is the symbol, an even one enters a tree of
// 12-byte nodes {left, right, -} walked one bit at a time until an odd node.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x008070C1: one bit. 0x00806FFE: `count` bits. Both regparm: the reader
// in eax, edx unused, the count in ecx; caller cleans nothing.
using Bit8080d7Fn = unsigned NFS_REGPARM3(void* reader);
using Bits8080d7Fn = unsigned NFS_REGPARM3(void* reader, unsigned unused_edx,
                                           unsigned count);

namespace {

// The next six bits of the reader without taking them (0x0080810A..
// 0x00808151). `shl` takes its count modulo 32, and so does this.
inline __attribute__((always_inline)) unsigned Peek8080d7(void* reader) {
    const int left = At<int>(reader, 0x0u);
    const unsigned bits =
        ((1u << (static_cast<unsigned>(left) & 31u)) - 1u) &
        At<unsigned>(reader, 0x4u);
    if (static_cast<unsigned>(left) >= 6u) {
        return bits >> (left - 6);
    }
    const unsigned next = *At<const unsigned char*>(reader, 0x8u);
    return ((bits << 8) | next) >> (left + 2);
}

// Takes the entry's length (its top four bits) and reloads the word when
// the count goes negative (0x00808154..0x00808191).
inline __attribute__((always_inline)) void Take8080d7(
    void* reader, const unsigned short* entry) {
    const int left = At<int>(reader, 0x0u) - (*entry >> 12);
    At<int>(reader, 0x0u) = left;
    if (left < 0) {
        const unsigned char* const next =
            At<const unsigned char*>(reader, 0x8u);
        const unsigned word =
            ((((static_cast<unsigned>(next[0]) << 8) + next[1]) << 8) +
             next[2]) << 8;
        At<int>(reader, 0x0u) = left + 0x20;
        At<unsigned>(reader, 0x4u) = word + next[3];
        At<const unsigned char*>(reader, 0x8u) = next + 4;
    }
}

// One symbol: the six-bit table at `table`, the tree at `tree`
// (0x00808154..0x008081EA). Only bits 1..7 of the walked value index the
// tree, so the stale upper bits the original ors in never reach it.
inline __attribute__((always_inline)) unsigned Symbol8080d7(
    void* reader, const unsigned short* table, const unsigned char* tree) {
    const unsigned short* const entry = table + Peek8080d7(reader);
    Take8080d7(reader, entry);
    unsigned value = *entry;
    if ((value & 1u) != 0) {
        return (value >> 1) & 0x1fu;
    }
    value &= 0x3eu;
    do {
        const unsigned bit =
            ::nfs::Named<Bit8080d7Fn>(&::nfs::video::NextBit_8070c1)(reader);
        const unsigned* const node = reinterpret_cast<const unsigned*>(
            tree + ((value >> 1) & 0x7fu) * 12u);
        value = bit != 0 ? node[1] : node[0];
    } while ((value & 1u) == 0);
    return (value >> 1) & 0x7fu;
}

// The length of a run of blocks with nothing coded (0x00808206..
// 0x0080824C, again at 0x008084FD..0x00808543).
inline __attribute__((always_inline)) unsigned RunLength8080d7(void* reader) {
    unsigned length =
        ::nfs::CodeAt<Bits8080d7Fn>(0x00806ffeu)(reader, 0u, 2u) + 1u;
    if (length == 3u) {
        length = ::nfs::CodeAt<Bits8080d7Fn>(0x00806ffeu)(reader, 0u, 2u) + 3u;
    } else if (length == 4u) {
        if (::nfs::Named<Bit8080d7Fn>(&::nfs::video::NextBit_8070c1)(reader) != 0) {
            length =
                ::nfs::CodeAt<Bits8080d7Fn>(0x00806ffeu)(reader, 0u, 6u) + 11u;
        } else {
            length =
                ::nfs::CodeAt<Bits8080d7Fn>(0x00806ffeu)(reader, 0u, 2u) + 7u;
        }
    }
    return length;
}

// A coefficient of symbol `symbol` (1..10): its base from 0x008C4B98, the
// extra bits for symbols above four (symbol-4 up to nine, eleven past it),
// then a sign bit; ((-s) ^ v) + s negates when the bit is set.
inline __attribute__((always_inline)) int Level8080d7(void* reader,
                                                      unsigned symbol,
                                                      int* magnitude) {
    int level = reinterpret_cast<const int*>(NFS_AT(rdata_008C4B98))[symbol];
    if (static_cast<int>(symbol) > 4) {
        const unsigned count =
            static_cast<int>(symbol) > 9 ? 11u : symbol - 4u;
        level += static_cast<int>(
            ::nfs::CodeAt<Bits8080d7Fn>(0x00806ffeu)(reader, 0u, count));
    }
    const unsigned sign = ::nfs::Named<Bit8080d7Fn>(&::nfs::video::NextBit_8070c1)(reader);
    *magnitude = level;
    return static_cast<int>((0u - sign) ^ static_cast<unsigned>(level)) +
           static_cast<int>(sign);
}

}  // namespace

// 0x008080D7, 1156 bytes. Reads the coefficients of one block into `out`
// (64 shorts, placed through the scan order at decoder+0x580) for plane
// `plane` (0 or 1: it picks the run counters at +0x4528/+0x4530 and the
// tables). The DC coefficient comes first (tables at +((plane+0x62)<<7),
// trees at +0xA24); symbol 0 there starts a run of blocks without DC, 11
// ends the block. Each AC coefficient picks its tables by the band of its
// position (0x008C4BC8), the plane and the context left by the previous
// one (0 after a zero run, 1 after a one, 2 after more); symbol 0 is a
// zero run (tables by position below or from six), 11 ends the block and,
// right after DC, starts a run of blocks without AC. Answers the byte at
// decoder+0x5FF+position (only al is read by the caller). Cdecl, bare
// `ret`; the first argument's slot holds the position after 0x008080F7.
unsigned char Decode_8080d7(void* decoder, short* out, int plane) {
    unsigned char* const base = static_cast<unsigned char*>(decoder);
    void* const reader = base + 0x190;
    int position = 1;
    int context;

    // 0x008080E6..0x00808105: the DC run counter.
    int* const dcRun = reinterpret_cast<int*>(base + 0x4528 + plane * 4);
    if (*dcRun > 0) {
        *dcRun = *dcRun - 1;
        context = 0;
    } else {
        // 0x0080810A..0x008081FC.
        const unsigned symbol = Symbol8080d7(
            reader,
            reinterpret_cast<const unsigned short*>(base +
                                                    ((plane + 0x62) << 7)),
            base + 0xa24 + plane * 0x90);
        if (symbol == 11u) {
            return base[0x5ff + position];
        }
        if (symbol == 0u) {
            // 0x00808206..0x00808252.
            *dcRun = static_cast<int>(RunLength8080d7(reader)) - 1;
            context = 0;
        } else {
            // 0x00808256..0x0080828C.
            int magnitude;
            out[0] = static_cast<short>(Level8080d7(reader, symbol,
                                                    &magnitude));
            context = magnitude > 1 ? 2 : 1;
        }
    }

    // 0x00808290..0x008082A3: the AC run counter.
    int* const acRun = reinterpret_cast<int*>(base + 0x4530 + plane * 4);
    if (*acRun > 0) {
        *acRun = *acRun - 1;
        return base[0x5ff + position];
    }

    for (;;) {
        // 0x008082A8..0x0080838F.
        const int table =
            reinterpret_cast<const int*>(NFS_AT(rdata_008C4BC8))[position] +
            (plane + context * 2) * 6;
        const unsigned symbol = Symbol8080d7(
            reader,
            reinterpret_cast<const unsigned short*>(base +
                                                    ((table + 0x64) << 7)),
            base + 0x1a74 + table * 0x90);
        if (symbol == 0u) {
            // 0x0080839C..0x0080849D: a run of zeros.
            const int far = position >= 6 ? 1 : 0;
            const unsigned run = Symbol8080d7(
                reader,
                reinterpret_cast<const unsigned short*>(base +
                                                        ((far + 0x88) << 7)),
                base + 0x2fb0 + far * 0xa8);
            if (run < 8u) {
                position += static_cast<int>(run);
            } else {
                position += static_cast<int>(
                    ::nfs::CodeAt<Bits8080d7Fn>(0x00806ffeu)(reader, 0u,
                                                             6u)) + 8;
            }
            context = 0;
        } else if (symbol == 11u) {
            // 0x008084F7..0x0080854A.
            if (position == 1) {
                *acRun = static_cast<int>(RunLength8080d7(reader)) - 1;
            }
            return base[0x5ff + position];
        } else {
            // 0x008084A6..0x008084E5.
            int magnitude;
            const int level = Level8080d7(reader, symbol, &magnitude);
            out[base[0x580 + position]] = static_cast<short>(level);
            context = magnitude > 1 ? 2 : 1;
        }
        // 0x008084E6..0x008084F2.
        ++position;
        if (position >= 0x40) {
            break;
        }
    }
    return base[0x5ff + position];
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008080d7, nfs::video::Decode_8080d7);
NFS_DIAGNOSTIC_CODE(0x008080d7, nfs::video::Decode_8080d7);
