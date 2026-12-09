#include "game/math/geometry/geometry_kernels.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"

namespace nfs::math {

int CompareByFirstThenSecond(const float* const* first,
                             const float* const* second);


}  // namespace nfs::math

namespace nfs::shape21 {

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ::nfs::math::SquareRootRawFn;

// The distance between two points in the ground plane, the height ignored.
//
// The sum is worked out on the x87 stack and only then written to memory as a
// four-byte float, which is what rounds it; the two differences and the two
// products stay at the register's own width along the way. Writing the
// differences as `float` would round them as well and the answer would part
// company with the original in the last bits, so they are held as `long double`
// -- the type that names the x87 register on this target -- and the single
// rounding is the assignment to `sum`.
float Distance2D(const float* first, const float* second) {
    return ::nfs::math::geometry::Distance2D(first,second);
}

int cmph(const float* const* second, const float* const* first) {
    return ::nfs::math::CompareByFirstThenSecond(first, second);
}

}  // namespace nfs::shape21

NFS_BIND_CODE(0x0040ffa0, nfs::shape21::Distance2D);
NFS_DIAGNOSTIC_CODE(0x0040ffa0, nfs::shape21::Distance2D);
NFS_BIND_CODE(0x0040ffd0, nfs::shape21::Distance2D);
NFS_DIAGNOSTIC_CODE(0x0040ffd0, nfs::shape21::Distance2D);
NFS_BIND_CODE(0x00410120, nfs::shape21::Distance2D);
NFS_DIAGNOSTIC_CODE(0x00410120, nfs::shape21::Distance2D);
NFS_BIND_CODE(0x00410150, nfs::shape21::Distance2D);
NFS_DIAGNOSTIC_CODE(0x00410150, nfs::shape21::Distance2D);
NFS_BIND_CODE(0x007385c0, nfs::shape21::cmph);
NFS_DIAGNOSTIC_CODE(0x007385c0, nfs::shape21::cmph);
