#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/car/lifecycle/interface_deletion.h"
#include "game/attrib/behavior_component.h"
#include "game/car/powertrain/engineracer.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/object.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
struct RacerDestruction {
    EngineRacer& engine;
    volatile int credit = -1;

    void ReleaseListener(sim::RegisteredInterface& listener, int remaining) {
        listener.table = NFS_AT(sharedUnitAndBaseInterface, 0x4);
        void* const registry = listener.registry;
        // Native arms the lower credits after the table and registry accesses,
        // before invoking the removal callback.
        credit = remaining;
        stl::SortedRemoveValue8(registry, &listener);
    }

    static void DestroyMembers(void* payload) {
        auto& state = *static_cast<RacerDestruction*>(payload);
        EngineRacer& engine = state.engine;
        engine.primaryTable = NFS_AT(rdata_008AB6A0, 0xb8);
        engine.secondaryTable = NFS_AT(rdata_008AB6A0, 0xb0);
        engine.shiftListener.table = NFS_AT(rdata_008AB6A0, 0x80);
        engine.torqueListener.table = NFS_AT(rdata_008AB6A0, 0x40);
        engine.unk_5cTable = NFS_AT(rdata_008AB6A0, 0x3c);
        engine.unk_60Listener.table = NFS_AT(rdata_008AB6A0, 0x28);
        engine.unk_68Listener.table = NFS_AT(rdata_008AB6A0, 0x20);
        engine.unk_70Listener.table = NFS_AT(rdata_008AB6A0, 0x18);
        engine.wobbleListener.table = NFS_AT(rdata_008AB6A0);

        state.credit = 10;
        engine.inductionCollection.Release();
        state.credit = 9;
        engine.transmissionCollection.Release();
        state.credit = 8;
        engine.engineCollection.Release();
        state.credit = 7;
        engine.nosCollection.Release();
        state.credit = 6;
        engine.tireCollection.Release();
        state.ReleaseListener(engine.wobbleListener, 5);
        state.ReleaseListener(engine.unk_70Listener, 4);
        state.ReleaseListener(engine.unk_68Listener, 3);
        state.ReleaseListener(engine.unk_60Listener, 2);
        state.ReleaseListener(engine.torqueListener, 1);
        state.ReleaseListener(engine.shiftListener, 0);

        state.credit = -1;
        engine.primaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorPrimaryTableOffset);
        engine.secondaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorSecondaryTableOffset);
        reinterpret_cast<sim::SimObject*>(&engine)->Destroy();
    }

    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<RacerDestruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        switch (credit) {
        case 10: state.engine.transmissionCollection.Release(); break;
        case 9: state.engine.engineCollection.Release(); break;
        case 8: state.engine.nosCollection.Release(); break;
        case 7: state.engine.tireCollection.Release(); break;
        case 6: state.engine.wobbleListener.Release(); break;
        case 5: state.engine.unk_70Listener.Release(); break;
        case 4: state.engine.unk_68Listener.Release(); break;
        case 3: state.engine.unk_60Listener.Release(); break;
        case 2: state.engine.torqueListener.Release(); break;
        case 1: state.engine.shiftListener.Release(); break;
        case 0: ::nfs::attrib::Behavior::ReleaseBaseEntry(&state.engine); break;
        default: break;
        }
    }

    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<RacerDestruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};
}  // namespace

void EngineRacer::Destroy() {
    RacerDestruction destruction{*this};
    platform::RunWithRuntimeCleanup(&RacerDestruction::DestroyMembers,
                                   &RacerDestruction::ReleaseRemaining, &destruction);
}

void NFS_THISCALL EngineRacer::DestroyEntry(void* self) {
    static_cast<EngineRacer*>(self)->Destroy();
}

void* EngineRacer::DeleteIncoming(EngineRacer* engine,
                                 const volatile unsigned char* originalFlags) {
    DestroyEntry(engine);
    // Native6AF468 reads the original first formal after destruction.
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && engine != nullptr) {
        memory::FastMemFree(memory::kFastMem, engine, sizeof(EngineRacer), nullptr);
    }
    return engine;
}

__attribute__((naked, noipa)) void* NFS_THISCALL EngineRacer::DeleteEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&EngineRacer::DeleteIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a0180, nfs::car::EngineRacer::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006a0180, nfs::car::EngineRacer::DestroyEntry);
NFS_BIND_CODE(0x006af460, nfs::car::EngineRacer::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006af460, nfs::car::EngineRacer::DeleteEntry);

NFS_BIND_CODE(0x006a05f0, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineRacer, 0x08u>);
NFS_DIAGNOSTIC_CODE(0x006a05f0, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineRacer, 0x08u>);
NFS_BIND_CODE(0x006a0600, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineRacer, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006a0600, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineRacer, 0x4cu>);
NFS_BIND_CODE(0x006a0610, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineRacer, 0x54u>);
NFS_DIAGNOSTIC_CODE(0x006a0610, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineRacer, 0x54u>);
NFS_BIND_CODE(0x006a0620, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineRacer, 0x60u>);
NFS_DIAGNOSTIC_CODE(0x006a0620, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineRacer, 0x60u>);
NFS_BIND_CODE(0x006a0630, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineRacer, 0x68u>);
NFS_DIAGNOSTIC_CODE(0x006a0630, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineRacer, 0x68u>);
NFS_BIND_CODE(0x006a0640, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineRacer, 0x70u>);
NFS_DIAGNOSTIC_CODE(0x006a0640, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineRacer, 0x70u>);
NFS_BIND_CODE(0x006a0650, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineRacer, 0x78u>);
NFS_DIAGNOSTIC_CODE(0x006a0650, nfs::car::DeleteFromBorrowedInterface<nfs::car::EngineRacer, 0x78u>);
