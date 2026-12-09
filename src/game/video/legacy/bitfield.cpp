#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// A field of bits off the coefficient decoder's cursor (video/
// huffcoeffs.cpp): {bits left in the word, the word, the byte cursor}, the
// word loaded big-endian and read from the top.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00806FFE, 90 bytes. The cursor in eax (`mov esi,[eax]` at 0x00806FFF),
// the count in ecx (`sub ecx,esi` at 0x0080700F), edx not read; nothing on
// the stack, bare `ret`, the field in eax -- regparm(3), as huffcoeffs.cpp
// declares it. The one caller 0x008080D7 loads `push N; pop ecx` and
// `mov eax,esi`.
//
// 0x00806FFF..0x0080700B: the word is masked to the bits left, through the
//   table of masks at 0x008C4D90 indexed by that count.
// 0x0080700F..0x00807046: short of bits, what is left becomes the high part
//   (`shl edx,cl`, the shortfall modulo 32), and the next four bytes the
//   word, most significant first; the cursor moves by four and the
//   shortfall less 32 stands in for it.
// 0x0080704A..0x00807053: the bits left are the negated shortfall, and the
//   answer is the word shifted down by them (`shr eax,cl`, modulo 32), with
//   the high part or'd in.
unsigned NFS_REGPARM3 Bits_806ffe(void* cursor, unsigned /*unused_edx*/,
                                  int count) {
    const unsigned left = At<unsigned>(cursor, 0x0);
    At<unsigned>(cursor, 0x4) &=
        reinterpret_cast<const unsigned*>(NFS_AT(rdata_008C4D90))[left];
    int shortfall = count - static_cast<int>(left);
    unsigned high = 0;
    if (shortfall > 0) {
        high = At<unsigned>(cursor, 0x4) << (shortfall & 31);
        const unsigned char* const bytes =
            At<const unsigned char*>(cursor, 0x8);
        unsigned word = bytes[0];
        word = (word << 8) + bytes[1];
        word = (word << 8) + bytes[2];
        word = (word << 8) + bytes[3];
        At<unsigned>(cursor, 0x4) = word;
        At<const unsigned char*>(cursor, 0x8) = bytes + 4;
        shortfall -= 0x20;
    }
    const int remaining = -shortfall;
    At<int>(cursor, 0x0) = remaining;
    return (At<unsigned>(cursor, 0x4) >> (remaining & 31)) | high;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00806ffe, nfs::video::Bits_806ffe);
NFS_DIAGNOSTIC_CODE(0x00806ffe, nfs::video::Bits_806ffe);
