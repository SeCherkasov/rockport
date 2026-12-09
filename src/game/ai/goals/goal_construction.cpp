#include "game/ai/goals/goal.h"
#include "game/ai/vehicles/dispatch_tables.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
template<unsigned Size> void* NewRingHead();
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}
namespace nfs::ai {
namespace {
struct __attribute__((may_alias)) GoalOwner { unsigned volatile table; void* volatile interfaces; };
struct Construction { Goal* goal; const unsigned* ownerCell; GoalProfile profile; volatile int stage; };
unsigned ProfileTable(GoalProfile profile) {
    switch (profile) {
    case GoalProfile::Idle: return NFS_AT(rdata_00892BD0);
    case GoalProfile::Traffic: return NFS_AT(rdata_00892BF0);
    case GoalProfile::TrafficDamage: return NFS_AT(trafficDamageGoalTable);
    case GoalProfile::ConditionalTraffic: return NFS_AT(rdata_0089293C, 0x1f4);
    case GoalProfile::Recovery: return NFS_AT(rdata_00892C64);
    case GoalProfile::Pursuit: return NFS_AT(pursuitGoalTable);
    case GoalProfile::PursuitVariant2: return NFS_AT(pursuitVariantGoalTables);
    case GoalProfile::PursuitVariant3: return NFS_AT(pursuitVariantGoalTables, 0x10);
    case GoalProfile::OffsetRace: return NFS_AT(rdata_00892CD8);
    case GoalProfile::Stop: return NFS_AT(rdata_0089293C, 0x204);
    case GoalProfile::Race: return NFS_AT(raceGoalAndVehicleQueryTables);
    case GoalProfile::HelicopterPursuit: return NFS_AT(raceGoalAndVehicleQueryTables, 0x10);
    case GoalProfile::HelicopterExit: return NFS_AT(raceGoalAndVehicleQueryTables, 0x20);
    case GoalProfile::RaceRecovery: return NFS_AT(raceGoalAndVehicleQueryTables, 0x30);
    }
    __builtin_unreachable();
}
void ReleaseGoal(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.stage >= 0) { state.stage = -1; state.goal->Destroy(); }
}
void ConstructGoal(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    Goal* const goal = state.goal;
    goal->vtable = NFS_AT(rdata_0089293C, 0x1e4);
    auto* const head = static_cast<GoalActionNode*>(stl::NewRingHead<12>());
    unsigned carried;
    if (state.profile == GoalProfile::Idle) {
        carried = *static_cast<const volatile unsigned*>(state.ownerCell);
        goal->actions.head = head;
    } else {
        goal->actions.head = head;
        carried = *static_cast<const volatile unsigned*>(state.ownerCell);
    }
    goal->actions.size = 0;
    goal->owner = reinterpret_cast<void*>(carried);
    goal->installed = nullptr;
    void* registry;
    if (state.profile == GoalProfile::OffsetRace) {
        goal->vtable = ProfileTable(state.profile);
        registry = reinterpret_cast<GoalOwner*>(carried)->interfaces;
        state.stage = 0;
    } else {
        state.stage = 0;
        goal->vtable = ProfileTable(state.profile);
    }
    const auto add = [goal](unsigned name) { goal->AddAction(reinterpret_cast<const char*>(name)); };
    switch (state.profile) {
    case GoalProfile::Idle: add(NFS_AT(rdata_00892BE0)); break;
    case GoalProfile::Traffic: add(NFS_AT(trafficActionName)); break;
    case GoalProfile::TrafficDamage:
        add(NFS_AT(trafficActionName)); add(NFS_AT(tooDamagedActionName)); break;
    case GoalProfile::ConditionalTraffic: {
        reinterpret_cast<ConditionalTrafficGoal*>(goal)->unknown18 = 0;
        add(NFS_AT(rdata_00892C4C)); add(dispatch::kRaceActionFactoryName.Address());
        void* const currentOwner = goal->owner;
        using Ask = bool NFS_THISCALL(void*);
        auto* const table = *reinterpret_cast<unsigned* const volatile*>(currentOwner);
        if (!reinterpret_cast<Ask*>(table[9])(currentOwner)) add(NFS_AT(trafficActionName));
        add(NFS_AT(tooDamagedActionName)); add(NFS_AT(getUnstuckActionName)); add(NFS_AT(rdata_00892C24));
        break;
    }
    case GoalProfile::Recovery:
        add(NFS_AT(rdata_00892C74)); add(NFS_AT(tooDamagedActionName));
        add(NFS_AT(getUnstuckActionName)); add(NFS_AT(rdata_00892C24)); break;
    case GoalProfile::Pursuit:
    case GoalProfile::PursuitVariant2:
    case GoalProfile::PursuitVariant3:
        add(NFS_AT(rdata_00892C98)); add(NFS_AT(rdata_00892C4C)); add(dispatch::kRaceActionFactoryName.Address());
        add(NFS_AT(tooDamagedActionName)); add(NFS_AT(getUnstuckActionName)); add(NFS_AT(rdata_00892C24)); break;
    case GoalProfile::OffsetRace: {
        void* const found = Named<void* NFS_THISCALL(void*, unsigned)>(&stl::SortedFindValue8)(registry, CodeAddress(0x004038e0u));
        if (found != nullptr) {
            unsigned volatile scratch[3]; unsigned volatile vector[3];
            scratch[0] = 0; vector[0] = scratch[0];
            scratch[2] = 0xc0400000u; vector[2] = scratch[2];
            scratch[1] = 0; vector[1] = scratch[1];
            using SetOffset = void NFS_THISCALL(void*, const unsigned*);
            auto* const table = *reinterpret_cast<unsigned* const volatile*>(found);
            reinterpret_cast<SetOffset*>(table[20])(found, const_cast<const unsigned*>(vector));
        }
        add(NFS_AT(rdata_00892CC4)); add(dispatch::kRaceActionFactoryName.Address()); add(NFS_AT(tooDamagedActionName));
        add(NFS_AT(getUnstuckActionName)); add(NFS_AT(rdata_00892C24)); break;
    }
    case GoalProfile::Stop: add(NFS_AT(rdata_00892CE8)); break;
    case GoalProfile::Race:
        add(dispatch::kRaceActionFactoryName.Address()); add(NFS_AT(tooDamagedActionName));
        add(NFS_AT(getUnstuckActionName)); add(NFS_AT(rdata_00892C24)); break;
    case GoalProfile::HelicopterPursuit:
        add(NFS_AT(helicopterPursuitActionConstants, offsetof(::nfs::copy::HelicopterPursuitActionConstantsData, factoryName))); add(NFS_AT(tooDamagedActionName)); break;
    case GoalProfile::HelicopterExit:
        add(NFS_AT(helicopterExitActionName)); add(NFS_AT(tooDamagedActionName)); break;
    case GoalProfile::RaceRecovery:
        add(dispatch::kRaceActionFactoryName.Address()); add(NFS_AT(getUnstuckActionName)); break;
    }
    if (state.profile != GoalProfile::Idle) goal->ChooseAction(0);
    state.stage = -1;
}
}  // namespace
Goal* Goal::Initialize(void* storage, void* owner, GoalProfile profile) {
    const unsigned cell = reinterpret_cast<unsigned>(owner);
    return static_cast<Goal*>(storage)->InitializeArgument(cell, profile);
}
Goal* Goal::InitializeArgument(const unsigned& owner, GoalProfile profile) {
    Construction state{this, &owner, profile, -1};
    platform::RunWithRuntimeCleanup(ConstructGoal, ReleaseGoal, &state);
    return this;
}
void Goal::DestroyAs(GoalProfile profile) { vtable = ProfileTable(profile); Destroy(); }
}  // namespace nfs::ai
