#include "game/math/geometry/geometry_kernels.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// WWorldMath_IntersectCircle, zWorld2.obj.

namespace nfs::math {
namespace {
// Every call the originals make is written as `CodeAt` on the address they
// call, and never as the name of our own body at it. Four of the five below
// are ours already -- three in src/game/math, one in this very file -- and
// calling any of them by name would be a different thing: an address the
// module has yielded to a neighbouring plugin runs the neighbour's code, and
// only a call through the address follows it there. The fifth is still the
// game's, and the spelling does not have to change on the day it stops being.
using SquareRootFn = long double(float);                               // 0x005c5e80

}  // namespace

// 0x00767400. Where a segment crosses a circle, as the two roots of the
// quadratic, both written out even when only one of them lies on the segment.
// The answer is whether either root does.
//
// Two shortcuts come first. If both endpoints are strictly inside the circle
// there is no crossing at all and both roots are written as zero -- the second
// one first, which is the order the original stores them in. If the segment has
// no length the same zeros are written, again with a true answer: the caller is
// told "the whole of it is at the crossing", not "there is none".
//
// The discriminant is compared while still in a register, but the square root
// is taken of the rounded float the original spilled -- the two are not the
// same number, and the spill is what feeds `fsqrt`.
bool WWorldMath_IntersectCircle(float first_x, float first_y, float second_x,
                               float second_y, float center_x, float center_y,
                               float radius, float* first, float* second) {
    return ::nfs::math::geometry::IntersectCircle(first_x,first_y,second_x,second_y,center_x,center_y,radius,first,second);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00767400, nfs::math::WWorldMath_IntersectCircle);
NFS_DIAGNOSTIC_CODE(0x00767400, nfs::math::WWorldMath_IntersectCircle);
