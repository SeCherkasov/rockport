#include "game/car/vehicles/pvehicle.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {

void NFS_THISCALL VisitAll_67b390(void* self, void* argument);

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using StopNotificationFn = void NFS_THISCALL(void* self);
using TaskFn = void NFS_THISCALL(void* self, void* data);
using ShockValueFn = long double NFS_THISCALL(void* self);

}  // namespace

// 0x00669490: the received interface is at object +0xAC.
void NFS_THISCALL PVehicle::SetStopBits(void* self, unsigned char bits) {
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0xac);
    vehicle->forceStopBits =
        static_cast<unsigned char>(vehicle->forceStopBits | bits);
    void* const listener = vehicle->field_e8;
    if (listener != nullptr) {
        Slot<StopNotificationFn>(listener, 0x4)(listener);
    }
}

// 0x006694C0: notification follows the flag update even if no bit changed.
void NFS_THISCALL PVehicle::ClearStopBits(void* self, unsigned char bits) {
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0xac);
    vehicle->forceStopBits =
        static_cast<unsigned char>(vehicle->forceStopBits & ~bits);
    void* const listener = vehicle->field_e8;
    if (listener != nullptr) {
        Slot<StopNotificationFn>(listener, 0x4)(listener);
    }
}

// 0x0067EE20: the received task interface is at object +0x08.
bool NFS_THISCALL PVehicle::DispatchTask(void* self, void* task, void* data) {
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0x8);
    unsigned char* const at = static_cast<unsigned char*>(self);
    if (vehicle->effectsTask == task) {
        // The task carries the binary32 step as a raw DWORD, not an address.
        float step;
        static_assert(sizeof(step) == sizeof(data));
        __builtin_memcpy(&step, &data, sizeof(step));
        PVehicle::UpdateEffects(at - 0x8, step);
        return true;
    }
    if (task != vehicle->field_7c) {
        return false;
    }
    if (vehicle->field_48 == 0) {
        void* const outer = at - 0x8;
        Slot<TaskFn>(outer, 0xc)(outer, data);
        ::nfs::Named<TaskFn>(&::nfs::car::VisitAll_67b390)(at + 0x94, data);
    }
    return true;
}

// 0x00688140: keep the ST(0) value wide through the ordered comparison.
unsigned NFS_THISCALL PVehicle::IsInShock(void* self) {
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0xac);
    void* const part = vehicle->field_f8;
    if (part == nullptr) {
        return 0u;
    }
    const long double value = Slot<ShockValueFn>(part, 0xc)(part);
    return value > NFS_OBJ(sharedFloatZero) ? 1u : 0u;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00669490, nfs::car::PVehicle::SetStopBits);
NFS_DIAGNOSTIC_CODE(0x00669490, nfs::car::PVehicle::SetStopBits);
NFS_BIND_CODE(0x006694c0, nfs::car::PVehicle::ClearStopBits);
NFS_DIAGNOSTIC_CODE(0x006694c0, nfs::car::PVehicle::ClearStopBits);
NFS_BIND_CODE(0x0067ee20, nfs::car::PVehicle::DispatchTask);
NFS_DIAGNOSTIC_CODE(0x0067ee20, nfs::car::PVehicle::DispatchTask);
NFS_BIND_CODE(0x00688140, nfs::car::PVehicle::IsInShock);
NFS_DIAGNOSTIC_CODE(0x00688140, nfs::car::PVehicle::IsInShock);
