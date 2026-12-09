#include "game/car/vehicles/pvehicle.h"

#include "core/hook.h"
#include "core/original.h"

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

using Mode688390Fn = void NFS_THISCALL(void* self, int mode);
using Mode688390GetFn = void* NFS_THISCALL(void* self);
using Mode6693a0Fn = void NFS_THISCALL(void* self, int mode);
using Mode6693c0Fn = void NFS_THISCALL(void* self, int mode);

}  // namespace

// The listener is notified even when the mode itself was already current.
void NFS_THISCALL PVehicle::SetMode(void* self, int mode) {
    const int current = At<int>(self, 0xac);
    if (mode != current) {
        void* const outer = static_cast<unsigned char*>(self) - 0xac;
        PVehicle::LeaveMode(outer, current);
        At<int>(self, 0xac) = mode;
        PVehicle::EnterMode(outer, mode);
    }
    void* const owner = At<void*>(self, 0x58);
    if (owner == nullptr) {
        return;
    }
    void* const target = Slot<Mode688390GetFn>(owner, 0x4)(owner);
    if (target != nullptr) {
        Slot<Mode688390Fn>(target, 0x34)(target, mode);
    }
}

// Keep the virtual mode transition: a derived interface may override slot 0x34.
void NFS_THISCALL PVehicle::Activate(void* self) {
    // self is the subobject at +0xAC; the object starts 0xAC below.
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0xac);
    if (vehicle->mode == 0u) {
        Slot<Mode6693a0Fn>(self, 0x34)(self, 1);
    }
}

void NFS_THISCALL PVehicle::Deactivate(void* self) {
    Slot<Mode6693c0Fn>(self, 0x34)(self, 0);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00688390, nfs::car::PVehicle::SetMode);
NFS_DIAGNOSTIC_CODE(0x00688390, nfs::car::PVehicle::SetMode);
NFS_BIND_CODE(0x006693a0, nfs::car::PVehicle::Activate);
NFS_DIAGNOSTIC_CODE(0x006693a0, nfs::car::PVehicle::Activate);
NFS_BIND_CODE(0x006693c0, nfs::car::PVehicle::Deactivate);
NFS_DIAGNOSTIC_CODE(0x006693c0, nfs::car::PVehicle::Deactivate);
