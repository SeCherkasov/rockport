#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/car/lifecycle/interface_deletion.h"
#include "game/attrib/behavior_component.h"
#include "game/car/powertrain/enginetraffic.h"
#include "game/sim/object.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
struct TrafficDestruction {
    EngineTraffic& engine;
    int credit = -1;

    static void DestroyMembers(void* payload) {
        auto& state = *static_cast<TrafficDestruction*>(payload);
        EngineTraffic& engine = state.engine;
        engine.primaryTable = NFS_AT(rdata_008AB8F8, 0x78);
        engine.secondaryTable = NFS_AT(rdata_008AB8F8, 0x70);
        engine.shiftListener.table = NFS_AT(rdata_008AB8F8, 0x40);
        engine.torqueListener.table = NFS_AT(rdata_008AB8F8);
        engine.unk_5cTable = NFS_AT(rdata_008AB8EC, 0x4);

        // Each native credit names the remaining members, excluding the
        // member whose release is about to run.
        state.credit = 4;
        engine.inductionCollection.Release();
        state.credit = 3;
        engine.transmissionCollection.Release();
        state.credit = 2;
        engine.engineCollection.Release();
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
        auto& state = *static_cast<TrafficDestruction*>(payload);
        const int credit = state.credit;
        --state.credit;
        if (credit == 4) {
            state.engine.transmissionCollection.Release();
        } else if (credit == 3) {
            state.engine.engineCollection.Release();
        } else if (credit == 2) {
            state.engine.torqueListener.Release();
        } else if (credit == 1) {
            state.engine.shiftListener.Release();
        } else if (credit == 0) {
            ::nfs::attrib::Behavior::ReleaseBaseEntry(&state.engine);
        }
    }
    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<TrafficDestruction*>(payload);
        if (state.credit >= 0) {
            // A throw from one cleanup still crosses the boundary for the
            // lower credits. Successful normal destruction disarms them.
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};
}  // namespace

void EngineTraffic::Destroy() {
    TrafficDestruction destruction{*this};
    platform::RunWithRuntimeCleanup(&TrafficDestruction::DestroyMembers,
                                   &TrafficDestruction::ReleaseRemaining, &destruction);
}
void NFS_THISCALL EngineTraffic::DestroyEntry(void* self) {
    static_cast<EngineTraffic*>(self)->Destroy();
}

void* EngineTraffic::DeleteIncoming(EngineTraffic* engine,
                                   const volatile unsigned char* originalFlags) {
    DestroyEntry(engine);
    // Native6B02A8 reads the actual incoming byte after member destruction.
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && engine != nullptr) {
        memory::FastMemFree(memory::kFastMem, engine, sizeof(EngineTraffic), nullptr);
    }
    return engine;
}
__attribute__((naked, noipa)) void* NFS_THISCALL EngineTraffic::DeleteEntry(void*, unsigned) {
    // Lend the original first formal rather than forwarding a flags copy.
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&EngineTraffic::DeleteIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a2a90, nfs::car::EngineTraffic::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006a2a90, nfs::car::EngineTraffic::DestroyEntry);

NFS_BIND_CODE(0x006b02a0, nfs::car::EngineTraffic::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b02a0, nfs::car::EngineTraffic::DeleteEntry);

NFS_BIND_CODE(0x006a2d00, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineTraffic, 0x08u>);
NFS_DIAGNOSTIC_CODE(0x006a2d00, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineTraffic, 0x08u>);
NFS_BIND_CODE(0x006a2d10, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineTraffic, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006a2d10, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineTraffic, 0x4cu>);
NFS_BIND_CODE(0x006a2d20, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineTraffic, 0x54u>);
NFS_DIAGNOSTIC_CODE(0x006a2d20, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineTraffic, 0x54u>);
