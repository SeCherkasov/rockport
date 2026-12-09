#include "game/car/vehicles/pvehicle.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void NFS_THISCALL EraseSubtree_674b20(void* self, void* root);
}  // namespace nfs::stl

namespace nfs::car {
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

using KeyFindFn = void** NFS_THISCALL(void* tree, void** result,
                                      const unsigned* key);
using KeyIndexFn = void** NFS_THISCALL(void* tree, const unsigned* key);
using PlainFn = void NFS_THISCALL(void* self);
using AnimEraseFn = void NFS_THISCALL(void* tree, void* root);
using AnimTellFn = void NFS_THISCALL(void* self, unsigned state);

}  // namespace

// The borrowed key is copied once and kept for both behavior-map operations.
void NFS_THISCALL PVehicle::SetBehaviorKeyFlag(void* self, const unsigned* key,
                                    unsigned char flag) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    const unsigned copy = *key;
    void* found;
    void* const tree = at + 0x90;
    if (*CodeAt<KeyFindFn>(0x0067d200u)(tree, &found, &copy) ==
        At<void*>(at, 0x94))
        return;
    void* const object = *CodeAt<KeyIndexFn>(0x00684710u)(tree, &copy);
    if (object == nullptr || At<unsigned char>(object, 0x2d) == flag)
        return;
    At<unsigned char>(object, 0x2d) = flag;
    if (flag != 0)
        Slot<PlainFn>(object, 0x20)(object);
    else
        Slot<PlainFn>(object, 0x24)(object);
}

// The movement interface owns this tree; the erase callback can replace its head.
void PVehicle::ClearAnimationTree(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    unsigned char* const tree = at + 0xbc;
    ::nfs::Named<AnimEraseFn>(&::nfs::stl::EraseSubtree_674b20)(
        tree, At<void*>(At<unsigned char*>(tree, 4), 4));
    unsigned char* const head = At<unsigned char*>(tree, 4);
    At<unsigned char*>(head, 4) = head;
    At<unsigned>(tree, 8) = 0;
    At<unsigned char*>(head, 0) = head;
    At<unsigned char*>(head, 8) = head;
}

// Receives PVehicle+0xAC. Publish the state before reloading behavior bindings.
void NFS_THISCALL PVehicle::SetAnimating(void* self, unsigned char state) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    if (state == At<unsigned char>(at, 0xb0))
        return;
    ClearAnimationTree(self);
    unsigned char* const owner = at - 0xac;
    At<unsigned char>(at, 0xb0) = state;
    PVehicle::ReloadBehaviors(owner);
    unsigned key = NFS_OBJ(bss_0092C5F0);
    PVehicle::SetBehaviorKeyFlag(owner, &key, state);
    void* const listener = At<void*>(at, 0x40);
    if (listener == nullptr)
        return;
    Slot<AnimTellFn>(listener, 0x18)(listener, At<unsigned char>(at, 0xb0));
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00684a10, nfs::car::PVehicle::SetBehaviorKeyFlag);
NFS_DIAGNOSTIC_CODE(0x00684a10, nfs::car::PVehicle::SetBehaviorKeyFlag);
NFS_BIND_CODE(0x00686410, nfs::car::PVehicle::SetAnimating);
NFS_DIAGNOSTIC_CODE(0x00686410, nfs::car::PVehicle::SetAnimating);
