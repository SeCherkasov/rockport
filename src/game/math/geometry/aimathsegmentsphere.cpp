#include "game/math/geometry/geometry_kernels.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// AI_Math_SegmentSphereIntersect, zAI.obj.


namespace nfs::math {
namespace {
inline long double Wide(float value) { return value; }

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.


// 0x0040B280. Where a segment first enters a sphere, written to the fifth
// argument; false when it never does.
//
// The quadratic is the ordinary one, in the parameter along the segment rather
// than in distance, so the hit is accepted only for a parameter between zero
// and one and the near root is the only one taken. A segment shorter than the
// square root of five thousandths is refused outright rather than divided by.
//
// The centre and the start both get their squares summed separately and their
// inner product taken twice over, which is the original spelling out
// |start - centre| squared without a temporary.
bool AI_Math_SegmentSphereIntersect(const float* from, const float* to,
                           const float* centre, float radius, float* result) {
    return ::nfs::math::geometry::SegmentSphere(from,to,centre,radius,result);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0040b280, nfs::math::AI_Math_SegmentSphereIntersect);
NFS_DIAGNOSTIC_CODE(0x0040b280, nfs::math::AI_Math_SegmentSphereIntersect);
