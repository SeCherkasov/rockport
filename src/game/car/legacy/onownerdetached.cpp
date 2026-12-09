#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/physics/rbtractor.h"

// OnOwnerDetached, zPhysicsBehaviors.obj.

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

// 0x0068C040, 60 bytes. Owner detached: when a tractor is attached at
// +0x1A4 and the given owner's +0x4 equals the tractor's +0x4, the object
// the tractor answers from its vtable slot +0x4 is told slot +0x8 (both
// thiscall with no stack words) and the field cleared. Thiscall,
// `ret 0x4` (vtable 0x008ACBA8 slot 5).
using Detach68c040GetFn = void* NFS_THISCALL(void* self);
using Detach68c040DropFn = void NFS_THISCALL(void* self);

void NFS_THISCALL OnOwnerDetached_68c040(void* self, void* owner) {
    auto* const rb_tractor = static_cast<RBTractor*>(self);
    void* const tractor = rb_tractor->field_1a4;
    if (tractor == nullptr || owner == nullptr) {
        return;
    }
    if (At<int>(owner, 0x4) != At<int>(tractor, 0x4)) {
        return;
    }
    void* const object = Slot<Detach68c040GetFn>(tractor, 0x4)(tractor);
    Slot<Detach68c040DropFn>(object, 0x8)(object);
    rb_tractor->field_1a4 = nullptr;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0068c040, nfs::car::OnOwnerDetached_68c040);
NFS_DIAGNOSTIC_CODE(0x0068c040, nfs::car::OnOwnerDetached_68c040);
