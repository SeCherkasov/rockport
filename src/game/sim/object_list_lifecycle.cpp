#include "core/original_data/shared/registered_physics_dispatch.h"
#include "game/sim/object_lists.h"
#include "game/car/original_data/objects.h"
#include "game/math/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "game/array/deleting_entry.h"
#include "game/runtime/exit_registry.h"
#include "platform/runtime_cleanup.h"
#include "game/array/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"

namespace nfs::sim {
namespace {
struct ListRelease {
    ObjectEntryList* list;
    ObjectEntryListPolicy* ownerPolicy;
    ObjectEntryListPolicy* basePolicy;
    unsigned count;
};
__attribute__((noipa, force_align_arg_pointer)) void RestoreListBase(void* payload) {
    auto& release = *static_cast<ListRelease*>(payload);
    static_cast<volatile ObjectEntryList*>(release.list)->policy = release.basePolicy;
}
__attribute__((noipa, force_align_arg_pointer)) void ReleaseListStorage(void* payload) {
    auto& release = *static_cast<ListRelease*>(payload);
    auto& list = *static_cast<volatile ObjectEntryList*>(release.list);
    if (static_cast<int>(release.count) > 0) list.count = 0u;
    ObjectEntry* const entries = list.entries;
    if (entries != nullptr) {
        const unsigned capacity = list.capacity;
        // A destructor uses its fixed owner policy, even if a callback has
        // replaced the policy pointer published in the list object.
        ObjectEntryListPolicy::Free* const free = release.ownerPolicy->free;
        free(release.list, entries, capacity);
        list.entries = nullptr;
        list.capacity = 0u;
        list.count = 0u;
    }
}
struct PairRelease {
    ObjectEntryList* retired;
    ObjectEntryList* active;
    ObjectEntryListPolicy* ownerPolicy;
    ObjectEntryListPolicy* basePolicy;
    volatile bool retiredArmed;
};
__attribute__((noipa, force_align_arg_pointer)) void ReleaseRetiredOnUnwind(void* payload) {
    auto& release = *static_cast<PairRelease*>(payload);
    if (!release.retiredArmed) return;
    release.retiredArmed = false;
    release.retired->DestroyStorage(release.ownerPolicy, release.basePolicy);
}
__attribute__((noipa, force_align_arg_pointer)) void ReleasePairStorage(void* payload) {
    auto& release = *static_cast<PairRelease*>(payload);
    release.active->DestroyStorage(release.ownerPolicy, release.basePolicy);
    // Native state becomes -1 before the normal retired-list destructor.
    release.retiredArmed = false;
    release.retired->DestroyStorage(release.ownerPolicy, release.basePolicy);
}
ObjectEntryListPolicy* Policy(unsigned address) {
    return reinterpret_cast<ObjectEntryListPolicy*>(address);
}

constexpr unsigned kVehicleOpeningCapacity = 0xa0u;

ObjectEntryListPolicy* VehicleOwnerPolicy() { return Policy(NFS_AT(rdata_008A9A78, 0x1e0)); }
ObjectEntryListPolicy* VehicleBasePolicy() { return Policy(NFS_AT(rdata_008A9504, 0x180)); }

struct VehicleListInitialization {
    VehicleObjectListStorage* storage;
    volatile int state = -1;
};

__attribute__((noipa, force_align_arg_pointer)) void InitializeVehicleLists(void* payload) {
    auto& pending = *static_cast<VehicleListInitialization*>(payload);
    auto* const policy = Policy(NFS_AT(vehicleEntryListPolicyDispatch));
    auto& retired = pending.storage->retired;
    auto& active = pending.storage->active;
    retired.InitializeStorage(policy);
    pending.state = 0;
    active.InitializeStorage(policy);
    pending.state = 1;
    retired.Reserve(kVehicleOpeningCapacity);
    active.Reserve(kVehicleOpeningCapacity);
    pending.state = -1;
}

__attribute__((noipa, force_align_arg_pointer)) void ReleaseVehicleListCredit(void* payload) {
    auto& pending = *static_cast<VehicleListInitialization*>(payload);
    const int state = pending.state;
    pending.state = state - 1;
    if (state == 1) {
        pending.storage->active.DestroyStorage(VehicleOwnerPolicy(), VehicleBasePolicy());
    } else if (state == 0) {
        pending.storage->retired.DestroyStorage(VehicleOwnerPolicy(), VehicleBasePolicy());
    }
}

__attribute__((noipa, force_align_arg_pointer)) void ReleaseVehicleListCredits(void* payload) {
    while (static_cast<VehicleListInitialization*>(payload)->state >= 0)
        platform::RunWithRuntimeCleanup(ReleaseVehicleListCredit, ReleaseVehicleListCredits, payload);
}

__attribute__((noipa, force_align_arg_pointer))
void* NFS_THISCALL ConstructVehicleListPair(void* storage) {
    VehicleListInitialization pending{static_cast<VehicleObjectListStorage*>(storage)};
    platform::RunWithRuntimeCleanup(InitializeVehicleLists, ReleaseVehicleListCredits, &pending);
    return storage;
}

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL DestroyVehicleListPair(void* storage) {
    auto& pair = *static_cast<VehicleObjectListStorage*>(storage);
    PairRelease release{&pair.retired, &pair.active,
                        VehicleOwnerPolicy(), VehicleBasePolicy(), true};
    platform::RunWithRuntimeCleanup(ReleasePairStorage, ReleaseRetiredOnUnwind, &release);
}

void DestroyGlobalVehicleLists() { DestroyVehicleListPair(&VehicleListStorage()); }

int InitializeGlobalVehicleLists() {
    ConstructVehicleListPair(&VehicleListStorage());
    return runtime::ExitRegistry::RegisterAtExit(&DestroyGlobalVehicleLists);
}
}  // namespace

void ObjectEntryList::InitializeStorage(ObjectEntryListPolicy* initialPolicy) {
    auto& storage = *static_cast<volatile ObjectEntryList*>(this);
    storage.entries = nullptr;
    storage.capacity = 0u;
    storage.count = 0u;
    storage.policy = initialPolicy;
}

void DeferredObjectLists::InitializeStorage(ObjectEntryListPolicy* initialPolicy,
                                          unsigned capacity) {
    // Both headers exist before the first reserve callback can inspect them.
    retired_.InitializeStorage(initialPolicy);
    active_.InitializeStorage(initialPolicy);
    retired_.Reserve(capacity);
    active_.Reserve(capacity);
}

void* NFS_THISCALL DeferredObjectLists::InitializeEntityStorage(void* storage) {
    auto* const bytes = static_cast<unsigned char*>(storage);
    DeferredObjectLists lists{*static_cast<ObjectEntryList*>(storage),
        *reinterpret_cast<ObjectEntryList*>(bytes + 0x50u),
        *reinterpret_cast<unsigned*>(bytes + 0xa0u)};
    lists.InitializeStorage(Policy(NFS_AT(rdata_008B06E8, 0x18)), 8u);
    return storage;
}

void* NFS_THISCALL DeferredObjectLists::InitializeModelStorage(void* storage) {
    auto& pair = *static_cast<ModelObjectListStorage*>(storage);
    DeferredObjectLists lists{pair.retired, pair.active, pair.total};
    lists.InitializeStorage(Policy(NFS_AT(rdata_008B06E8, 0x30)), 0x8f8u);
    return storage;
}

void ObjectEntryList::DestroyStorage(ObjectEntryListPolicy* ownerPolicy,
                                   ObjectEntryListPolicy* basePolicy) {
    auto& list = *static_cast<volatile ObjectEntryList*>(this);
    list.policy = ownerPolicy;
    // The count read precedes the native state0 publication. A fault here
    // must not run the base-table restore action.
    const unsigned count = list.count;
    ListRelease release{this, ownerPolicy, basePolicy, count};
    platform::RunWithRuntimeCleanup(ReleaseListStorage, RestoreListBase, &release);
}
void DeferredObjectLists::DestroyStorage(ObjectEntryListPolicy* ownerPolicy,
                                       ObjectEntryListPolicy* basePolicy) {
    PairRelease release{&retired_, &active_, ownerPolicy, basePolicy, true};
    platform::RunWithRuntimeCleanup(ReleasePairStorage, ReleaseRetiredOnUnwind, &release);
}

namespace {

void DestroyEntityObjectLists() {
    EntityObjectLists().DestroyStorage(Policy(NFS_AT(rdata_008B0674, 0x18)),
                                      Policy(NFS_AT(rdata_008B0488, 0x18)));
}
void DestroyModelObjectLists() {
    ModelObjectLists().DestroyStorage(Policy(NFS_AT(rdata_008B0674, 0x30)),
                                     Policy(NFS_AT(rdata_008B0488, 0x30)));
}

int InitializeEntityObjectLists() {
    DeferredObjectLists::InitializeEntityStorage(&EntityListStorage());
    return runtime::ExitRegistry::RegisterAtExit(&DestroyEntityObjectLists);
}

int InitializeModelObjectLists() {
    DeferredObjectLists::InitializeModelStorage(&ModelListStorage());
    return runtime::ExitRegistry::RegisterAtExit(&DestroyModelObjectLists);
}

}  // namespace

__attribute__((noipa, force_align_arg_pointer)) void NFS_THISCALL DestroyEntityListPair(
    void* storage) {
    auto* const bytes = static_cast<unsigned char*>(storage);
    DeferredObjectLists lists{*static_cast<ObjectEntryList*>(storage),
        *reinterpret_cast<ObjectEntryList*>(bytes + 0x50u),
        *reinterpret_cast<unsigned*>(bytes + 0xa0u)};
    lists.DestroyStorage(Policy(NFS_AT(rdata_008B0674, 0x18)), Policy(NFS_AT(rdata_008B0488, 0x18)));
}
__attribute__((noipa, force_align_arg_pointer)) void NFS_THISCALL DestroyModelListPair(
    void* storage) {
    auto& pair = *static_cast<ModelObjectListStorage*>(storage);
    DeferredObjectLists lists{pair.retired, pair.active, pair.total};
    lists.DestroyStorage(Policy(NFS_AT(rdata_008B0674, 0x30)), Policy(NFS_AT(rdata_008B0488, 0x30)));
}
}  // namespace nfs::sim

namespace nfs::array {
template <> __attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL Destroy<Vtables_67d150>(void* storage) {
    static_cast<sim::ObjectEntryList*>(storage)->DestroyStorage(
        reinterpret_cast<sim::ObjectEntryListPolicy*>(Vtables_67d150::kVtable.Address()),
        reinterpret_cast<sim::ObjectEntryListPolicy*>(Vtables_67d150::kBaseVtable.Address()));
}
template <> __attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL Destroy<Vtables_6f5b30>(void* storage) {
    static_cast<sim::ObjectEntryList*>(storage)->DestroyStorage(
        reinterpret_cast<sim::ObjectEntryListPolicy*>(NFS_AT(rdata_008B0674)),
        reinterpret_cast<sim::ObjectEntryListPolicy*>(NFS_AT(rdata_008B0488)));
}
template <> __attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL Destroy<Vtables_6f5cf0>(void* storage) {
    static_cast<sim::ObjectEntryList*>(storage)->DestroyStorage(
        reinterpret_cast<sim::ObjectEntryListPolicy*>(NFS_AT(rdata_008B0674, 0x18)),
        reinterpret_cast<sim::ObjectEntryListPolicy*>(NFS_AT(rdata_008B0488, 0x18)));
}
template <> __attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL Destroy<Vtables_6f6040>(void* storage) {
    static_cast<sim::ObjectEntryList*>(storage)->DestroyStorage(
        reinterpret_cast<sim::ObjectEntryListPolicy*>(NFS_AT(rdata_008B0674, 0x30)),
        reinterpret_cast<sim::ObjectEntryListPolicy*>(NFS_AT(rdata_008B0488, 0x30)));
}
}  // namespace nfs::array
NFS_BIND_CODE(0x006f5b30, nfs::array::Destroy<nfs::array::Vtables_6f5b30>);
NFS_DIAGNOSTIC_CODE(0x006f5b30, nfs::array::Destroy<nfs::array::Vtables_6f5b30>);
NFS_BIND_CODE(0x006f6ef0, nfs::array::Destroy<nfs::array::Vtables_6f5b30>);
NFS_DIAGNOSTIC_CODE(0x006f6ef0, nfs::array::Destroy<nfs::array::Vtables_6f5b30>);
NFS_BIND_CODE(0x006f5cf0, nfs::array::Destroy<nfs::array::Vtables_6f5cf0>);
NFS_DIAGNOSTIC_CODE(0x006f5cf0, nfs::array::Destroy<nfs::array::Vtables_6f5cf0>);
NFS_BIND_CODE(0x006f6f20, nfs::array::Destroy<nfs::array::Vtables_6f5cf0>);
NFS_DIAGNOSTIC_CODE(0x006f6f20, nfs::array::Destroy<nfs::array::Vtables_6f5cf0>);
NFS_BIND_CODE(0x006f6040, nfs::array::Destroy<nfs::array::Vtables_6f6040>);
NFS_DIAGNOSTIC_CODE(0x006f6040, nfs::array::Destroy<nfs::array::Vtables_6f6040>);
NFS_BIND_CODE(0x006f6f50, nfs::array::Destroy<nfs::array::Vtables_6f6040>);
NFS_DIAGNOSTIC_CODE(0x006f6f50, nfs::array::Destroy<nfs::array::Vtables_6f6040>);
NFS_BIND_CODE(0x006f83e0, nfs::sim::DestroyEntityListPair);
NFS_DIAGNOSTIC_CODE(0x006f83e0, nfs::sim::DestroyEntityListPair);
NFS_BIND_CODE(0x006f8570, nfs::sim::DestroyModelListPair);
NFS_DIAGNOSTIC_CODE(0x006f8570, nfs::sim::DestroyModelListPair);
NFS_BIND_CODE(0x006f7890, nfs::sim::DeferredObjectLists::InitializeEntityStorage);
NFS_DIAGNOSTIC_CODE(0x006f7890, nfs::sim::DeferredObjectLists::InitializeEntityStorage);
NFS_BIND_CODE(0x006f7950, nfs::sim::DeferredObjectLists::InitializeModelStorage);
NFS_DIAGNOSTIC_CODE(0x006f7950, nfs::sim::DeferredObjectLists::InitializeModelStorage);

NFS_BIND_CODE(0x00888fb0, nfs::sim::InitializeEntityObjectLists);
NFS_DIAGNOSTIC_CODE(0x00888fb0, nfs::sim::InitializeEntityObjectLists);
NFS_BIND_CODE(0x00888fd0, nfs::sim::InitializeModelObjectLists);
NFS_DIAGNOSTIC_CODE(0x00888fd0, nfs::sim::InitializeModelObjectLists);
NFS_BIND_CODE(0x0088eb20, nfs::sim::DestroyEntityObjectLists);
NFS_DIAGNOSTIC_CODE(0x0088eb20, nfs::sim::DestroyEntityObjectLists);
NFS_BIND_CODE(0x0088eb30, nfs::sim::DestroyModelObjectLists);
NFS_DIAGNOSTIC_CODE(0x0088eb30, nfs::sim::DestroyModelObjectLists);

// Scalar deletion uses the same array policy as ordinary destruction.
NFS_BIND_CODE(0x006f6280, nfs::array::DeleteArrayStorage<0x006f6280, nfs::array::Vtables_6f5b30>);
NFS_DIAGNOSTIC_CODE(0x006f6280, nfs::array::DeleteArrayStorage<0x006f6280, nfs::array::Vtables_6f5b30>);
NFS_BIND_CODE(0x006f62c0, nfs::array::DeleteArrayStorage<0x006f62c0, nfs::array::Vtables_6f5cf0>);
NFS_DIAGNOSTIC_CODE(0x006f62c0, nfs::array::DeleteArrayStorage<0x006f62c0, nfs::array::Vtables_6f5cf0>);
NFS_BIND_CODE(0x006f6300, nfs::array::DeleteArrayStorage<0x006f6300, nfs::array::Vtables_6f6040>);
NFS_DIAGNOSTIC_CODE(0x006f6300, nfs::array::DeleteArrayStorage<0x006f6300, nfs::array::Vtables_6f6040>);
NFS_BIND_CODE(0x006f7a50, nfs::array::DeleteArrayStorage<0x006f7a50, nfs::array::Vtables_6f5b30>);
NFS_DIAGNOSTIC_CODE(0x006f7a50, nfs::array::DeleteArrayStorage<0x006f7a50, nfs::array::Vtables_6f5b30>);
NFS_BIND_CODE(0x006f7a70, nfs::array::DeleteArrayStorage<0x006f7a70, nfs::array::Vtables_6f5cf0>);
NFS_DIAGNOSTIC_CODE(0x006f7a70, nfs::array::DeleteArrayStorage<0x006f7a70, nfs::array::Vtables_6f5cf0>);
NFS_BIND_CODE(0x006f7a90, nfs::array::DeleteArrayStorage<0x006f7a90, nfs::array::Vtables_6f6040>);
NFS_DIAGNOSTIC_CODE(0x006f7a90, nfs::array::DeleteArrayStorage<0x006f7a90, nfs::array::Vtables_6f6040>);

NFS_BIND_CODE(0x0067ff80, nfs::sim::ConstructVehicleListPair);
NFS_DIAGNOSTIC_CODE(0x0067ff80, nfs::sim::ConstructVehicleListPair);
NFS_BIND_CODE(0x00680950, nfs::sim::DestroyVehicleListPair);
NFS_DIAGNOSTIC_CODE(0x00680950, nfs::sim::DestroyVehicleListPair);
NFS_BIND_CODE(0x00887750, nfs::sim::InitializeGlobalVehicleLists);
NFS_DIAGNOSTIC_CODE(0x00887750, nfs::sim::InitializeGlobalVehicleLists);
NFS_BIND_CODE(0x0067d150, nfs::array::Destroy<nfs::array::Vtables_67d150>);
NFS_DIAGNOSTIC_CODE(0x0067d150, nfs::array::Destroy<nfs::array::Vtables_67d150>);
NFS_BIND_CODE(0x0067f500, nfs::array::Destroy<nfs::array::Vtables_67d150>);
NFS_DIAGNOSTIC_CODE(0x0067f500, nfs::array::Destroy<nfs::array::Vtables_67d150>);
