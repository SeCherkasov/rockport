#include "game/math/geometry/geometry_kernels.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::math {

// ============================================================== math ====

// 0x00401930. The squared distance between two points of three floats.
//
// Keep the original Z/Y/X operand order and duplicate products. This also
// preserves the five-slot peak, exception order and wide ST0 answer.
long double SquaredDistance_401930(const float* left, const float* right) {
    return geometry::SquaredDistance(left,right);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00401930, nfs::math::SquaredDistance_401930);
NFS_DIAGNOSTIC_CODE(0x00401930, nfs::math::SquaredDistance_401930);
NFS_BIND_CODE(0x00401510, nfs::math::SquaredDistance_401930);
NFS_DIAGNOSTIC_CODE(0x00401510, nfs::math::SquaredDistance_401930);

// The four original 47-byte bodies have identical instructions and operands.
NFS_BIND_CODE(0x00401540, nfs::math::SquaredDistance_401930);
NFS_DIAGNOSTIC_CODE(0x00401540, nfs::math::SquaredDistance_401930);
NFS_BIND_CODE(0x00401960, nfs::math::SquaredDistance_401930);
NFS_DIAGNOSTIC_CODE(0x00401960, nfs::math::SquaredDistance_401930);
