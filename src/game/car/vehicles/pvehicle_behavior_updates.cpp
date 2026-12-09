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

using Mode687690NotifyFn = unsigned NFS_THISCALL(void* self,
                                                 unsigned value);

}  // namespace

// Receives the +0xAC interface. The mode and notification replies stay full words.
unsigned NFS_THISCALL PVehicle::SetModeWord(void* self, unsigned mode) {
    if (At<unsigned>(self, 0x98) == mode) {
        return mode;
    }
    At<unsigned>(self, 0x98) = mode;
    PVehicle::ReloadBehaviors(static_cast<unsigned char*>(self) - 0xac);
    const unsigned current = At<unsigned>(self, 0x98);
    if (current != 0) {
        return current;
    }
    void* const owner = At<void*>(self, 0x48);
    if (owner == nullptr) {
        return current;
    }
    return Slot<Mode687690NotifyFn>(owner, 0x18)(owner,
                                                 At<unsigned>(self, 0x90));
}

// Rebuild membership before reloading bindings after a changed value.
void NFS_THISCALL PVehicle::SetBehaviorValue(void* self, int value) {
    if (At<int>(self, 0x94) == value) {
        return;
    }
    void* const owner = static_cast<unsigned char*>(self) - 0xac;
    At<int>(self, 0x94) = value;
    PVehicle::RegisterModes(owner);
    PVehicle::ReloadBehaviors(owner);
}

// Clear the pending byte before invoking the owner reload.
void NFS_THISCALL PVehicle::ReloadPendingBehaviors(void* self) {
    if (At<unsigned char>(self, 0xc8) != 0) {
        At<unsigned char>(self, 0xc8) = 0;
        PVehicle::ReloadBehaviors(static_cast<unsigned char*>(self) - 0xac);
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00687690, nfs::car::PVehicle::SetModeWord);
NFS_DIAGNOSTIC_CODE(0x00687690, nfs::car::PVehicle::SetModeWord);
NFS_BIND_CODE(0x006876e0, nfs::car::PVehicle::SetBehaviorValue);
NFS_DIAGNOSTIC_CODE(0x006876e0, nfs::car::PVehicle::SetBehaviorValue);
NFS_BIND_CODE(0x00688370, nfs::car::PVehicle::ReloadPendingBehaviors);
NFS_DIAGNOSTIC_CODE(0x00688370, nfs::car::PVehicle::ReloadPendingBehaviors);
