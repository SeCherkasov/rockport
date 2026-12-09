#include "game/car/lifecycle/interface_deletion.h"
#include "game/car/powertrain/enginedragster.h"
#include "game/car/powertrain/engineracer.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
struct DragsterDestruction {
    EngineDragster* const engine;
    int credit = -1;

    static void DestroyMembers(void* payload) {
        auto& state = *static_cast<DragsterDestruction*>(payload);
        state.credit = 1;
        sim::RegisteredInterface* const torque = state.engine != nullptr
            ? &state.engine->torqueListener : nullptr;
        // Native6B3E25 holds this registry before publishing the release table.
        void* const registry = torque->registry;
        torque->table = NFS_AT(sharedUnitAndBaseInterface, 0x4);
        stl::SortedRemoveValue8(registry, torque);

        state.credit = 0;
        sim::RegisteredInterface* const boost = state.engine != nullptr
            ? &state.engine->boostListener : nullptr;
        // The second release publishes its table before reading its registry.
        boost->Release();
        state.credit = -1;
        EngineRacer::DestroyEntry(state.engine);
    }

    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<DragsterDestruction*>(payload);
        const int credit = state.credit;
        --state.credit;
        if (credit == 1) {
            sim::RegisteredInterface* const boost = state.engine != nullptr
                ? &state.engine->boostListener : nullptr;
            boost->Release();
        } else if (credit == 0) {
            EngineRacer::DestroyEntry(state.engine);
        }
    }

    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<DragsterDestruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};
}  // namespace

void EngineDragster::Destroy() {
    DragsterDestruction destruction{this};
    platform::RunWithRuntimeCleanup(&DragsterDestruction::DestroyMembers,
                                   &DragsterDestruction::ReleaseRemaining, &destruction);
}

void NFS_THISCALL EngineDragster::DestroyEntry(void* self) {
    DragsterDestruction destruction{static_cast<EngineDragster*>(self)};
    platform::RunWithRuntimeCleanup(&DragsterDestruction::DestroyMembers,
                                   &DragsterDestruction::ReleaseRemaining, &destruction);
}

void* EngineDragster::DeleteIncoming(EngineDragster* engine,
                                    const volatile unsigned char* originalFlags) {
    DestroyEntry(engine);
    // Native6B3DC8 reads the original first formal after destruction.
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && engine != nullptr) {
        memory::FastMemFree(memory::kFastMem, engine, sizeof(EngineDragster), nullptr);
    }
    return engine;
}

__attribute__((naked, noipa)) void* NFS_THISCALL EngineDragster::DeleteEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&EngineDragster::DeleteIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b3df0, nfs::car::EngineDragster::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006b3df0, nfs::car::EngineDragster::DestroyEntry);
NFS_BIND_CODE(0x006b3dc0, nfs::car::EngineDragster::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b3dc0, nfs::car::EngineDragster::DeleteEntry);

NFS_BIND_CODE(0x006b3d30, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineDragster, 0x08u>);
NFS_DIAGNOSTIC_CODE(0x006b3d30, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineDragster, 0x08u>);
NFS_BIND_CODE(0x006b3d40, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineDragster, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006b3d40, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineDragster, 0x4cu>);
NFS_BIND_CODE(0x006b3d50, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineDragster, 0x54u>);
NFS_DIAGNOSTIC_CODE(0x006b3d50, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineDragster, 0x54u>);
NFS_BIND_CODE(0x006b3d60, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineDragster, 0x60u>);
NFS_DIAGNOSTIC_CODE(0x006b3d60, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineDragster, 0x60u>);
NFS_BIND_CODE(0x006b3d70, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineDragster, 0x68u>);
NFS_DIAGNOSTIC_CODE(0x006b3d70, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineDragster, 0x68u>);
NFS_BIND_CODE(0x006b3d80, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineDragster, 0x70u>);
NFS_DIAGNOSTIC_CODE(0x006b3d80, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineDragster, 0x70u>);
NFS_BIND_CODE(0x006b3d90, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineDragster, 0x78u>);
NFS_DIAGNOSTIC_CODE(0x006b3d90, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineDragster, 0x78u>);
NFS_BIND_CODE(0x006b3da0, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineDragster, 0x1acu>);
NFS_DIAGNOSTIC_CODE(0x006b3da0, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineDragster, 0x1acu>);
NFS_BIND_CODE(0x006b3db0, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineDragster, 0x1b4u>);
NFS_DIAGNOSTIC_CODE(0x006b3db0, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineDragster, 0x1b4u>);
