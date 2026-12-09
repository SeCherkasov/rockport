#include "game/ai/targets/target.h"
#include "game/array/wordvector.h"
#include "game/array/destroy.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::ai {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using Capacity = unsigned NFS_THISCALL(void*, unsigned);

// The registry constructed at native startup holds the target vehicles.
struct __attribute__((may_alias)) RegisteredTargetVehicles {
    unsigned table;
    void** vehicles;
    unsigned capacity;
    unsigned count;
};
static_assert(sizeof(RegisteredTargetVehicles) == 0x10);
static_assert(offsetof(RegisteredTargetVehicles, vehicles) == 4);
static_assert(offsetof(RegisteredTargetVehicles, capacity) == 8);
static_assert(offsetof(RegisteredTargetVehicles, count) == 0xc);

RegisteredTargetVehicles* NFS_THISCALL InitializeRegisteredTargetVehicles(
        RegisteredTargetVehicles* registry) {
    auto* const fields = static_cast<volatile RegisteredTargetVehicles*>(registry);
    fields->vehicles = nullptr;
    fields->capacity = 0;
    fields->count = 0;
    fields->table = NFS_AT(rdata_008915B8);
    return registry;
}

RegisteredTargetVehicles* VehicleRegistry() {
    return reinterpret_cast<RegisteredTargetVehicles*>(NFS_AT(data_0090D660));
}

int StartRegisteredTargetVehicles() {
    InitializeRegisteredTargetVehicles(VehicleRegistry());
    return runtime::ExitRegistry::RegisterAtExit([] {
        array::Destroy<array::Vtables_42cc70>(VehicleRegistry());
    });
}
}

unsigned AITarget::PrepareVehicleRegistration() {
    void* const vector = reinterpret_cast<void*>(NFS_AT(data_0090D660));
    unsigned count = NFS_OBJ(data_0090D660, .field_0C);
    if (count >= Global<unsigned>(NFS_AT(data_0090D660, 0x8))) {
        const unsigned capacity = Slot<Capacity>(vector, 0xc)(vector, count + 1u);
        Named<decltype(array::WordVecReserve)>(&array::WordVecReserve)(
            reinterpret_cast<array::wordvecdetail::WordVec*>(vector), capacity);
        // Both callbacks may change the registry; do not retain its old size.
        count = NFS_OBJ(data_0090D660, .field_0C);
    }
    return count;
}

void AITarget::PublishRegisteredVehicle(void* vehicle, unsigned count) {
    // The backing pointer is loaded after growth/reserve has completed.
    void** const slot = Global<void**>(NFS_AT(data_0090D660,
        offsetof(copy::Data_0090D660, field_04))) + count;
    if (slot != nullptr) {
        __builtin_memcpy(slot, &vehicle, sizeof(vehicle));
        // Preserve the fresh size read after the pointer store; the slot can
        // alias registry storage. The null branch instead uses held count.
        ++NFS_OBJ(data_0090D660, .field_0C);
        return;
    }
    NFS_OBJ(data_0090D660, .field_0C) = count + 1u;
}

void AITarget::RegisterVehicle(void* vehicle) {
    const unsigned count = PrepareVehicleRegistration();
    PublishRegisteredVehicle(vehicle, count);
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00423750, nfs::ai::AITarget::RegisterVehicle);
NFS_DIAGNOSTIC_CODE(0x00423750, nfs::ai::AITarget::RegisterVehicle);

NFS_BIND_CODE(0x004248e0, nfs::ai::InitializeRegisteredTargetVehicles);
NFS_DIAGNOSTIC_CODE(0x004248e0, nfs::ai::InitializeRegisteredTargetVehicles);

NFS_BIND_CODE(0x008843e0, nfs::ai::StartRegisteredTargetVehicles);
NFS_DIAGNOSTIC_CODE(0x008843e0, nfs::ai::StartRegisteredTargetVehicles);
