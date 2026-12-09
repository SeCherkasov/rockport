#include "game/video/decoder/vp6_macroblock_decoder.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::video {
int DecodeBool_80710b(unsigned char* coder, unsigned probability);

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

inline unsigned Address(const void* place) {
    unsigned value = reinterpret_cast<unsigned>(place);
    __asm__("" : "+r"(value));
    return value;
}

// Every field this function touches is one machine word, and the original
// reads none of them as anything but one, so they are all spelled the same
// way here -- including the ones that hold addresses.
using StepFn = int(void*, int, int, int);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00807DC3 -- lay out the six passes of one tile and run them.
//
// cdecl, bare `ret`, three stack arguments: the drawing state, and the column
// and row of the tile. Every callee is cdecl too, and the one caller
// (0x00800ECC) throws the answer away -- the last pass's answer is passed
// through all the same, because that is what the original leaves in eax.
//
// The first thing chosen is the palette at +0xC8, and only when +0x1DC says
// there is one to choose. Rows past the third shift the level the palette is
// picked at: away from the top by half of it when a palette already stands,
// and toward the top by half of what is left when none does.
//
// The six passes then run in two groups of four and two. The whole of the
// per-pass state lives in the object -- the source at +0xBC, the run at +0xC0,
// the table at +0xC4, the destination at +0x70 and the two steps at +0x64 and
// +0x68 -- and each pass rewrites just the fields it changes before calling
// 0x008079C1 with its own number. The stride between the first four is eight
// when a palette stands and one when none does, which is also what decides
// whether the pitch at +0x1B8 is doubled into +0x74.
//
// The first argument slot is reused as that stride: MSVC 7.1 spends argument
// slots as locals once their arguments are dead, and the column and row are
// read afresh out of their own slots at every call.
int Vp6MacroblockDecoder::DecodePasses(void* self, int row, int column) {
    unsigned char* const s = static_cast<unsigned char*>(self);

    if (At<unsigned>(s, 0x1dc) == 0) {
        At<unsigned>(s, 0xc8) = 0;
    } else {
        unsigned char level = s[0x6ec];
        if (static_cast<unsigned>(column) > 3u) {
            if (At<unsigned>(s, 0xc8) != 0) {
                level = static_cast<unsigned char>(level -
                                                   (level >> 1));
            } else {
                const int room = 0x100 - static_cast<int>(level);
                level = static_cast<unsigned char>(
                    level + static_cast<unsigned char>(room >> 1));
            }
        }
        At<unsigned>(s, 0xc8) =
            static_cast<unsigned>(DecodeBool_80710b(s + 0x150, level));
    }

    if (s[0x1ac] == 0) {
        At<unsigned>(s, 8) = 1;
    } else {
        DecodeModeAndMotion(self, row, column);
    }

    const unsigned pitch = At<unsigned>(s, 0x1b8);
    unsigned stride;
    if (At<unsigned>(s, 0xc8) == 0) {
        stride = 8;
        At<unsigned>(s, 0x74) = pitch;
    } else {
        stride = 1;
        At<unsigned>(s, 0x74) = pitch * 2;
    }

    const unsigned across = static_cast<unsigned>(column) << 4;
    const unsigned down = static_cast<unsigned>(column) << 5;

    At<unsigned>(s, 0xc4) = Address(s + 0x124);
    At<unsigned>(s, 0x64) = static_cast<unsigned>(row) << 4;

    const unsigned base =
        At<unsigned>(s, 0x64) * pitch + At<unsigned>(s, 0x21c) + across;
    At<unsigned>(s, 0x78) = 0;
    At<unsigned>(s, 0x70) = base;

    At<unsigned>(s, 0xbc) = At<unsigned>(s, 0x10c) + down;
    At<unsigned>(s, 0x7c) = 2;
    At<unsigned>(s, 0x80) = 3;
    At<unsigned>(s, 0x88) = pitch;
    At<unsigned>(s, 0x68) = across;
    At<unsigned>(s, 0xc0) = Address(s + 0xcc);
    DecodeBlock(self, row, column, 0);

    At<unsigned>(s, 0x70) += 8;
    At<unsigned>(s, 0x68) += 8;
    At<unsigned>(s, 0xbc) = At<unsigned>(s, 0x10c) + down + 0x10;
    At<unsigned>(s, 0xc0) = Address(s + 0xcc);
    DecodeBlock(self, row, column, 1);

    At<unsigned>(s, 0x68) -= 8;
    At<unsigned>(s, 0x70) = At<unsigned>(s, 0x1b8) * stride + base;
    At<unsigned>(s, 0x64) += stride;
    At<unsigned>(s, 0xbc) = At<unsigned>(s, 0x10c) + down;
    At<unsigned>(s, 0xc0) = Address(s + 0xdc);
    DecodeBlock(self, row, column, 2);

    At<unsigned>(s, 0x70) += 8;
    At<unsigned>(s, 0x68) += 8;
    At<unsigned>(s, 0xbc) = At<unsigned>(s, 0x10c) + down + 0x10;
    At<unsigned>(s, 0xc0) = Address(s + 0xdc);
    DecodeBlock(self, row, column, 3);

    const unsigned second = At<unsigned>(s, 0x1bc);
    At<unsigned>(s, 0x88) = second;
    At<unsigned>(s, 0x74) = second;
    At<unsigned>(s, 0x64) = static_cast<unsigned>(row) << 3;
    At<unsigned>(s, 0x68) = static_cast<unsigned>(column) << 3;
    At<unsigned>(s, 0x70) = At<unsigned>(s, 0x64) * second +
                            At<unsigned>(s, 0x220) + At<unsigned>(s, 0x68);
    At<unsigned>(s, 0xbc) = At<unsigned>(s, 0x110) + across;
    At<unsigned>(s, 0xc0) = Address(s + 0xec);
    At<unsigned>(s, 0x7c) = 3;
    At<unsigned>(s, 0x80) = 7;
    At<unsigned>(s, 0xc4) = Address(s + 0x12c);
    At<unsigned>(s, 0x78) = 1;
    DecodeBlock(self, row, column, 4);

    At<unsigned>(s, 0xbc) = At<unsigned>(s, 0x114) + across;
    At<unsigned>(s, 0xc0) = Address(s + 0xfc);
    At<unsigned>(s, 0x70) = At<unsigned>(s, 0x74) * At<unsigned>(s, 0x64) +
                            At<unsigned>(s, 0x224) + At<unsigned>(s, 0x68);
    At<unsigned>(s, 0xc4) = Address(s + 0x134);
    At<unsigned>(s, 0x78) = 2;
    // The last pass exposes its physical EAX rather than a C++ result.
    return ::nfs::CodeAt<StepFn>(0x008079c1u)(self, row, column, 5);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00807dc3, nfs::video::Vp6MacroblockDecoder::DecodePasses);
NFS_DIAGNOSTIC_CODE(0x00807dc3, nfs::video::Vp6MacroblockDecoder::DecodePasses);
