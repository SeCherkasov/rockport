#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/car/physics/collision_geometry.h"
#include "game/math/vectors/vector_constants.h"
#include "game/world/triggers/wtriggermanager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car
namespace nfs::sweep21 {
}  // namespace nfs::sweep21



// CheckCollideSRB, zWorld2.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

long double Wide(float value) {
    return value;
}

using Wide766cb0Fn = long double NFS_THISCALL(void* self);
using Vector766cb0Fn = const float* NFS_THISCALL(void* self);
using Out766cb0Fn = void NFS_THISCALL(void* self, float* out);
using Velocity766cb0Fn = bool NFS_THISCALL(void* self, const float* v);
using Geometry766cb0Fn = void* NFS_THISCALL(void* geometry,
                                            const float* basis,
                                            const float* centre,
                                            const float* extents, int shape,
                                            const float* motion);
using Matrix766cb0Fn = void NFS_THISCALL(void* self, float* matrix, int a,
                                         int b);

}  // namespace

// 0x00766CB0, 798 bytes. WTriggerManager::CheckCollideSRB, the sphere body
// twin of 0x007669F0; `this` is never read. The body (first stack word) is
// moved from its position (slot 0x20, copied first) by its velocity (slot
// 0x24) times the step (third); its reach, speed (slot 0x2C) times the step
// plus its radius (slot 0x14), is kept rounded (0x00766CFC) and widened by
// the trigger's (second) +0x3C, squared and rounded (0x00766D89). A box
// trigger (kind 1 in bits 4..7 of +0x10) with bit 0x80000 first refuses a
// velocity facing away from its +0x20 axis (0x00766DC1, 0x5 + jnp: only
// "less" refuses); the body becomes a sphere geometry (shape 2, extents the
// radius thrice, matrix slot 0x40) and the trigger a box (0x006200F0, half
// of +0xC/+0x14/+0x2C), and 0x0048C100 is asked with the trigger's first.
// A sphere trigger (kind 2) takes the 3D distance, a cylinder (kind 3) the
// XZ one, both passing only when strictly nearer (0x00766EF6, 0x00766F59,
// 0x5 + jp); bit 0x80000 then asks 0x00766960. The cylinder also needs the
// height span +0x34 +- half +0x14 to overlap the body's (0x00766F95, 0x41 +
// jp: "not above"; 0x00766FAB, 0x41 + jne: "above"). Thiscall, `ret 0xc`.
bool NFS_THISCALL WTriggerManager::CheckSimpleBody(WTriggerManager*, void* body, void* trigger,
                                         float step) {
    // Rounded at every step (0x00766D55, 0x00766D6E, 0x00766D7A) and
    // reloaded from the frame by all later readers.
    volatile float moved[3];
    ::nfs::CopyWords(const_cast<float*>(moved),
                     Slot<Vector766cb0Fn>(body, 0x20)(body), 3);
    volatile float radius = Slot<Wide766cb0Fn>(body, 0x14)(body);
    volatile float reach =
        Slot<Wide766cb0Fn>(body, 0x2c)(body) * step + radius;
    const float* const velocity = Slot<Vector766cb0Fn>(body, 0x24)(body);
    float motion[3];
    motion[0] = Wide(step) * velocity[0];
    motion[1] = Wide(step) * velocity[1];
    motion[2] = Wide(step) * velocity[2];
    float centre[3];
    ::nfs::CopyWords(centre, static_cast<unsigned char*>(trigger) + 0x30, 3);
    const unsigned flags = At<unsigned>(trigger, 0x10);
    moved[0] = Wide(moved[0]) + motion[0];
    moved[1] = Wide(motion[1]) + moved[1];
    moved[2] = Wide(moved[2]) + motion[2];
    const long double widened = Wide(reach) + At<float>(trigger, 0x3c);
    volatile float reach_squared = widened * widened;
    const unsigned kind = (flags >> 4) & 0xfu;

    if (kind == 1) {
        if ((flags & 0x80000u) != 0) {
            const float* const v = Slot<Vector766cb0Fn>(body, 0x24)(body);
            const long double facing =
                Wide(At<float>(trigger, 0x28)) * v[2] +
                Wide(At<float>(trigger, 0x24)) * v[1] +
                Wide(v[0]) * At<float>(trigger, 0x20);
            if (facing < NFS_OBJ(sharedFloatZero)) {
                return false;
            }
        }
        float extents[3];
        // 0x00766DCA: the rounded radius is copied as a word, not reloaded.
        unsigned size;
        __builtin_memcpy(&size, const_cast<const float*>(&radius), 4);
        ::nfs::FillWords(extents, size, 3);
        float basis[16];
        Slot<Out766cb0Fn>(body, 0x40)(body, basis);
        alignas(4) unsigned char moving[0xb0];
        ::nfs::Named<Geometry766cb0Fn>(&::nfs::car::DynamicsCollisionGeometry::ConstructEntry)(
            moving, basis, const_cast<const float*>(moved), extents, 2,
            motion);
        float frame[16];
        ::nfs::CodeAt<Matrix766cb0Fn>(0x006200f0u)(trigger, frame, 0, 0);
        float half[3];
        half[0] = Wide(At<float>(trigger, 0xc)) * NFS_OBJ(sharedGeneralHalf);
        half[1] =
            Wide(At<float>(trigger, 0x14)) * NFS_OBJ(sharedGeneralHalf);
        half[2] =
            Wide(At<float>(trigger, 0x2c)) * NFS_OBJ(sharedGeneralHalf);
        alignas(4) unsigned middle[4];
        middle[0] = At<unsigned>(trigger, 0x30);
        middle[1] = At<unsigned>(trigger, 0x34);
        middle[2] = At<unsigned>(trigger, 0x38);
        middle[3] = 0x3f800000u;
        alignas(4) unsigned char still[0xb0];
        ::nfs::Named<Geometry766cb0Fn>(&::nfs::car::DynamicsCollisionGeometry::ConstructEntry)(
            still, frame, reinterpret_cast<const float*>(middle), half, 1,
            ::nfs::math::vectorConstants.zeroVector);
        return ::nfs::car::DynamicsCollisionGeometry::FindIntersection(still, moving, still) != 0u;
    }
    if (kind == 2) {
        const long double dz = Wide(centre[2]) - moved[2];
        const long double dx = Wide(centre[0]) - moved[0];
        const long double dy = Wide(centre[1]) - moved[1];
        if (!(dy * dy + dx * dx + dz * dz < reach_squared)) {
            return false;
        }
        if ((flags & 0x80000u) != 0 &&
            !CodeAt<Velocity766cb0Fn>(0x00766960u)(
                trigger, Slot<Vector766cb0Fn>(body, 0x24)(body))) {
            return false;
        }
        return true;
    }
    if (kind != 3) {
        return false;
    }
    const long double dz = Wide(centre[2]) - moved[2];
    const long double dx = Wide(centre[0]) - moved[0];
    if (!(dx * dx + dz * dz < reach_squared)) {
        return false;
    }
    if ((flags & 0x80000u) != 0 &&
        !CodeAt<Velocity766cb0Fn>(0x00766960u)(
            trigger, Slot<Vector766cb0Fn>(body, 0x24)(body))) {
        return false;
    }
    const long double span =
        Wide(At<float>(trigger, 0x14)) * NFS_OBJ(sharedGeneralHalf);
    const long double top = Wide(moved[1]) + radius;
    if (!(Wide(At<float>(trigger, 0x34)) - span <= top)) {
        return false;
    }
    return span + At<float>(trigger, 0x34) > Wide(moved[1]) - radius;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00766cb0, nfs::world::WTriggerManager::CheckSimpleBody);
NFS_DIAGNOSTIC_CODE(0x00766cb0, nfs::world::WTriggerManager::CheckSimpleBody);
