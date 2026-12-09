#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// LerpFourWords, zFEng.obj.

namespace nfs::frontend {
// 0x005AEBF0. Walks four whole numbers from `from` towards `to` by the
// fraction `t` and lands them on `out`, each with the matching word of
// `offset` added.
//
// Rounding is the half the original adds before the truncation, and the
// truncation is the one `_ftol` does -- towards zero, which is why the half
// rounds a negative step the other way. Both are spelled here the way they
// stand there.
void LerpFourWords_5aebf0(const int* from, const int* to, float t,
                          const int* offset, int* out) {
    // The four are written out one by one because the original writes them out
    // one by one, and because the arithmetic between them is done on the stack
    // of the coprocessor rather than in a register that a loop could carry.
    out[0] = static_cast<int>(static_cast<double>(to[0] - from[0]) * t + 0.5) +
             offset[0] + from[0];
    out[1] = static_cast<int>(static_cast<double>(to[1] - from[1]) * t + 0.5) +
             offset[1] + from[1];
    out[2] = static_cast<int>(static_cast<double>(to[2] - from[2]) * t + 0.5) +
             offset[2] + from[2];
    out[3] = static_cast<int>(static_cast<double>(to[3] - from[3]) * t + 0.5) +
             offset[3] + from[3];
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005aebf0, nfs::frontend::LerpFourWords_5aebf0);
NFS_DIAGNOSTIC_CODE(0x005aebf0, nfs::frontend::LerpFourWords_5aebf0);
