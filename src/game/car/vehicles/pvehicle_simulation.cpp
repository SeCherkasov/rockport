#include "core/original_data/shared/shared_float_operands.h"
#include "game/init/original_data/objects.h"
#include "game/message/events/event_record_storage.h"
#include "game/car/vehicles/pvehicle.h"
#include "game/sim/registered_interface.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl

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

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using Task686060FindFn = void** NFS_THISCALL(void* tree, void** result,
                                             const unsigned* key);
using Task686060ListFindFn = void* NFS_THISCALL(void* list, unsigned key);
using Task686060PlainFn = void NFS_THISCALL(void* self);
using Task686060AskFn = unsigned char NFS_THISCALL(void* self);
using Task686060PtrFn = void* NFS_THISCALL(void* self);
using Task686060WordFn = unsigned NFS_THISCALL(void* self);
using Task686060FloatFn = float NFS_THISCALL(void* self);
using Task686060WideFn = long double NFS_THISCALL(void* self);
using Task686060AllocFn = void*(unsigned size);
using Task686060StepFn = void NFS_THISCALL(void* self, float dt);
}  // namespace

// Keep the two borrowed lookup cells and flag key in the native invocation.
void NFS_THISCALL PVehicle::Simulate(void* self, float dt) {
    auto* const vehicle = static_cast<::nfs::car::PVehicle*>(self);
    unsigned char* const at = static_cast<unsigned char*>(self);
    const unsigned key = NFS_OBJ(bss_0092C590);
    void* entry;
    AccumulateControlTime(self, dt, key, entry);

    void* const face = at + 0xac;
    RefreshSimulationInterfaces(self, face);

    const unsigned mode = vehicle->mode;
    if (mode != 1) {
        At<float>(at, 0x128) = 0.0f;
        if (mode != 2) {
            vehicle->field_130 = 0;
            StoreWord<unsigned>(at, 0x124, 0u);
            return;
        }
        void* const source = vehicle->field_f0;
        if (source != nullptr) {
            const unsigned word =
                Slot<Task686060WordFn>(source, 0x8)(source);
            const unsigned base = At<unsigned>(at, 0x120);
            vehicle->field_130 = word;
            StoreWord<unsigned>(at, 0x124, base);
            return;
        }
        const unsigned base = At<unsigned>(at, 0x120);
        vehicle->field_130 = 0;
        StoreWord<unsigned>(at, 0x124, base);
        return;
    }

    // Mode 1. The +0xEC object is called without a null check here.
    unsigned char flag = 0;
    void* const state1 = vehicle->field_ec;
    if (Slot<Task686060AskFn>(state1, 0x34)(state1) != 0 &&
        Slot<Task686060AskFn>(face, 0x7c)(face) != 0)
        flag = 1;
    const unsigned flagKey = NFS_OBJ(bss_0092C658);
    PVehicle::SetBehaviorKeyFlag(self, &flagKey, flag);

    UpdateDrivingState(self, dt);
    AdvanceDrivingCountdown(self, face, dt);
}

void PVehicle::AccumulateControlTime(void* self, float dt,
                                    const unsigned& key, void*& entry) {
    auto* const vehicle = static_cast<PVehicle*>(self);
    unsigned char* const at = static_cast<unsigned char*>(self);
    CodeAt<Task686060FindFn>(0x0067d270u)(at + 0x90, &entry, &key);
    bool counted = false;
    if (entry != vehicle->field_94) {
        void* const value = At<void*>(entry, 0x10);
        if (value != nullptr && At<unsigned char>(value, 0x2d) == 0) {
            void* const control = vehicle->field_108;
            if (control != nullptr &&
                Slot<Task686060AskFn>(control, 0x8)(control) != 0) {
                void* const again = vehicle->field_108;
                if (Slot<Task686060AskFn>(again, 0x4)(again) == 0) {
                    vehicle->offscreenTime = dt + vehicle->offscreenTime;
                    vehicle->onscreenTime = 0.0f;
                } else {
                    const float sum = dt + vehicle->onscreenTime;
                    vehicle->offscreenTime = 0.0f;
                    vehicle->onscreenTime = sum;
                }
                counted = true;
            }
        }
    }
    if (!counted) {
        vehicle->offscreenTime = 0.0f;
        vehicle->onscreenTime = 0.0f;
    }
}

void PVehicle::RefreshSimulationInterfaces(void* self, void* face) {
    auto* const vehicle = static_cast<PVehicle*>(self);
    Slot<Task686060PlainFn>(face, 0x18)(face);

    void* const state = vehicle->field_ec;
    if (state != nullptr) {
        const unsigned char first =
            Slot<Task686060AskFn>(state, 0x1c)(state);
        void* const again = vehicle->field_ec;
        if (first == vehicle->field_17c) {
            vehicle->field_17c =
                Slot<Task686060AskFn>(again, 0x1c)(again);
        } else {
            const unsigned char now =
                Slot<Task686060AskFn>(again, 0x1c)(again);
            vehicle->field_17c = now;
            if (now == 0) {
                using Interface = sim::RegisteredInterface;
                void* const found = ::nfs::Named<Task686060ListFindFn>(&::nfs::stl::SortedFindValue8)(
                    vehicle->field_30, Interface::Key<Interface::Kind::VehicleSimulationTransition>());
                if (found != nullptr)
                    Slot<Task686060PlainFn>(found, 0x1c)(found);
            }
        }
    }

    if (vehicle->mode != 0) {
        PVehicle::UpdateSpeed(self);
        PVehicle::UpdateGroundDecision(self);
    }
}

void PVehicle::UpdateDrivingState(void* self, float dt) {
    auto* const vehicle = static_cast<PVehicle*>(self);
    unsigned char* const at = static_cast<unsigned char*>(self);
    void* const drive = vehicle->field_fc;
    if (drive == nullptr) {
        StoreWord<unsigned>(at, 0x124, At<unsigned>(at, 0x120));
    } else if (Slot<Task686060AskFn>(drive, 0x10)(drive) == 0) {
        void* const again = vehicle->field_fc;
        StoreWord<float>(at, 0x124,
                         Slot<Task686060FloatFn>(again, 0x18)(again));
    }

    void* const source = vehicle->field_f0;
    if (source != nullptr) {
        void* const target = Slot<Task686060PtrFn>(source, 0x4c)(source);
        if (target == nullptr && vehicle->field_130 != 0 &&
            vehicle->driverClass == 0) {
            void* const event =
                ::nfs::Named<Task686060AllocFn>(&::nfs::memory::BumpAllocate)(0xcu);
            if (event != nullptr)
                ::nfs::message::EventRecordStorage::InitializeOne(
                    event,
                    NFS_AT_INT(rdata_008A7150, __builtin_offsetof(::nfs::copy::Rdata_008A7150, field_0C)),
                    vehicle->field_34);
        }
        vehicle->field_130 = reinterpret_cast<unsigned>(target);
    }
    if (vehicle->field_f0 != nullptr && vehicle->field_130 != 0)
        At<float>(at, 0x128) = 0.0f;
    else
        At<float>(at, 0x128) = dt + At<float>(at, 0x128);
}

void PVehicle::AdvanceDrivingCountdown(void* self, void* face, float dt) {
    auto* const vehicle = static_cast<PVehicle*>(self);
    unsigned char* const at = static_cast<unsigned char*>(self);
    if (Slot<Task686060AskFn>(face, 0x20)(face) != 0) {
        ::nfs::CodeAt<Task686060StepFn>(0x006702d0u)(self, dt);
        return;
    }
    // test ah,0x41 / jne at 0x006862B8: only "greater" goes on.
    if (!(At<float>(at, 0x160) > NFS_OBJ(sharedFloatZero)))
        return;
    void* const drive2 = vehicle->field_fc;
    if (drive2 == nullptr)
        return;
    if (Slot<Task686060AskFn>(drive2, 0x10)(drive2) == 0) {
        CodeAt<Task686060StepFn>(0x00668fe0u)(at + 0x160, dt);
    } else if (vehicle->field_144 == 1) {
        At<float>(at, 0x160) = 0.0f;
        At<float>(at, 0x164) = 0.0f;
    }
    // Same mask at 0x006862FF against [0x008913E0].
    if (!(Slot<Task686060WideFn>(face, 0x90)(face) >
          NFS_OBJ(sharedSixtyMphInMetersPerSecond)))
        return;
    At<float>(at, 0x160) = 0.0f;
    At<float>(at, 0x164) = 0.0f;
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00686060, nfs::car::PVehicle::Simulate);
NFS_DIAGNOSTIC_CODE(0x00686060, nfs::car::PVehicle::Simulate);
