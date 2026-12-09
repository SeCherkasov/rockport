#include "game/sim/object_index_storage.h"
#include "game/ai/vehicles/dispatch_tables.h"
#include "game/array/destroy.h"
#include "core/original_data/location.h"
#include "game/array/element_lifetime.h"
#include "game/sim/object_index_lifetime.h"

#include "core/hook.h"
#include "game/array/wordvector.h"
#include "game/runtime/exit_registry.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::leaf {
template <unsigned O1, unsigned O2, unsigned O3, auto V>
void* NFS_THISCALL ClearThreeThenHead(void* self);
}

namespace nfs::sim {
constinit ObjectIndexSlot ObjectIndexStorage::slots_[kSlots]{};

namespace {

int InitializeObjectIndexAtStartup() {
    SimulationObjectIndexSlots::Initialize();
    return runtime::ExitRegistry::RegisterAtExit(&SimulationObjectIndexSlots::Destroy);
}

struct ObjectIndexConstruction {
    void* storage;
    volatile bool constructed;
};

::nfs::array::ElementLifetimeCallback* ElementConstructor() {
    // The physical iterator ignores the header constructor's EAX=self reply.
    return reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(
        &leaf::ClearThreeThenHead<4u, 8u, 12u, ::nfs::ai::dispatch::CopManagerAndVehicleStorage::Location<>()>);
}

void ConstructSlotsAndReserve(void* payload) {
    auto& state = *static_cast<ObjectIndexConstruction*>(payload);
    ::nfs::array::ConstructElements(state.storage, sizeof(ObjectIndexSlot), ObjectIndexStorage::kSlots,
        ElementConstructor(), &::nfs::array::Destroy<nfs::array::Vtables_42c990>);
    // Native680cc0 activates state0 only after all ten headers exist.
    state.constructed = true;
    for (unsigned index = 0u; index != ObjectIndexStorage::kSlots; ++index) {
        const unsigned slot = reinterpret_cast<unsigned>(state.storage) + ObjectIndexStorage::SlotOffset(index);
        array::WordVecReserve(reinterpret_cast<array::wordvecdetail::WordVec*>(slot), 20u);
    }
    state.constructed = false;
}

void CleanupConstructedSlots(void* payload) {
    auto& state = *static_cast<ObjectIndexConstruction*>(payload);
    if (state.constructed) {
        state.constructed = false;
        SimulationObjectIndexSlots::DestroySlots(state.storage);
    }
}
}

void* SimulationObjectIndexSlots::ConstructSlots(void* storage) {
    ObjectIndexConstruction state{storage, false};
    platform::RunWithRuntimeCleanup(
        ConstructSlotsAndReserve, CleanupConstructedSlots, &state);
    return storage;
}

void SimulationObjectIndexSlots::DestroySlots(void* storage) {
    ::nfs::array::DestroyElements(storage, sizeof(ObjectIndexSlot), ObjectIndexStorage::kSlots, &::nfs::array::Destroy<nfs::array::Vtables_42c990>);
}

void SimulationObjectIndexSlots::Initialize() {
    ConstructSlots(reinterpret_cast<void*>(::nfs::sim::ObjectIndexStorage::Address()));
}

void SimulationObjectIndexSlots::Destroy() {
    DestroySlots(reinterpret_cast<void*>(::nfs::sim::ObjectIndexStorage::Address()));
}

void* NFS_THISCALL ConstructObjectIndexSlots(void* storage) {
    return SimulationObjectIndexSlots::ConstructSlots(storage);
}

void NFS_THISCALL DestroyObjectIndexSlots(void* storage) {
    SimulationObjectIndexSlots::DestroySlots(storage);
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x00680cc0, nfs::sim::ConstructObjectIndexSlots);
NFS_DIAGNOSTIC_CODE(0x00680cc0, nfs::sim::ConstructObjectIndexSlots);
NFS_BIND_CODE(0x00681260, nfs::sim::DestroyObjectIndexSlots);
NFS_DIAGNOSTIC_CODE(0x00681260, nfs::sim::DestroyObjectIndexSlots);
NFS_BIND_CODE(0x0088e970, nfs::sim::SimulationObjectIndexSlots::Destroy);
NFS_DIAGNOSTIC_CODE(0x0088e970, nfs::sim::SimulationObjectIndexSlots::Destroy);

NFS_BIND_CODE(0x008870b0, nfs::sim::InitializeObjectIndexAtStartup);
NFS_DIAGNOSTIC_CODE(0x008870b0, nfs::sim::InitializeObjectIndexAtStartup);
