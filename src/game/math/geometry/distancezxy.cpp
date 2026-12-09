#include "game/math/geometry/geometry_kernels.h"
#include "game/math/geometry/geometry_kernels.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/database.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/tree.h"
#include "game/stl/legacy/xlen.h"
#include "game/camera/legacy/tcubic3d.h"


namespace nfs::sweep25 {

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ::nfs::math::SquareRootRawFn;

// ---------------------------------------------------------------------------
// 0x0040FF20 and 0x0040FF60: the distance between two three-float points. The
// three differences are taken first and squared afterwards, and the order the
// squares are added in is the one the register stack forces: z, then x, then
// y. 0x004100E0 is the same function with x and z swapped in that sum, which
// is why it is spelled out separately rather than shared -- floating-point
// addition is not associative and the two do not always answer alike.
float DistanceZXY(const float* left, const float* right) {
    return ::nfs::math::geometry::Distance3D(left,right,false);
}

// 0x004100E0.
long double DistanceXZY(const float* left, const float* right) {
    return ::nfs::math::geometry::Distance3DRaw(left,right,true);
}

// ---------------------------------------------------------------------------
// 0x0046FEA0 and 0x0046FEE0: the length of a four-float vector. The original
// stores the sum into its own argument slot and tails into the square root;
// the pair of moves through eax between the store and the jump is MSVC's and
// does nothing.
float LengthOfFour(const float* value) {
    return ::nfs::math::geometry::LengthFour(value);
}

// 0x0046C1F0: three fields 0x2C apart into a three-dword answer.
void* NFS_THISCALL tCubic3D_GetVal(void* self, unsigned* out) {
    auto* const tCubic3D = static_cast<::nfs::camera::tCubic3D*>(self);
    out[0] = tCubic3D->field_0;
    out[1] = tCubic3D->field_2c;
    out[2] = tCubic3D->field_58;
    return out;
}

}  // namespace nfs::sweep25

NFS_BIND_CODE(0x0040ff20, nfs::sweep25::DistanceZXY);
NFS_DIAGNOSTIC_CODE(0x0040ff20, nfs::sweep25::DistanceZXY);
NFS_BIND_CODE(0x0040ff60, nfs::sweep25::DistanceZXY);
NFS_DIAGNOSTIC_CODE(0x0040ff60, nfs::sweep25::DistanceZXY);
NFS_BIND_CODE(0x004100e0, nfs::sweep25::DistanceXZY);
NFS_DIAGNOSTIC_CODE(0x004100e0, nfs::sweep25::DistanceXZY);

NFS_BIND_CODE(0x0046fea0, nfs::sweep25::LengthOfFour);
NFS_DIAGNOSTIC_CODE(0x0046fea0, nfs::sweep25::LengthOfFour);
NFS_BIND_CODE(0x0046fee0, nfs::sweep25::LengthOfFour);
NFS_DIAGNOSTIC_CODE(0x0046fee0, nfs::sweep25::LengthOfFour);
NFS_BIND_CODE(0x0046c1f0, nfs::sweep25::tCubic3D_GetVal);
NFS_DIAGNOSTIC_CODE(0x0046c1f0, nfs::sweep25::tCubic3D_GetVal);
NFS_BIND_CODE(0x006517f0, nfs::sweep25::tCubic3D_GetVal);
NFS_DIAGNOSTIC_CODE(0x006517f0, nfs::sweep25::tCubic3D_GetVal);
