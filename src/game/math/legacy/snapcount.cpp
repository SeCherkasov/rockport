#include "game/math/legacy/snap_grid.h"
#if defined(__i386__)
#include "core/hook.h"
#include "core/original.h"
// An unreferenced zMisc.obj leaf over Snap_6548c0 (0x006548C0), which snaps
// the count at `this` to a grid and answers it in seconds, wide. Placed by
// content: the answer is turned back into a count of 1/4000 units, rounded
// to nearest.

namespace nfs::math {
// 0x00654950, 36 bytes. The count at `this` becomes the snapped value
// times 4000 (0x00893718) plus one half (0x008933D4), all wide, truncated
// by _ftol (0x007C4B80). Thiscall, one float, `ret 0x4`.
void NFS_THISCALL SnapCount_654950(int* self, unsigned scaleBits) {
    *self = SnappedGridCount(*self, __builtin_bit_cast(float, scaleBits));
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00654950, nfs::math::SnapCount_654950);
NFS_DIAGNOSTIC_CODE(0x00654950, nfs::math::SnapCount_654950);

#else
namespace nfs::math {
void SnapCount_654950(int* self, unsigned scaleBits) {
    *self = SnappedGridCount(*self, __builtin_bit_cast(float, scaleBits));
}
}
#endif
