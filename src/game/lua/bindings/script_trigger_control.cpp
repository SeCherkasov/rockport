#include "game/sim/interface_index_storage.h"
#include "game/math/vectors/vector_constants.h"
#include "game/race/status/race_publication.h"
#include "game/lua/bindings/script_trigger_control.h"
#include "game/race/objects/gameplay_object.h"
#include "game/race/placements/gameplay_trigger.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::stl { void NFS_THISCALL VectorFree_5ed640(void*); }
namespace nfs::race {
void* NFS_THISCALL FindRecordByPairValue_5e8b20(void*, const void*);
void NFS_THISCALL StoreTwoTriples_5dc750(void*, const void*, const void*);
}

namespace nfs::lua {
namespace {
using RawWord = unsigned __attribute__((may_alias));
struct Player;
using SimableQuery = void* NFS_THISCALL(Player*);
struct PlayerTable {
    unsigned unk00;
    SimableQuery* volatile simable;
};
struct __attribute__((may_alias)) Player { PlayerTable* volatile table; };
struct __attribute__((may_alias)) PlayerWorld {
    unsigned unk00[13];
    Player* volatile* volatile players;
    unsigned unk38;
    volatile unsigned playerCount;
};
static_assert(offsetof(PlayerTable, simable) == 4);
static_assert(offsetof(PlayerWorld, players) == 0x34);
static_assert(offsetof(PlayerWorld, playerCount) == 0x3c);

PlayerWorld& Players() {
    return *reinterpret_cast<PlayerWorld*>(::nfs::sim::RegisteredInterfaceIndices::Address());
}
} // namespace

struct ScriptTriggerControl::StartPose {
    unsigned position[3];
    unsigned direction[3];
};

void ScriptTriggerControl::Reset(void* trigger) {
    if (trigger != nullptr) stl::VectorFree_5ed640(trigger);
}

void ScriptTriggerControl::ShowIcon(void* trigger) {
    if (trigger != nullptr) static_cast<race::GameplayTrigger*>(trigger)->ShowIcon();
}

void ScriptTriggerControl::HideIcon(void* trigger) {
    if (trigger != nullptr) static_cast<race::GameplayTrigger*>(trigger)->HideIcon();
}

void ScriptTriggerControl::ReadStartPose(void* trigger, StartPose& pose) {
    // Preserve raw default words; neither vector is passed by floating value.
    const unsigned x = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    const unsigned y = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    const unsigned z = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    pose.position[0] = x;
    pose.direction[0] = x;
    pose.position[1] = y;
    pose.direction[1] = y;
    pose.position[2] = z;
    pose.direction[2] = z;
    auto* object = static_cast<race::GameplayObject*>(trigger);
    // Keep the original trigger across both callbacks, independent of its incoming cell.
    __asm__ volatile("" : "+r"(object) : : "memory");
    object->ReadPosition(pose.position);
    object->ReadDirection(pose.direction);
}

void* ScriptTriggerControl::FindPlayerRacer() {
    PlayerWorld& world = Players();
    Player* const player = world.playerCount != 0
        ? *world.players : ::nfs::Opaque<Player*>(nullptr);
    // The native zero-player path still queries through null; it has no fallback.
    void* const simable = player->table->simable(player);
    void* const status = *reinterpret_cast<void* volatile*>(::nfs::race::PublishedRaceStatus::Address());
    return race::FindRecordByPairValue_5e8b20(status, simable);
}

void ScriptTriggerControl::SetPlayerStartPosition(void* trigger) {
    if (trigger == nullptr) return;
    StartPose pose;
    ReadStartPose(trigger, pose);
    void* const racer = FindPlayerRacer();
    if (racer != nullptr)
        race::StoreTwoTriples_5dc750(racer, pose.position, pose.direction);
}
} // namespace nfs::lua
