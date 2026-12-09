#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/car/lifecycle/interface_deletion.h"
#include "game/attrib/behavior_component.h"
#include "game/car/legacy/resetcar.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/object.h"
#include "game/sim/registered_interface.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {

// Only the protocol needed by native6A4434..6A443A is established here.
struct ResetService;
struct __attribute__((may_alias)) ResetServiceTable {
    unsigned char unk_00[0x10];
    using Release = void NFS_THISCALL(ResetService*, unsigned, unsigned);
    Release* volatile release;
};
struct __attribute__((may_alias)) ResetService {
    ResetServiceTable* volatile table;
};
static_assert(offsetof(ResetServiceTable, release) == 0x10);

struct __attribute__((may_alias)) ResetCarDestructionResources {
    volatile unsigned primaryTable;
    unsigned char unk_04[4];
    volatile unsigned secondaryTable;
    unsigned char unk_0c[0x40];
    sim::RegisteredInterface listener;
    unsigned char unk_54[0x9c];
    ResetService* volatile service;
    void* volatile task;
};
static_assert(offsetof(ResetCarDestructionResources, listener) == 0x4c);
static_assert(offsetof(ResetCarDestructionResources, service) == 0xf0);
static_assert(offsetof(ResetCarDestructionResources, task) == 0xf4);
static_assert(sizeof(ResetCarDestructionResources) == sizeof(ResetCar));

struct ResetCarDestruction {
    ResetCar* const car;
    volatile int credit = -1;

    ResetCarDestructionResources& Resources() const {
        return *reinterpret_cast<ResetCarDestructionResources*>(car);
    }
    void DetachTaskAndService() {
        auto& resources = Resources();
        void* task = resources.task;
        // Native6A4416 captures the task before arming the remaining credits.
        asm volatile("" : "+r"(task) :: "memory");
        credit = 1;
        reinterpret_cast<sim::SimObject*>(car)->RemoveTask(task);
        ResetService* const service = resources.service;
        if (service != nullptr) {
            ResetServiceTable* const table = service->table;
            table->release(service, 0, 0);
        }
    }
    void RemoveListenerAndBase() {
        auto& resources = Resources();
        resources.listener.table = NFS_AT(sharedUnitAndBaseInterface, 0x4);
        void* const registry = resources.listener.registry;
        credit = 0;
        stl::SortedRemoveValue8(registry, &resources.listener);
        credit = -1;
        resources.primaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorPrimaryTableOffset);
        resources.secondaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorSecondaryTableOffset);
        reinterpret_cast<sim::SimObject*>(car)->Destroy();
    }
    static void DestroyMembers(void* payload) {
        auto& state = *static_cast<ResetCarDestruction*>(payload);
        auto& resources = state.Resources();
        resources.primaryTable = NFS_AT(rdata_008ABA10, 0x1c);
        resources.secondaryTable = NFS_AT(rdata_008ABA10, 0x14);
        resources.listener.table = NFS_AT(rdata_008ABA10);
        state.DetachTaskAndService();
        state.RemoveListenerAndBase();
    }
    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<ResetCarDestruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        switch (credit) {
        case 1:
            sim::RegisteredInterface::ReleaseStorage(state.car != nullptr
                ? &state.Resources().listener : nullptr);
            break;
        case 0: ::nfs::attrib::Behavior::ReleaseBaseEntry(state.car); break;
        default: break;
        }
    }
    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<ResetCarDestruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};
}  // namespace

void ResetCar::Destroy() {
    ResetCarDestruction destruction{this};
    platform::RunWithRuntimeCleanup(&ResetCarDestruction::DestroyMembers,
                                   &ResetCarDestruction::ReleaseRemaining, &destruction);
}
void NFS_THISCALL ResetCar::DestroyEntry(void* self) {
    static_cast<ResetCar*>(self)->Destroy();
}
void* ResetCar::DeleteIncoming(ResetCar* car,
                              const volatile unsigned char* originalFlags) {
    DestroyEntry(car);
    // Native6B06A8 reads the original first-formal byte after destruction.
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && car != nullptr) {
        memory::FastMemFree(memory::kFastMem, car, sizeof(*car), nullptr);
    }
    return car;
}
__attribute__((naked, noipa)) void* NFS_THISCALL ResetCar::DeleteEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&ResetCar::DeleteIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a43e0, nfs::car::ResetCar::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006a43e0, nfs::car::ResetCar::DestroyEntry);
NFS_BIND_CODE(0x006b06a0, nfs::car::ResetCar::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b06a0, nfs::car::ResetCar::DeleteEntry);

NFS_BIND_CODE(0x006a4310, nfs::car::DeleteFromBorrowedInterface<nfs::car::ResetCar, 0x08u>);
NFS_DIAGNOSTIC_CODE(0x006a4310, nfs::car::DeleteFromBorrowedInterface<nfs::car::ResetCar, 0x08u>);
NFS_BIND_CODE(0x006a4320, nfs::car::DeleteFromBorrowedInterface<nfs::car::ResetCar, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006a4320, nfs::car::DeleteFromBorrowedInterface<nfs::car::ResetCar, 0x4cu>);
