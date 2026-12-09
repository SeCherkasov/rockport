#include "core/hook.h"
#include "core/original.h"

// MultiplyIntoBlock, EA library unit 19.

namespace nfs::video {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x008174EF -- multiply two arrays of eleven signed 16-bit values into a
// sparse 0x84-byte block.
//
// cdecl, three arguments, `ret` with no operand. The destination is the third.
//
// The block is cleared first -- `rep stosd` of 0x20 words, 128 bytes -- and
// then eleven products are written. Note that the last of them lands at +0x80,
// four bytes past what was cleared, so the destination is 0x84 bytes and not
// 0x80: writing the clear as 0x20 words rather than 0x21 is deliberate in the
// original and is kept.
//
// The destination offsets are not in order, and the order is the whole content
// of the function:
//
//     source 0x00 0x02 0x04 0x06 0x08 0x0A 0x0C 0x0E 0x10 0x12 0x14
//     dest   0x00 0x04 0x20 0x40 0x24 0x08 0x0C 0x28 0x44 0x60 0x80
//
// Both factors are sign-extended from 16 bits before the multiply, and the
// product is stored as a full word.
//
// The clear is written out rather than looped: at -O3 a loop becomes memset,
// and the original makes no call there.
// ---------------------------------------------------------------------------
void MultiplyIntoBlock_8174ef(const short* left, const short* right, void* block) {
    At<int>(block, 0x00) = 0;  At<unsigned>(block, 0x04) = 0u;
    At<int>(block, 0x08) = 0;  At<unsigned>(block, 0x0c) = 0u;
    At<int>(block, 0x10) = 0;  At<unsigned>(block, 0x14) = 0u;
    At<int>(block, 0x18) = 0;  At<unsigned>(block, 0x1c) = 0u;
    At<int>(block, 0x20) = 0;  At<unsigned>(block, 0x24) = 0u;
    At<int>(block, 0x28) = 0;  At<unsigned>(block, 0x2c) = 0u;
    At<int>(block, 0x30) = 0;  At<unsigned>(block, 0x34) = 0u;
    At<int>(block, 0x38) = 0;  At<unsigned>(block, 0x3c) = 0u;
    At<int>(block, 0x40) = 0;  At<unsigned>(block, 0x44) = 0u;
    At<int>(block, 0x48) = 0;  At<unsigned>(block, 0x4c) = 0u;
    At<int>(block, 0x50) = 0;  At<unsigned>(block, 0x54) = 0u;
    At<int>(block, 0x58) = 0;  At<unsigned>(block, 0x5c) = 0u;
    At<int>(block, 0x60) = 0;  At<unsigned>(block, 0x64) = 0u;
    At<int>(block, 0x68) = 0;  At<unsigned>(block, 0x6c) = 0u;
    At<int>(block, 0x70) = 0;  At<unsigned>(block, 0x74) = 0u;
    At<int>(block, 0x78) = 0;  At<unsigned>(block, 0x7c) = 0u;

    At<int>(block, 0x00) = static_cast<int>(left[0]) * static_cast<int>(right[0]);
    At<int>(block, 0x04) = static_cast<int>(left[1]) * static_cast<int>(right[1]);
    At<int>(block, 0x20) = static_cast<int>(left[2]) * static_cast<int>(right[2]);
    At<int>(block, 0x40) = static_cast<int>(left[3]) * static_cast<int>(right[3]);
    At<int>(block, 0x24) = static_cast<int>(left[4]) * static_cast<int>(right[4]);
    At<int>(block, 0x08) = static_cast<int>(left[5]) * static_cast<int>(right[5]);
    At<int>(block, 0x0c) = static_cast<int>(left[6]) * static_cast<int>(right[6]);
    At<int>(block, 0x28) = static_cast<int>(left[7]) * static_cast<int>(right[7]);
    At<int>(block, 0x44) = static_cast<int>(left[8]) * static_cast<int>(right[8]);
    At<int>(block, 0x60) = static_cast<int>(left[9]) * static_cast<int>(right[9]);
    At<int>(block, 0x80) = static_cast<int>(left[10]) * static_cast<int>(right[10]);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008174ef, nfs::video::MultiplyIntoBlock_8174ef);
NFS_DIAGNOSTIC_CODE(0x008174ef, nfs::video::MultiplyIntoBlock_8174ef);
