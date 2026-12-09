#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/collision/wcollider.h"
#include "game/world/collision/wcollisionmgr.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void NFS_THISCALL Reserve40_77f970(void* vector, unsigned count);
}  // namespace nfs::stl
namespace nfs::world {
}  // namespace nfs::world



// Bodies of zWorld2.obj that have no file of their own yet.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// A WCollisionMgr on the stack: a filter word and a mode word.
struct Manager789320 {
    unsigned filter;
    unsigned mode;
};

// 0x00787710 and 0x007844F0: thiscall on the manager, `ret 0x10`.
using Lists789320Fn = void NFS_THISCALL(Manager789320* manager, void* first,
                                        void* second, void* third,
                                        void* fourth);
// 0x00784410: thiscall on the manager, `ret 0xc`.
using Nearby789320Fn = void NFS_THISCALL(Manager789320* manager,
                                         void* list, void* position,
                                         void* radius);
// 0x0077F970: thiscall, `ret 0x4` -- reserve.
using Reserve789320Fn = void NFS_THISCALL(void* vector, unsigned count);

}  // namespace

// 0x00789320, 192 bytes. Refreshes a collider's lists by flag bits through
// a stack WCollisionMgr {+0x94, 3}: bits 0x0C gather instances into +0x3C
// (0x00783D70, the last argument whether +0x84 is 1), and bit 0x08 the tri
// list +0x5C (0x00787710); bit 0x04 reserves 0x15 at +0x4C (0x0077F970)
// and, the manager written afresh, fills it (0x007844F0); bit 0x10 fills
// +0x70 (0x00784410). The byte at +0x80 is set last. Thiscall, `ret 0x4`.
void NFS_THISCALL Refresh_789320(void* self, unsigned char flags) {
    auto* const obj = static_cast<::nfs::world::WCollider*>(self);
    char* const base = static_cast<char*>(self);
    Manager789320 manager;
    if ((flags & 0xcu) != 0u) {
        manager.filter = obj->field_94;
        manager.mode = 3u;
        ::nfs::world::WCollisionMgr::GatherInstancesInSquare(
            &manager, base + 0x3c, base + 0x20, obj->field_2c,
            At<int>(self, 0x84) == 1);
        if ((flags & 0x8u) != 0u) {
            ::nfs::CodeAt<Lists789320Fn>(0x00787710u)(
                &manager, base + 0x3c, base + 0x20,
                At<void*>(self, 0x2c), base + 0x5c);
        }
    }
    if ((flags & 0x4u) != 0u) {
        ::nfs::Named<Reserve789320Fn>(&::nfs::stl::Reserve40_77f970)(base + 0x4c, 0x15u);
        manager.filter = obj->field_94;
        manager.mode = 3u;
        ::nfs::CodeAt<Lists789320Fn>(0x007844f0u)(
            &manager, base + 0x4c, base + 0x3c, base + 0x20,
            At<void*>(self, 0x2c));
    }
    if ((flags & 0x10u) != 0u) {
        ::nfs::CodeAt<Nearby789320Fn>(0x00784410u)(
            &manager, base + 0x70, base + 0x20, At<void*>(self, 0x2c));
    }
    obj->field_80 = 1u;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00789320, nfs::math::Refresh_789320);
NFS_DIAGNOSTIC_CODE(0x00789320, nfs::math::Refresh_789320);
