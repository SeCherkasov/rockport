#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// The DC-only inverse transform of the plain VP6 routine set, installed in
// both transform tables 0x009C6960 and 0x009C6840 by video/blockroutines.cpp.

namespace nfs::video {

// 0x0081785E, 47 bytes. The block's only coefficient times its dequant
// factor (both signed 16-bit), plus 15, shifted right 5 (arithmetic); the
// low 16 bits fill all 64 words of `output` (32 dwords, `rep stosd`).
// Cdecl, bare `ret`.
void TransformDc_81785e(const short* coefficient, const short* factor,
                        short* output) {
    const int value = (coefficient[0] * factor[0] + 15) >> 5;
    const unsigned half = static_cast<unsigned short>(value);
    ::nfs::FillWords(output, (half << 16) | half, 0x20);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x0081785e, nfs::video::TransformDc_81785e);
NFS_DIAGNOSTIC_CODE(0x0081785e, nfs::video::TransformDc_81785e);
