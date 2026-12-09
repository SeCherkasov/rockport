#include "game/math/geometry/geometry_kernels.h"
#include <stdarg.h>
#include "core/field.h"
#include "core/fill.h"
#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"


namespace nfs::sweep06 {

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ::nfs::math::SquareRootRawFn;

// 0x004100A0, cdecl, two arguments (pointers to three floats each), bare
// ret: componentwise difference, sum of squares, then a tail call into
// 0x005C5E80 -- already restored as nfs::math::SquareRootRaw -- on the
// result. A plain 3D distance.
long double Distance_4100a0(const float* a, const float* b) {
    return ::nfs::math::geometry::Distance3DRaw(a,b,true);
}

}  // namespace nfs::sweep06

NFS_BIND_CODE(0x004100a0, nfs::sweep06::Distance_4100a0);
NFS_DIAGNOSTIC_CODE(0x004100a0, nfs::sweep06::Distance_4100a0);
