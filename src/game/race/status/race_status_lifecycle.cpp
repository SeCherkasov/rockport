#include "game/render/geometry/render_pools.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/ai/actions/registered_activity_tables.h"
#include "game/race/status/race_publication.h"
#include "game/array/element_lifetime.h"
#include "game/race/status/race_status.h"
#include "game/race/database/race_database.h"
#include "game/sim/clock.h"
#include "game/render/particles/emittergroup.h"
#include "game/world/render/world_model.h"
#include "game/memory/pools/objpool.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/race/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"
#include "game/lua/original_data/objects.h"

namespace nfs::race {
constinit detail::RacePublication detail::publishedRace{};
}
namespace nfs::math { void NFS_THISCALL PublishClampedStickAxis(void*); }
namespace nfs::render { void NFS_THISCALL Destroy_5094c0(void*); }

namespace nfs::race {
namespace {
struct __attribute__((may_alias)) ProfileMode {
    unsigned char unk_00[0xb0];
    unsigned char value;
};
struct __attribute__((may_alias)) ProfileModeOwner {
    unsigned char unk_00[0x10];
    ProfileMode* volatile mode;
};
static_assert(offsetof(ProfileMode, value) == 0xb0);
static_assert(offsetof(ProfileModeOwner, mode) == 0x10);
unsigned ProfileRaceMode() {
    auto* const owner = *reinterpret_cast<ProfileModeOwner* const volatile*>(
        NFS_AT(bss_0091CF90));
    auto* const mode = owner->mode;
    return static_cast<volatile ProfileMode*>(mode)->value;
}
RaceDatabase* CurrentDatabase() {
    return *reinterpret_cast<RaceDatabase* const volatile*>(::nfs::race::PublishedRaceDatabase::Address());
}
memory::ObjPool* ModelPool() {
    return *reinterpret_cast<memory::ObjPool* const volatile*>(NFS_AT(worldModelPool));
}
memory::ObjPool* EmitterPool() {
    return *reinterpret_cast<memory::ObjPool* const volatile*>(::nfs::render::kEmitterGroupPool.Address());
}
}

struct RaceStatus::Lifetime {
    RaceStatus* owner;
    bool constructing;
    volatile int credit = -1;
};

void RaceStatus::InitializeCatchUpDefaults() {
    auto& state = static_cast<volatile RaceStatus*>(this)->catchUp;
    state.integralGain = 0.00005f;
    state.derivativeGain = 0.001f;
    state.factor.count = 2;
    state.factor.samples[1] = 0.2f;
    state.factor.samples[0] = 0.2f;
    state.divisor.count = 2;
    state.divisor.samples[1] = 1000.0f;
    state.divisor.samples[0] = 1000.0f;
}

void RaceStatus::InitializeRaceState(Lifetime& lifetime) {
    auto& fields = *static_cast<volatile RaceStatus*>(this);
    fields.masterTimer.accumulated = 0;
    fields.masterTimer.startedAt = sim::SimulationClock::ElapsedSeconds();
    fields.checkpointWords.first = nullptr;
    fields.checkpointWords.last = nullptr;
    fields.checkpointWords.end = nullptr;
    const unsigned kind = ProfileRaceMode();
    fields.nextCheckpoint = nullptr;
    fields.checkpointModel = nullptr;
    fields.checkpointEmitters = nullptr;
    fields.loadingFlag = 0;
    fields.activelyRacing = 0;
    fields.parameters = nullptr;
    fields.racerCount = 0;
    fields.field_4504 = 0;
    fields.mode = 2;
    RaceDatabase* const database = CurrentDatabase();
    // The vector credit becomes live immediately before the bin lookup.
    lifetime.credit = 3;
    fields.binBarriers = database->FindBin(kind);
    fields.unk_1998 = 0;
    fields.activeRaceTriggers = 0;
    fields.lengths.total = 0;
    fields.lengths.excludingLast = 0;
    fields.lengths.excludingFirst = 0;
    fields.field_4548 = 0;
    fields.field_4549 = 0;
    fields.unk_454c = 0;
    fields.unk_4550 = 0;
    fields.loadingNotificationArmed = 0;
    fields.hasBeenWon = 0;
    fields.racePhase = 1;
    fields.unk_19a5 = 0;
    fields.unk_199c = 0;
    fields.transitionPending = 0;
    ResetRaceProgress();
    math::PublishClampedStickAxis(this);
    InitializeCatchUpDefaults();
    // The database is deliberately reloaded after both callbacks.
    auto* const fresh = static_cast<volatile RaceDatabase*>(CurrentDatabase());
    if (fresh->currentRace == nullptr) {
        EnterBin(kind);
        LeaveRace();
    }
}

void RaceStatus::ConstructLifetime(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    RaceStatus* const owner = lifetime.owner;
    sim::InterfaceRegistry::Initialize(&owner->interfaces, 1);
    void* const registry = owner != nullptr ? &owner->interfaces : nullptr;
    lifetime.credit = 0;
    sim::VehicleCacheInterface::Initialize(&owner->vehicleMembership, registry);
    lifetime.credit = 1;
    owner->vehicleMembership.table = NFS_AT(rdata_008A3A60);
    // The accepted iterator owns partial-array cleanup and ignores ctor EAX.
    ::nfs::array::ConstructElements(owner->racers, sizeof(RacerInfo), 16,
        reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(&RacerInfo::ConstructElement),
        &RacerInfo::DestroyElement);
    lifetime.credit = 2;
    owner->InitializeRaceState(lifetime);
    lifetime.credit = -1;
}

void RaceStatus::ReleaseCheckpointEffects() {
    auto& fields = *static_cast<volatile RaceStatus*>(this);
    auto* const model = static_cast<world::WorldModel*>(fields.checkpointModel);
    if (model != nullptr) {
        model->Destroy();
        memory::ObjPool::ReleaseObjectTo(ModelPool(), model);
        fields.checkpointModel = nullptr;
    }
    auto* const group = static_cast<render::EmitterGroup*>(fields.checkpointEmitters);
    if (group != nullptr) {
        group->ClearCompletionCallback();
        // Completion removal may replace the owned emitter group.
        auto* const fresh = static_cast<render::EmitterGroup*>(fields.checkpointEmitters);
        if (fresh != nullptr) {
            render::Destroy_5094c0(fresh);
            memory::ObjPool::ReleaseObjectTo(EmitterPool(), fresh);
        }
        fields.checkpointEmitters = nullptr;
    }
}
void RaceStatus::ReleaseCheckpointWords() {
    checkpointWords.Release(2, nullptr);
}
void RaceStatus::ReleaseRacerArray() {
    ::nfs::array::DestroyElements(racers, sizeof(RacerInfo), 16, &RacerInfo::DestroyElement);
}

void RaceStatus::DestroyLifetime(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    RaceStatus* const owner = lifetime.owner;
    owner->vehicleMembership.table = NFS_AT(rdata_008A3A60);
    lifetime.credit = 3;
    owner->ReleaseCheckpointEffects();
    lifetime.credit = 2;
    owner->ReleaseCheckpointWords();
    lifetime.credit = 1;
    owner->ReleaseRacerArray();
    lifetime.credit = 0;
    owner->vehicleMembership.table = NFS_AT(registeredAiInterfaceTables, offsetof(::nfs::copy::RegisteredAiInterfaceTables, vehicleCache));
    sim::VehicleCacheInterface::ReleaseMembership(&owner->interfaces);
    void* const registry = owner->vehicleMembership.registry;
    owner->vehicleMembership.table = NFS_AT(sharedUnitAndBaseInterface, 4);
    static_cast<sim::InterfaceRegistry*>(registry)->Remove(owner);
    lifetime.credit = -1;
    owner->interfaces.Release();
}
void RaceStatus::ReleaseLifetimeCredit(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    RaceStatus* const owner = lifetime.owner;
    if (lifetime.credit == 3) {
        lifetime.credit = 2;
        owner->ReleaseCheckpointWords();
    } else if (lifetime.credit == 2) {
        lifetime.credit = 1;
        owner->ReleaseRacerArray();
    } else if (lifetime.credit == 1) {
        lifetime.credit = 0;
        owner->vehicleMembership.Release();
    } else if (lifetime.credit == 0) {
        lifetime.credit = -1;
        // The destructor EH path retains the original nullable inner token.
        auto* const registry = lifetime.constructing || owner != nullptr
            ? &owner->interfaces : nullptr;
        registry->Release();
    }
}
void RaceStatus::ReleaseRemainingLifetime(void* payload) {
    if (static_cast<Lifetime*>(payload)->credit >= 0)
        platform::RunWithRuntimeCleanup(
            ReleaseLifetimeCredit, ReleaseRemainingLifetime, payload);
}
RaceStatus* RaceStatus::Initialize() {
    Lifetime lifetime{this, true};
    platform::RunWithRuntimeCleanup(ConstructLifetime, ReleaseRemainingLifetime, &lifetime);
    return this;
}
void RaceStatus::Destroy() {
    Lifetime lifetime{this, false};
    platform::RunWithRuntimeCleanup(DestroyLifetime, ReleaseRemainingLifetime, &lifetime);
}
RaceStatus* RaceStatus::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}

struct RaceStatus::Allocation {
    RaceStatus* raw = nullptr;
    RaceStatus* result = nullptr;
    volatile bool armed = false;
};
void RaceStatus::AllocateLifetime(void* payload) {
    auto& allocation = *static_cast<Allocation*>(payload);
    allocation.raw = static_cast<RaceStatus*>(memory::runtime::Allocate(sizeof(RaceStatus)));
    allocation.armed = true;
    if (allocation.raw != nullptr) allocation.result = allocation.raw->Initialize();
    *reinterpret_cast<RaceStatus* volatile*>(::nfs::race::PublishedRaceStatus::Address()) = allocation.result;
    allocation.armed = false;
}
void RaceStatus::ReleaseAllocation(void* payload) {
    auto& allocation = *static_cast<Allocation*>(payload);
    if (allocation.armed) {
        allocation.armed = false;
        ::nfs::memory::runtime::Release(allocation.raw);
    }
}
RaceStatus* RaceStatus::Create() {
    Allocation allocation;
    platform::RunWithRuntimeCleanup(AllocateLifetime, ReleaseAllocation, &allocation);
    return allocation.result;
}
} // namespace nfs::race

namespace nfs::race {
void NFS_THISCALL RaceStatus::SetHasBeenWon(RaceStatus*, unsigned) {
    asm volatile("movb 4(%%esp), %%al\n\tmovb %%al, %c0(%%ecx)\n\tret $4"
                 :: "i"(offsetof(RaceStatus, hasBeenWon)) : "eax", "memory");
}
const char* RaceStatus::NativeTypeName() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_008A3A70));
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005eea50, nfs::race::RaceStatus::NativeTypeName);
NFS_BIND_CODE(0x00604080, nfs::race::RaceStatus::SetHasBeenWon);
NFS_DIAGNOSTIC_CODE(0x00604080, nfs::race::RaceStatus::SetHasBeenWon);
NFS_DIAGNOSTIC_CODE(0x005eea50, nfs::race::RaceStatus::NativeTypeName);
