#include "game/math/geometry/geometry_kernels.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Project, zSim.obj.

// zSim.obj: the nearest point of a segment to a query point.

namespace nfs::ai {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006E9400, 131 bytes. The parameter is the dot product of (query -
// origin) with `delta`, summed z, y, x, times `scale` (the inverse squared
// length). Wide, it is tested against 1 (0x0089096C, mask 0x5 with jp:
// not below 1, or not a number, gives 1); otherwise the float rounded into
// the second argument's slot is kept when above 0 (0x00890968, mask 0x41)
// and 0 is taken instead. `nearest` = parameter * delta + origin, each
// component rounded. Cdecl, five stack words.
void Project_6e9400(const float* query, const float* origin, float scale,
                    const float* delta, float* nearest) {
    ::nfs::math::geometry::Project(query,origin,scale,delta,nearest);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x006e9400, nfs::ai::Project_6e9400);
NFS_DIAGNOSTIC_CODE(0x006e9400, nfs::ai::Project_6e9400);
