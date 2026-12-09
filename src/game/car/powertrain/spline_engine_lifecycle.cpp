#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/car/lifecycle/interface_deletion.h"
#include "game/attrib/behavior_component.h"
#include "game/car/powertrain/enginespline.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/object.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
struct SplineDestruction {
    EngineSpline& engine;
    int credit = -1;

    static void DestroyMembers(void* payload) {
        auto& state = *static_cast<SplineDestruction*>(payload);
        EngineSpline& engine = state.engine;
        engine.primaryTable = NFS_AT(rdata_008AB6A0, 0x198);
        engine.secondaryTable = NFS_AT(rdata_008AB6A0, 0x190);
        engine.shiftListener.table = NFS_AT(rdata_008AB6A0, 0x160);
        engine.torqueListener.table = NFS_AT(rdata_008AB6A0, 0x120);
        engine.unk_5cTable = NFS_AT(rdata_008AB6A0, 0x11c);
        engine.unk_60Listener.table = NFS_AT(rdata_008AB6A0, 0x10c);

        // Native states name the remaining members, excluding the release
        // currently running. Successful normal destruction disarms them.
        state.credit = 7;
        engine.tireCollection.Release();
        state.credit = 6;
        engine.nosCollection.Release();
        state.credit = 5;
        engine.inductionCollection.Release();
        state.credit = 4;
        engine.transmissionCollection.Release();
        state.credit = 3;
        engine.engineCollection.Release();
        state.credit = 2;
        engine.unk_60Listener.Release();
        state.credit = 1;
        engine.torqueListener.Release();
        state.credit = 0;
        engine.shiftListener.Release();
        state.credit = -1;
        engine.primaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorPrimaryTableOffset);
        engine.secondaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorSecondaryTableOffset);
        reinterpret_cast<sim::SimObject*>(&engine)->Destroy();
    }

    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<SplineDestruction*>(payload);
        const int credit = state.credit;
        --state.credit;
        if (credit == 7) {
            state.engine.nosCollection.Release();
        } else if (credit == 6) {
            state.engine.inductionCollection.Release();
        } else if (credit == 5) {
            state.engine.transmissionCollection.Release();
        } else if (credit == 4) {
            state.engine.engineCollection.Release();
        } else if (credit == 3) {
            state.engine.unk_60Listener.Release();
        } else if (credit == 2) {
            state.engine.torqueListener.Release();
        } else if (credit == 1) {
            state.engine.shiftListener.Release();
        } else if (credit == 0) {
            ::nfs::attrib::Behavior::ReleaseBaseEntry(&state.engine);
        }
    }

    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<SplineDestruction*>(payload);
        if (state.credit >= 0) {
            // Lower credits retain their cleanup boundary when an earlier
            // release returns normally or throws during unwinding.
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};
}  // namespace

void EngineSpline::Destroy() {
    SplineDestruction destruction{*this};
    platform::RunWithRuntimeCleanup(&SplineDestruction::DestroyMembers,
                                   &SplineDestruction::ReleaseRemaining, &destruction);
}

void NFS_THISCALL EngineSpline::DestroyEntry(void* self) {
    static_cast<EngineSpline*>(self)->Destroy();
}

void* EngineSpline::DeleteIncoming(EngineSpline* engine,
                                  const volatile unsigned char* originalFlags) {
    DestroyEntry(engine);
    // Native6B0238 observes the original first formal after destruction.
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && engine != nullptr) {
        memory::FastMemFree(memory::kFastMem, engine, sizeof(EngineSpline), nullptr);
    }
    return engine;
}

__attribute__((naked, noipa)) void* NFS_THISCALL EngineSpline::DeleteEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&EngineSpline::DeleteIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a0fe0, nfs::car::EngineSpline::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006a0fe0, nfs::car::EngineSpline::DestroyEntry);
NFS_BIND_CODE(0x006b0230, nfs::car::EngineSpline::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b0230, nfs::car::EngineSpline::DeleteEntry);

NFS_BIND_CODE(0x006a1300, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineSpline, 0x08u>);
NFS_DIAGNOSTIC_CODE(0x006a1300, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineSpline, 0x08u>);
NFS_BIND_CODE(0x006a1310, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineSpline, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006a1310, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineSpline, 0x4cu>);
NFS_BIND_CODE(0x006a1320, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineSpline, 0x54u>);
NFS_DIAGNOSTIC_CODE(0x006a1320, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineSpline, 0x54u>);
NFS_BIND_CODE(0x006a1330, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineSpline, 0x60u>);
NFS_DIAGNOSTIC_CODE(0x006a1330, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineSpline, 0x60u>);
