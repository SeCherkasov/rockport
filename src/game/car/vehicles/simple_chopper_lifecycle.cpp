#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/car/lifecycle/interface_deletion.h"
#include "game/attrib/behavior_component.h"
#include "game/car/vehicles/simplechopper.h"
#include "game/attrib/collections/collection_handle.h"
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
struct __attribute__((may_alias)) ChopperDestructionResources {
    volatile unsigned primaryTable;
    unsigned char unk_04[4];
    volatile unsigned secondaryTable;
    unsigned char unk_0c[0x40];
    sim::RegisteredInterface listener;
    unsigned char unk_54[0x48];
    attrib::CollectionHandle specifications;
    attrib::CollectionHandle secondaryAttributes;
    unsigned char unk_c4[0x10];
};
static_assert(offsetof(ChopperDestructionResources, listener) == 0x4c);
static_assert(offsetof(ChopperDestructionResources, specifications) == 0x9c);
static_assert(offsetof(ChopperDestructionResources, secondaryAttributes) == 0xb0);
static_assert(sizeof(ChopperDestructionResources) == sizeof(SimpleChopper));

struct ChopperDestruction {
    SimpleChopper* const chopper;
    volatile int credit = -1;

    ChopperDestructionResources& Resources() const {
        return *reinterpret_cast<ChopperDestructionResources*>(chopper);
    }

    static void DestroyMembers(void* payload) {
        auto& state = *static_cast<ChopperDestruction*>(payload);
        auto& resources = state.Resources();
        resources.primaryTable = NFS_AT(rdata_008AB890);
        resources.secondaryTable = NFS_AT(rdata_008AB6A0, 0x1e4);
        resources.listener.table = NFS_AT(rdata_008AB6A0, 0x1cc);
        state.credit = 2;
        resources.secondaryAttributes.Release();
        state.credit = 1;
        resources.specifications.Release();
        resources.listener.table = NFS_AT(sharedUnitAndBaseInterface, 0x4);
        void* const registry = resources.listener.registry;
        state.credit = 0;
        stl::SortedRemoveValue8(registry, &resources.listener);
        state.credit = -1;
        resources.primaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorPrimaryTableOffset);
        resources.secondaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorSecondaryTableOffset);
        reinterpret_cast<sim::SimObject*>(state.chopper)->Destroy();
    }

    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<ChopperDestruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        switch (credit) {
        case 2: state.Resources().specifications.Release(); break;
        case 1:
            // Native action87C7C8 preserves a null whole-object branch.
            sim::RegisteredInterface::ReleaseStorage(state.chopper != nullptr
                ? &state.Resources().listener : nullptr);
            break;
        case 0: ::nfs::attrib::Behavior::ReleaseBaseEntry(state.chopper); break;
        default: break;
        }
    }
    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<ChopperDestruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};
}  // namespace

void SimpleChopper::Destroy() {
    ChopperDestruction destruction{this};
    platform::RunWithRuntimeCleanup(&ChopperDestruction::DestroyMembers,
                                   &ChopperDestruction::ReleaseRemaining, &destruction);
}
void NFS_THISCALL SimpleChopper::DestroyEntry(void* self) {
    static_cast<SimpleChopper*>(self)->Destroy();
}

void* SimpleChopper::DeleteIncoming(SimpleChopper* chopper,
                                   const volatile unsigned char* originalFlags) {
    DestroyEntry(chopper);
    // Native6B0268 reads the actual first-formal byte after destruction.
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && chopper != nullptr) {
        memory::FastMemFree(memory::kFastMem, chopper, sizeof(*chopper), nullptr);
    }
    return chopper;
}
__attribute__((naked, noipa)) void* NFS_THISCALL SimpleChopper::DeleteEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SimpleChopper::DeleteIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a1dd0, nfs::car::SimpleChopper::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006a1dd0, nfs::car::SimpleChopper::DestroyEntry);
NFS_BIND_CODE(0x006b0260, nfs::car::SimpleChopper::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b0260, nfs::car::SimpleChopper::DeleteEntry);

NFS_BIND_CODE(0x006a1fa0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SimpleChopper, 0x08u>);
NFS_DIAGNOSTIC_CODE(0x006a1fa0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SimpleChopper, 0x08u>);
NFS_BIND_CODE(0x006a1fb0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SimpleChopper, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006a1fb0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SimpleChopper, 0x4cu>);
