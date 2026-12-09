#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double NFS_THISCALL WWorldPos_HeightAtPoint(void* self, const float* point);
}  // namespace nfs::math



// IsAboveGround, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace
// 0x00669FB0, 98 bytes. Whether the body stands on or above the ground:
// the interface at +0x2C gives its position (slot +0x60) and its world
// position (slot +0x4C), which finds the closest face under the point
// (0x00789190, thiscall, point and 1). Without a face (bit 0 of +0x30)
// the answer is false. Otherwise the height of the face under the point
// (0x00768200) is rounded to a float (`fstp` at 0x00669FEB) and compared
// with the WIDE sum of the point's y and the answer of slot +0x14 of the
// object from slot +0x54: false only when the sum is less (mask 0x5 with
// `jnp` at 0x0066A002; unordered answers true). Thiscall, bare `ret`.
using Ground669fb0PointFn = float* NFS_THISCALL(void* self);
using Ground669fb0PosFn = void* NFS_THISCALL(void* self);
using Ground669fb0FindFn = unsigned NFS_THISCALL(void* self,
                                                 const float* point,
                                                 int mode);
using Ground669fb0ObjectFn = void* NFS_THISCALL(void* self);
using Ground669fb0HeightFn = long double NFS_THISCALL(void* self,
                                                      const float* point);
using Ground669fb0OffsetFn = long double NFS_THISCALL(void* self);

bool NFS_THISCALL IsAboveGround_669fb0(void* self) {
    void* const part = static_cast<unsigned char*>(self) + 0x2c;
    float* const point = Slot<Ground669fb0PointFn>(part, 0x60)(part);
    void* const position = Slot<Ground669fb0PosFn>(part, 0x4c)(part);
    ::nfs::CodeAt<Ground669fb0FindFn>(0x00789190u)(position, point, 1);
    if ((At<unsigned char>(position, 0x30) & 1u) == 0) {
        return false;
    }
    void* const object = Slot<Ground669fb0ObjectFn>(part, 0x54)(part);
    volatile float height = static_cast<float>(
        ::nfs::Named<Ground669fb0HeightFn>(&::nfs::math::WWorldPos_HeightAtPoint)(position, point));
    const long double top =
        Slot<Ground669fb0OffsetFn>(object, 0x14)(object) + point[1];
    return !(top < height);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00669fb0, nfs::car::IsAboveGround_669fb0);
NFS_DIAGNOSTIC_CODE(0x00669fb0, nfs::car::IsAboveGround_669fb0);
