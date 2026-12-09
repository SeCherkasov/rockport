#include "game/car/powertrain/enginedragster.h"
#include "game/car/powertrain/engineracer.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstdint>

namespace nfs::stl {
void* NFS_THISCALL SortedInsert8(void*, unsigned, const void*);
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}
namespace nfs::car {
namespace {
struct __attribute__((may_alias)) LifecycleWord { volatile unsigned bits; };
void Clear(volatile float& value) {
    reinterpret_cast<volatile LifecycleWord*>(&value)->bits = 0u;
}
void Register(sim::RegisteredInterface& listener, void* registry,
              unsigned key, unsigned completedTable) {
    listener.table = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    listener.registry = registry;
    Named<void* NFS_THISCALL(void*, unsigned, const void*)>(
        &stl::SortedInsert8)(registry, key, &listener);
    listener.table = completedTable;
}
}  // namespace

struct DragsterConstruction {
    EngineDragster& engine;
    DragsterConstructionOwner* const owner;
    int credit = -1;

    static void Construct(void* payload) {
        auto& state = *static_cast<DragsterConstruction*>(payload);
        EngineDragster& engine = state.engine;
        EngineRacer::ConstructEntry(&engine, static_cast<unsigned>(
            reinterpret_cast<std::uintptr_t>(state.owner)));
        void* const firstRegistry = state.owner->Registry();
        state.credit = 0;
        Register(engine.boostListener, firstRegistry, CodeAddress(0x0068a9e0u),
                 NFS_AT(rdata_008AAE98, 0xd8));
        // Native6B3B8E reads owner+4 before credit1 and second registration.
        void* const secondRegistry = state.owner->Registry();
        state.credit = 1;
        Register(engine.torqueListener, secondRegistry, CodeAddress(0x0068a830u),
                 NFS_AT(rdata_008AAE98, 0x74));
        // This receiver is held before any derived table publication.
        DragsterHeatDriver* const heldLink = engine.heatDriver;
        engine.PublishDerivedTables();
        engine.InitializeDragsterState();
        void* const registry = heldLink->registry;
        state.credit = 2;
        engine.heatStatusEntry = Named<void* NFS_THISCALL(void*, unsigned)>(
            &stl::SortedFindValue8)(registry, CodeAddress(0x00404040u));
        state.credit = -1;
    }
    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<DragsterConstruction*>(payload);
        const int credit = state.credit;
        --state.credit;
        if (credit == 2) {
            state.engine.torqueListener.Release();
        } else if (credit == 1) {
            state.engine.boostListener.Release();
        } else if (credit == 0) {
            EngineRacer::DestroyEntry(&state.engine);
        }
    }
    static void Release(void* payload) {
        auto& state = *static_cast<DragsterConstruction*>(payload);
        if (state.credit >= 0) {
            // Lower the native credit before each call. A cleanup exception
            // still crosses a boundary armed for the remaining lower credits.
            platform::RunWithRuntimeCleanup(&ReleaseOne, &Release, &state);
        }
    }
};

EngineDragster* EngineDragster::Construct(DragsterConstructionOwner* owner) {
    DragsterConstruction construction{*this, owner};
    platform::RunWithRuntimeCleanup(&DragsterConstruction::Construct,
                                   &DragsterConstruction::Release, &construction);
    return this;
}

void EngineDragster::PublishDerivedTables() {
    boostStatusTable = reinterpret_cast<DragsterBoostStatusTable*>(NFS_AT(rdata_008ABF34, 0xcc));
    secondaryTable = NFS_AT(rdata_008ABF34, 0xc4);
    gearbox.table = reinterpret_cast<EngineGearboxTable*>(NFS_AT(rdata_008ABF34, 0x94));
    rpmTrack.table = reinterpret_cast<DragsterRpmTrackTable*>(NFS_AT(rdata_008ABF34, 0x54));
    unk_5cTable = NFS_AT(rdata_008ABF34, 0x50);
    unk_60Interface.table = NFS_AT(rdata_008ABF34, 0x3c);
    unk_68Interface.table = NFS_AT(rdata_008ABF34, 0x34);
    unk_70Interface.table = NFS_AT(rdata_008ABF34, 0x2c);
    heatGate.table = reinterpret_cast<DragsterHeatGateTable*>(NFS_AT(rdata_008ABF34, 0x14));
    boostListener.table = NFS_AT(rdata_008ABF34, 0x8);
    torqueListener.table = NFS_AT(rdata_008ABF34);
}

void EngineDragster::InitializeDragsterState() {
    shiftStrength.bits = 0u;
    Clear(bonusDuration);
    Clear(bonusStrength);
    Clear(normalizedRpm);
    Clear(torquePenalty);
    heatStatusEntry = nullptr;
}

void* NFS_THISCALL EngineDragster::ConstructEntry(void* self, unsigned owner) {
    return static_cast<EngineDragster*>(self)->Construct(
        reinterpret_cast<DragsterConstructionOwner*>(static_cast<std::uintptr_t>(owner)));
}
}  // namespace nfs::car
NFS_BIND_CODE(0x006b3b30, nfs::car::EngineDragster::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b3b30, nfs::car::EngineDragster::ConstructEntry);
