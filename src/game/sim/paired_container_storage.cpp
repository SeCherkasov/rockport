#include "game/sim/paired_container_storage.h"
#include "game/math/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "game/sim/object_lists.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/runtime/exit_registry.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::array {
struct Array;
struct Reserve_6ef850;
template <class T>
void NFS_THISCALL Reserve(Array* self, unsigned capacity);
} // namespace nfs::array

namespace nfs::sim {
namespace {

PairedContainerStorageView* GlobalPairedContainerStorage() {
    return reinterpret_cast<PairedContainerStorageView*>(&ActivityListStorage());
}

void DestroyGlobalPairedContainer() {
    PairedContainerStorage::Destroy(GlobalPairedContainerStorage());
}

int InitializeGlobalPairedContainer() {
    PairedContainerStorage::Initialize(GlobalPairedContainerStorage());
    return runtime::ExitRegistry::RegisterAtExit(&DestroyGlobalPairedContainer);
}

}  // namespace

void ContainerStoragePrefix::Initialize() {
    unk_04 = 0;
    unk_08 = 0;
    unk_0c = 0;
    table = NFS_AT(rdata_008B06E8);
}

void ContainerStoragePrefix::ReserveOpeningCapacity() {
    // Both native reservations request 28h, independently of unknown layout.
    array::Reserve<array::Reserve_6ef850>(
        reinterpret_cast<array::Array*>(this), 0x28u);
}

void ContainerStoragePrefix::DestroyNormally() {
    reinterpret_cast<ObjectEntryList*>(this)->DestroyStorage(
        reinterpret_cast<ObjectEntryListPolicy*>(NFS_AT(rdata_008B0674)),
        reinterpret_cast<ObjectEntryListPolicy*>(NFS_AT(rdata_008B0488)));
}

void ContainerStoragePrefix::Unwind() {
    // The native unwind entry is a tail alias of the ordinary destructor.
    // Both paths therefore keep the same owner/base policy and own cleanup.
    reinterpret_cast<ObjectEntryList*>(this)->DestroyStorage(
        reinterpret_cast<ObjectEntryListPolicy*>(NFS_AT(rdata_008B0674)),
        reinterpret_cast<ObjectEntryListPolicy*>(NFS_AT(rdata_008B0488)));
}

struct PairedContainerStorage::Lifetime {
    PairedContainerStorageView* storage;
    volatile int credit;
};

void PairedContainerStorage::ReleaseCredit(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.credit == 1) {
        lifetime.credit = 0;
        lifetime.storage->second.Unwind();
    } else if (lifetime.credit == 0) {
        lifetime.credit = -1;
        lifetime.storage->first.Unwind();
    }
}

void PairedContainerStorage::ReleaseRemaining(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    while (lifetime.credit >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
}

void PairedContainerStorage::InitializeContainers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    PairedContainerStorageView* const storage = lifetime.storage;
    storage->first.Initialize();
    lifetime.credit = 0;
    storage->second.Initialize();
    lifetime.credit = 1;
    storage->first.ReserveOpeningCapacity();
    storage->second.ReserveOpeningCapacity();
    lifetime.credit = -1;
}

__attribute__((noipa)) PairedContainerStorageView*
PairedContainerStorage::Initialize(PairedContainerStorageView* storage) {
    Lifetime lifetime{storage, -1};
    platform::RunWithRuntimeCleanup(
        InitializeContainers, ReleaseRemaining, &lifetime);
    return storage;
}

void PairedContainerStorage::DestroyContainers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    PairedContainerStorageView* const storage = lifetime.storage;
    lifetime.credit = 0;
    storage->second.DestroyNormally();
    lifetime.credit = -1;
    storage->first.DestroyNormally();
}

void PairedContainerStorage::Destroy(PairedContainerStorageView* storage) {
    Lifetime lifetime{storage, -1};
    platform::RunWithRuntimeCleanup(
        DestroyContainers, ReleaseRemaining, &lifetime);
}

void* NFS_THISCALL InitializePairedContainerStorage(void* self) {
    return PairedContainerStorage::Initialize(
        static_cast<PairedContainerStorageView*>(self));
}

void NFS_THISCALL DestroyPairedContainerStorage(void* self) {
    PairedContainerStorage::Destroy(
        static_cast<PairedContainerStorageView*>(self));
}

} // namespace nfs::sim

NFS_BIND_CODE(0x006f7780, nfs::sim::InitializePairedContainerStorage);
NFS_DIAGNOSTIC_CODE(0x006f7780, nfs::sim::InitializePairedContainerStorage);
NFS_BIND_CODE(0x006f82a0, nfs::sim::DestroyPairedContainerStorage);
NFS_DIAGNOSTIC_CODE(0x006f82a0, nfs::sim::DestroyPairedContainerStorage);

NFS_BIND_CODE(0x00888f90, nfs::sim::InitializeGlobalPairedContainer);
NFS_DIAGNOSTIC_CODE(0x00888f90, nfs::sim::InitializeGlobalPairedContainer);
NFS_BIND_CODE(0x0088eb10, nfs::sim::DestroyGlobalPairedContainer);
NFS_DIAGNOSTIC_CODE(0x0088eb10, nfs::sim::DestroyGlobalPairedContainer);
