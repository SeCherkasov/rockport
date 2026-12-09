#include "game/world/collision/wcollider.h"
#include "game/world/collision/collider_registry.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// InvalidateIntersecting, zWorld2.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// A thiscall body with no stack words and a bare `ret`.
using Plain7808c0Fn = void NFS_THISCALL(void* self);
// 0x005C5E80: cdecl, one float; `fsqrt` then `ret`, the answer wide.
using SquareRoot783820Fn = long double(float squared);

}  // namespace

// 0x00783820, 132 bytes. Clears (0x00782A30) every collider of the list at
// 0x009B3C84 (count at 0x009B3C8C, both re-read each step) whose bounding
// sphere (+0x20 centre, +0x2C radius) meets the given one: the squared
// distance is summed wide as (dx*dx + dz*dz) + dy*dy, rounded to a float
// argument for the root (0x005C5E80), and the wide radius sum must be
// strictly greater than the wide root (`test ah,0x41; jne` at 0x0078387F,
// NaN skips). Cdecl, `ret`.
void InvalidateIntersecting_783820(const float* sphere) {
    const auto& descriptor = WorldColliderRegistry().descriptor;
    const unsigned* at = descriptor.data;
    if (at == descriptor.data + descriptor.count) {
        return;
    }
    do {
        void* const collider = reinterpret_cast<void*>(*at);
        const long double dx = static_cast<long double>(
                                   At<float>(collider, 0x20)) - sphere[0];
        const long double dy = static_cast<long double>(
                                   At<float>(collider, 0x24)) - sphere[1];
        const long double dz = static_cast<long double>(
                                   At<float>(collider, 0x28)) - sphere[2];
        const long double squared = (dx * dx + dz * dz) + dy * dy;
        const long double distance =
            ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(
                static_cast<float>(squared));
        const long double reach =
            static_cast<long double>(At<float>(collider, 0x2c)) + sphere[3];
        if (reach > distance) {
            static_cast<::nfs::world::WCollider*>(collider)->Clear();
        }
        ++at;
    } while (at != descriptor.data + descriptor.count);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00783820, nfs::world::InvalidateIntersecting_783820);
NFS_DIAGNOSTIC_CODE(0x00783820, nfs::world::InvalidateIntersecting_783820);
