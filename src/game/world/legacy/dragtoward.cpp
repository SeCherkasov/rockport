#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/file/legacy/file.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"
#include "game/string/string.h"
#include "game/world/parameters/parameteraccessorblendbydistance.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// DragToward, zWorld.obj.

namespace nfs::sweep19 {
namespace {
// fsqrt on what the caller left in st(0). sqrtf would be a library call, and
// there is no libm beside the game.
inline float Sqrt(float value) {
    float result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

}  // namespace

// 0x0074B760. Smooths a drag: with a previous point recorded at +0x24/+0x28
// and a non-zero `limit`, the distance to it is measured and the scale handed
// on is that distance over the limit, clamped at 1.0f. A first call (nothing
// at +0x2C) or a zero limit passes 1.0f through untouched. The point is then
// remembered.
void NFS_THISCALL DragToward_74b760(void* self, float across, float down,
                                    float limit) {
    auto* const parameterAccessorBlendByDistance = static_cast<::nfs::world::ParameterAccessorBlendByDistance*>(self);
    float scale = 1.0f;
    if (parameterAccessorBlendByDistance->field_2c != 0u && limit != 0.0f) {
        const float sideways = across - parameterAccessorBlendByDistance->field_24;
        const float forward = down - parameterAccessorBlendByDistance->field_28;
        const float distance =
            Sqrt(forward * forward + sideways * sideways);
        if (distance < limit) {
            scale = distance / limit;
        }
    }
    ::nfs::CodeAt<void NFS_THISCALL(void*, float, float, float)>(0x0074b670u)(
        self, across, down, scale);
    parameterAccessorBlendByDistance->field_2c = 1u;
    parameterAccessorBlendByDistance->field_24 = across;
    parameterAccessorBlendByDistance->field_28 = down;
}

}  // namespace nfs::sweep19

NFS_BIND_CODE(0x0074b760, nfs::sweep19::DragToward_74b760);
NFS_DIAGNOSTIC_CODE(0x0074b760, nfs::sweep19::DragToward_74b760);
