#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/car/lifecycle/interface_deletion.h"
#include "game/attrib/behavior_component.h"
#include "game/car/suspension/suspension_base.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/object.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
struct BaseDestruction {
    SuspensionBase* const suspension;
    volatile int credit = -1;

    sim::RegisteredInterface* Listener() const {
        return suspension != nullptr ? &suspension->suspensionInterface : nullptr;
    }

    static void DestroyMembers(void* payload) {
        auto& state = *static_cast<BaseDestruction*>(payload);
        state.credit = 1;
        state.suspension->attributes.Release();
        // Native 0x0069D0D3 lowers the remaining credit before selecting the
        // possibly-null listener, its table publication and registry read.
        state.credit = 0;
        sim::RegisteredInterface* const listener = state.Listener();
        listener->table = NFS_AT(sharedUnitAndBaseInterface, 0x4);
        void* const registry = listener->registry;
        stl::SortedRemoveValue8(registry, listener);
        state.credit = -1;
        state.suspension->primaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorPrimaryTableOffset);
        state.suspension->secondaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorSecondaryTableOffset);
        reinterpret_cast<sim::SimObject*>(state.suspension)->Destroy();
    }

    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<BaseDestruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        if (credit == 1) {
            sim::RegisteredInterface::ReleaseStorage(state.Listener());
        } else if (credit == 0) {
            ::nfs::attrib::Behavior::ReleaseBaseEntry(state.suspension);
        }
    }

    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<BaseDestruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};
}  // namespace

void SuspensionBase::Destroy() {
    BaseDestruction destruction{this};
    platform::RunWithRuntimeCleanup(&BaseDestruction::DestroyMembers,
                                   &BaseDestruction::ReleaseRemaining, &destruction);
}

void NFS_THISCALL SuspensionBase::DestroyEntry(void* self) {
    static_cast<SuspensionBase*>(self)->Destroy();
}

void* SuspensionBase::DeleteIncoming(SuspensionBase* suspension,
                                     const volatile unsigned char* originalFlags) {
    DestroyEntry(suspension);
    // Native 0x006B1B88 observes the original physical flags byte after teardown.
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && suspension != nullptr) {
        memory::FastMemFree(memory::kFastMem, suspension,
                            sizeof(SuspensionBase), nullptr);
    }
    return suspension;
}

__attribute__((naked, noipa)) void* NFS_THISCALL SuspensionBase::DeleteEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SuspensionBase::DeleteIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0069d0a0, nfs::car::SuspensionBase::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0069d0a0, nfs::car::SuspensionBase::DestroyEntry);
NFS_BIND_CODE(0x006b1b80, nfs::car::SuspensionBase::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b1b80, nfs::car::SuspensionBase::DeleteEntry);

NFS_BIND_CODE(0x006b1b60, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionBase, 0x08u>);
NFS_DIAGNOSTIC_CODE(0x006b1b60, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionBase, 0x08u>);
NFS_BIND_CODE(0x006b1b70, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionBase, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006b1b70, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionBase, 0x4cu>);
