#include "game/sim/interface_index_storage.h"
#include "game/sim/bound_interface_registry.h"
#include "game/race/status/race_publication.h"
#include "game/lua/bindings/race_participant_commands.h"
#include "game/sim/registered_interface.h"
#include "game/race/status/race_status.h"
#include "game/race/racers/racer_info.h"
#include "game/sim/interface_registry.h"
#include "game/ai/targets/target.h"
#include "game/world/roads/wroadnav.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib { int Game_GetRacerIndex(unsigned); }
namespace nfs::race {
void* NFS_THISCALL RecordAt_5dbed0(void*, unsigned);
void* NFS_THISCALL CopyTriple_5db5e0(void*, void*);
void NFS_THISCALL GRacerInfo_SetName(void*, unsigned);
}
namespace nfs::stl { void* FindPairByKey_5d51f0(const void*, const void*, unsigned); }

namespace nfs::lua {
namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class F> F* Method(void* object, unsigned offset) {
    return Field<F*>(Field<void*>(object, 0), offset);
}
race::RaceStatus* CurrentRace() {
    return Global<race::RaceStatus*>(::nfs::race::PublishedRaceStatus::Address());
}
void* FindInterface(void* object, unsigned key) {
    return static_cast<sim::InterfaceRegistry*>(Field<void*>(object, 4))->Find(key);
}
using Object = void* NFS_THISCALL(void*);
using AssignInfo = void NFS_THISCALL(void*, void*);
using IsPlayer = unsigned char NFS_THISCALL(void*);
using EliminatePlayer = void NFS_THISCALL(void*);
constexpr unsigned playerCountOffset = ::nfs::sim::kWorldPlayerCountOffset;
constexpr unsigned playerBaseOffset = ::nfs::sim::kWorldPlayerWordsOffset;
} // namespace

void RaceParticipantCommands::AddPlayer(void* object) {
    void* const player = Method<Object>(object, 4)(object);
    if (player == nullptr) return;
    void* const simulable = Method<Object>(player, 0x20)(player);
    if (simulable == nullptr) return;
    void* const info = CurrentRace()->AddPlayerRecord(player);
    void* const racerInterface = FindInterface(player, CodeAddress(0x004037e0u));
    if (racerInterface != nullptr)
        Method<AssignInfo>(racerInterface, 0x4c)(racerInterface, info);
    AssignRacerName(info, simulable);
}

void RaceParticipantCommands::AssignRacerName(void* info, void* simulable) {
    void* const named = FindInterface(simulable,
        sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::OnlinePlayer>());
    if (named == nullptr) return;
    const unsigned base = reinterpret_cast<unsigned>(Method<Object>(named, 8)(named));
    // Native adds 1156 even when the returned base word is zero.
    race::GRacerInfo_SetName(info, base + 0x1156u);
}

void* RaceParticipantCommands::FindSimulable(unsigned handle, RegistryReadOrder order) {
    unsigned first, count;
    if (order == RegistryReadOrder::BaseThenCount) {
        first = ::nfs::sim::ReadBoundInterfaceDataWord();
        count = ::nfs::sim::ReadBoundInterfaceCount();
    } else {
        count = ::nfs::sim::ReadBoundInterfaceCount();
        first = ::nfs::sim::ReadBoundInterfaceDataWord();
    }
    void* const pair = stl::FindPairByKey_5d51f0(reinterpret_cast<void*>(first),
        reinterpret_cast<void*>(first + count * 8u), handle);
    return pair == nullptr ? nullptr : Field<void*>(pair, 4);
}

void RaceParticipantCommands::KnockoutIncoming(volatile unsigned* original) {
    void* const who = reinterpret_cast<void*>(*original);
    if (who == nullptr) return;
    const unsigned index = static_cast<unsigned>(
        attrib::Game_GetRacerIndex(reinterpret_cast<unsigned>(who))) - 1u;
    auto* const info = static_cast<race::RacerInfo*>(race::RecordAt_5dbed0(CurrentRace(), index));
    info->StopTimers(0x1c);
    const unsigned handle = static_cast<volatile race::RacerInfo*>(info)->racerHandle;
    void* const simulable = handle == 0 ? nullptr :
        FindSimulable(handle, RegistryReadOrder::BaseThenCount);
    if (simulable != nullptr) {
        AnnounceKnockout(simulable, original);
        if (Method<IsPlayer>(simulable, 0x24)(simulable) == 0) {
            void* const driver = FindInterface(simulable, CodeAddress(0x004040e0u));
            if (driver != nullptr) Method<EliminatePlayer>(driver, 0x84)(driver);
        }
    }
    // Missing handle, pair or simulable still reports reason 3 with null.
    CurrentRace()->AdjustPostRaceRating(3, simulable);
}

__attribute__((noipa, optimize("no-optimize-sibling-calls")))
void RaceParticipantCommands::SetRacerGoal(int position, void* trigger) {
    if (trigger == nullptr) return;
    // A private frame holds both captured values across every callback.
    SetGoalHeld(static_cast<unsigned>(position) - 1u, trigger);
}

__attribute__((noipa))
void RaceParticipantCommands::SetGoalHeld(unsigned index, void* trigger) {
    auto* const info = static_cast<race::RacerInfo*>(race::RecordAt_5dbed0(CurrentRace(), index));
    const unsigned handle = static_cast<volatile race::RacerInfo*>(info)->racerHandle;
    if (handle == 0) return;
    void* const simulable = FindSimulable(handle, RegistryReadOrder::CountThenBase);
    if (simulable == nullptr) return;
    void* const ai = FindInterface(simulable, CodeAddress(0x00403700u));
    if (ai != nullptr) RouteGoal(ai, trigger);
    void* const owner = Method<Object>(simulable, 0x20)(simulable);
    void* player = nullptr;
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(playerCountOffset)) != 0)
        player = Field<void*>(Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(playerBaseOffset)), 0);
    // Null equals null on the empty-player path too, as in 6117D7.
    if (owner == player) CurrentRace()->SetNextCheckpointPosition(trigger);
}

void RaceParticipantCommands::RouteGoal(void* aiInterface, void* trigger) {
    auto* const target = static_cast<ai::AITarget*>(Method<Object>(aiInterface, 0x64)(aiInterface));
    unsigned position[3];
    race::CopyTriple_5db5e0(trigger, position);
    // These are raw words copied after the position callback, not FP values.
    const unsigned direction[3] = {
        Field<unsigned>(trigger, 0x68), Field<unsigned>(trigger, 0x6c), Field<unsigned>(trigger, 0x70)
    };
    target->AcquireMovingPoint(position, direction);
    auto* const navigator = static_cast<world::WRoadNav*>(Method<Object>(aiInterface, 0x48)(aiInterface));
    navigator->CancelPathFinding();
}
} // namespace nfs::lua
