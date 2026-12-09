#include "game/array/element_lifetime.h"
#include "game/sim/interface_index_storage.h"

#include "core/hook.h"
#include "game/array/destroy.h"
#include "game/runtime/exit_registry.h"
#include "platform/runtime_cleanup.h"
#include "game/array/original_data/objects.h"

namespace nfs::sim {
detail::InterfaceIndexStorage detail::interfaceIndices{};

namespace {

int InitializeEntityInterfacesAtStartup() {
    InterfaceIndex::InitializeEntityInterfaces();
    return runtime::ExitRegistry::RegisterAtExit(&InterfaceIndex::DestroyEntityInterfaces);
}

int InitializeRegisteredInterfacesAtStartup() {
    InterfaceIndex::InitializeRegisteredInterfaces();
    return runtime::ExitRegistry::RegisterAtExit(&InterfaceIndex::DestroyRegisteredInterfaces);
}

void NFS_THISCALL InitializeSlot(void* storage) {
    static_cast<InterfaceIndex*>(storage)->InitializeEntityHeader();
}

::nfs::array::ElementLifetimeCallback* ElementDestructor() {
    // This shared destructor also serves 67c9c0/67eb40/680700 and deleting
    // consumers. Keep its existing policy publications and free contract.
    return &array::Destroy<array::Vtables_67c9c0>;
}

struct EntityIndexConstruction {
    void* storage;
    volatile bool constructed;
};

void ConstructSlotsAndReserve(void* payload) {
    auto& state = *static_cast<EntityIndexConstruction*>(payload);
    ::nfs::array::ConstructElements(state.storage, 0x30u, 4,
        InitializeSlot, ElementDestructor());
    // Native680c50 enters state0 only after all four constructors return.
    state.constructed = true;
    for (unsigned index = 0u; index != 4u; ++index) {
        InterfaceIndex::At(state.storage, index).Reserve(8u);
    }
    state.constructed = false;
}

void CleanupConstructedSlots(void* payload) {
    auto& state = *static_cast<EntityIndexConstruction*>(payload);
    if (state.constructed) {
        state.constructed = false;
        InterfaceIndex::DestroyEntitySlots(state.storage);
    }
}

void NFS_THISCALL InitializeRegisteredSlot(void* storage) {
    static_cast<InterfaceIndex*>(storage)->InitializeRegisteredHeader();
}

::nfs::array::ElementLifetimeCallback* RegisteredElementDestructor() {
    // Keep the existing 680710 policy publications and free contract.
    return &array::Destroy<array::Vtables_67c950>;
}

struct RegisteredIndexConstruction {
    void* storage;
    volatile bool constructed;
};

void ConstructRegisteredSlotsAndReserve(void* payload) {
    auto& state = *static_cast<RegisteredIndexConstruction*>(payload);
    ::nfs::array::ConstructElements(state.storage, 0x30u, 3,
        InitializeRegisteredSlot, RegisteredElementDestructor());
    // Native680be0 activates owner state0 after all three headers exist.
    state.constructed = true;
    for (unsigned index = 0u; index != 3u; ++index) {
        InterfaceIndex::At(state.storage, index).Reserve(8u);
    }
    state.constructed = false;
}

void CleanupRegisteredSlots(void* payload) {
    auto& state = *static_cast<RegisteredIndexConstruction*>(payload);
    if (state.constructed) {
        state.constructed = false;
        InterfaceIndex::DestroyRegisteredSlots(state.storage);
    }
}
}

void InterfaceIndex::InitializeEntityHeader() {
    words = nullptr;
    capacity = 0u;
    count = 0u;
    policy = reinterpret_cast<InterfaceIndexPolicy*>(
        NFS_AT(rdata_008AA2D4, 0x1e0u));
}

void* InterfaceIndex::ConstructEntitySlots(void* storage) {
    EntityIndexConstruction state{storage, false};
    platform::RunWithRuntimeCleanup(
        ConstructSlotsAndReserve, CleanupConstructedSlots, &state);
    return storage;
}

void InterfaceIndex::DestroyEntitySlots(void* storage) {
    ::nfs::array::DestroyElements(storage, 0x30u, 4, ElementDestructor());
}

void InterfaceIndex::InitializeEntityInterfaces() {
    ConstructEntitySlots(EntityInterfaceSlot(0u));
}

void InterfaceIndex::DestroyEntityInterfaces() {
    DestroyEntitySlots(EntityInterfaceSlot(0u));
}

void InterfaceIndex::InitializeRegisteredHeader() {
    words = nullptr;
    capacity = 0u;
    count = 0u;
    policy = reinterpret_cast<InterfaceIndexPolicy*>(
        NFS_AT(rdata_008AA2D4, 0x1c8u));
}

void* InterfaceIndex::ConstructRegisteredSlots(void* storage) {
    RegisteredIndexConstruction state{storage, false};
    platform::RunWithRuntimeCleanup(
        ConstructRegisteredSlotsAndReserve, CleanupRegisteredSlots, &state);
    return storage;
}

void InterfaceIndex::DestroyRegisteredSlots(void* storage) {
    ::nfs::array::DestroyElements(storage, 0x30u, 3,
                               RegisteredElementDestructor());
}

void InterfaceIndex::InitializeRegisteredInterfaces() {
    ConstructRegisteredSlots(&Registered(0u));
}

void InterfaceIndex::DestroyRegisteredInterfaces() {
    DestroyRegisteredSlots(&Registered(0u));
}

void* NFS_THISCALL InitializeEntityIndex(void* storage) {
    static_cast<InterfaceIndex*>(storage)->InitializeEntityHeader();
    return storage;
}

void* NFS_THISCALL ConstructEntityInterfaceSlots(void* storage) {
    return InterfaceIndex::ConstructEntitySlots(storage);
}

void NFS_THISCALL DestroyEntityInterfaceSlots(void* storage) {
    InterfaceIndex::DestroyEntitySlots(storage);
}

void* NFS_THISCALL InitializeRegisteredIndex(void* storage) {
    static_cast<InterfaceIndex*>(storage)->InitializeRegisteredHeader();
    return storage;
}

void* NFS_THISCALL ConstructRegisteredInterfaceSlots(void* storage) {
    return InterfaceIndex::ConstructRegisteredSlots(storage);
}

void NFS_THISCALL DestroyRegisteredInterfaceSlots(void* storage) {
    InterfaceIndex::DestroyRegisteredSlots(storage);
}
}

NFS_BIND_CODE(0x006801c0, nfs::sim::InitializeEntityIndex);
NFS_DIAGNOSTIC_CODE(0x006801c0, nfs::sim::InitializeEntityIndex);
NFS_BIND_CODE(0x00680c50, nfs::sim::ConstructEntityInterfaceSlots);
NFS_DIAGNOSTIC_CODE(0x00680c50, nfs::sim::ConstructEntityInterfaceSlots);
NFS_BIND_CODE(0x00681270, nfs::sim::DestroyEntityInterfaceSlots);
NFS_DIAGNOSTIC_CODE(0x00681270, nfs::sim::DestroyEntityInterfaceSlots);
NFS_BIND_CODE(0x0088e980, nfs::sim::InterfaceIndex::DestroyEntityInterfaces);
NFS_DIAGNOSTIC_CODE(0x0088e980, nfs::sim::InterfaceIndex::DestroyEntityInterfaces);
NFS_BIND_CODE(0x006801a0, nfs::sim::InitializeRegisteredIndex);
NFS_DIAGNOSTIC_CODE(0x006801a0, nfs::sim::InitializeRegisteredIndex);
NFS_BIND_CODE(0x00680be0, nfs::sim::ConstructRegisteredInterfaceSlots);
NFS_DIAGNOSTIC_CODE(0x00680be0, nfs::sim::ConstructRegisteredInterfaceSlots);
NFS_BIND_CODE(0x00681280, nfs::sim::DestroyRegisteredInterfaceSlots);
NFS_DIAGNOSTIC_CODE(0x00681280, nfs::sim::DestroyRegisteredInterfaceSlots);
NFS_BIND_CODE(0x0088e990, nfs::sim::InterfaceIndex::DestroyRegisteredInterfaces);
NFS_DIAGNOSTIC_CODE(0x0088e990, nfs::sim::InterfaceIndex::DestroyRegisteredInterfaces);

NFS_BIND_CODE(0x00887130, nfs::sim::InitializeEntityInterfacesAtStartup);
NFS_DIAGNOSTIC_CODE(0x00887130, nfs::sim::InitializeEntityInterfacesAtStartup);
NFS_BIND_CODE(0x00887150, nfs::sim::InitializeRegisteredInterfacesAtStartup);
NFS_DIAGNOSTIC_CODE(0x00887150, nfs::sim::InitializeRegisteredInterfacesAtStartup);
