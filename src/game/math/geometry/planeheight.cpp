#if defined(__i386__)
#include "game/math/geometry/geometry_kernels.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/legacy/wworldpos.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void NFS_THISCALL PublishUprightNormal_402690(void* self, float* result);
}  // namespace nfs::world



// 0x00768200. The height of a plane over a point, and the only thing twelve
// callers want from the triangle at +0x00/+0x10/+0x20: solve the plane for y
// at the point's x and z.
//
// The normal is not stored. It is recomputed on every call by 0x00402690,
// which writes three floats into this frame and is ours already
// (src/game/world/legacy/publishuprightnormal.cpp). Its middle component is the
// divisor, so a plane standing on edge has no answer, and the original says so
// by handing back its own y -- not zero, and not an error.
//
// Two things in the disassembly read as mistakes and are not.
//
// The flag at +0x30 is tested twice against the same bit, and the second test
// guards a branch that loads a straight-up normal (0, 1, 0) into the same
// three slots. MSVC inlined a helper whose two arms both survived; the second
// test cannot fail once the first has passed, so that arm is unreachable and
// there is no C++ that spells it. Nothing is lost: the arm computes
// `self.y - 0/1`, which is `self.y` again.
//
// The divisor is read back from the frame slot rather than kept on the
// register stack, so it is the rounded normal that divides while everything
// above it stays at the coprocessor's own width. That is why the sum and the
// two products are written wide here and only the divisor is a `float`.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline long double Wide(float value) { return value; }

// The original loads its zero from this cell at every exit that needs one.
float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace
}  // namespace nfs::math

namespace nfs::math {
namespace {

// 0x00402690, ours as nfs::world::PublishUprightNormal_402690. The original
// reaches it by address, so it is reached by address here too -- a call by
// name binds our own symbol and walks past whatever else is standing there.
using UprightNormalFn = void NFS_THISCALL(void* self, float* result);

}  // namespace

long double NFS_THISCALL WWorldPos_HeightAtPoint(void* self, const float* point) {
    auto* const pos = static_cast<::nfs::world::WWorldPos*>(self);
    if ((At<unsigned char>(self, 0x30) & 1u) == 0u) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }

    float normal[3];
    ::nfs::Named<UprightNormalFn>(&::nfs::world::PublishUprightNormal_402690)(self, normal);

    return geometry::HeightAtPoint(static_cast<const float*>(self),normal,point);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00768200, nfs::math::WWorldPos_HeightAtPoint);
NFS_DIAGNOSTIC_CODE(0x00768200, nfs::math::WWorldPos_HeightAtPoint);

#else
#include "game/world/collision/world_queries.h"
namespace nfs::math {
Calculation WWorldPos_HeightAtPoint(void* position,const float* point) {
    return nfs::world::WorldPositionHeight(*static_cast<nfs::world::WWorldPos*>(position),point);
}
}
#endif
