#include "game/sim/interface_registry.h"
#include "game/nis/nisactivity.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// RemoveCarOf, zSim.obj.

namespace nfs::sim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


void* FindIn(void* object, unsigned key) {
    return static_cast<InterfaceRegistry*>(At<void*>(object, 0x4))->Find(key);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x006FC230, 37 bytes. Slot 37 of 0x008B0D60; `self` is the subobject at
// +0x38. thiscall, `ret 0x4`: when `object` has the interface under
// 0x004040E0, the activity removes it as a car (0x006FB930).
void NFS_THISCALL RemoveCarOf_6fc230(void* self, void* object) {
    void* const car = FindIn(object, CodeAddress(0x004040e0u));
    if (car == nullptr) {
        return;
    }
    reinterpret_cast<nis::NISActivity*>(reinterpret_cast<unsigned>(self) - 0x38u)->RemoveCar(car);
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006fc230, nfs::sim::RemoveCarOf_6fc230);
NFS_DIAGNOSTIC_CODE(0x006fc230, nfs::sim::RemoveCarOf_6fc230);
