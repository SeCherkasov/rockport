#include "game/world/roads/road_barrier_resolution.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/collision/collision_world_publication.h"
#include "game/attrib/vaults/gameplay_vault.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/world/scenery/scenery_group_registry.h"
#include "game/race/status/race_status.h"
#include "game/race/parameters/race_parameters.h"
#include "game/world/collision/collision_world_state.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
} // namespace

unsigned RaceStatus::RefreshBarrierCount() {
    // Keep this record across the first loader callback; refresh it next turn.
    auto* const record = static_cast<RaceParameters*>(parameters);
    attrib::GameplayVault* const first = record->firstPending;
    if (first != nullptr && first->image == nullptr) {
        ::nfs::attrib::GameplayManager::Current()->LoadVault(
            first);
    }
    attrib::GameplayVault* const second = record->secondPending;
    if (second != nullptr && second->image == nullptr) {
        ::nfs::attrib::GameplayManager::Current()->LoadVault(
            second);
    }
    return RaceParameters::CountBarrierAttributes(record->attributes);
}

void RaceStatus::PublishRaceBarrier(unsigned index, unsigned frame) {
    // Name and prefix each use the current parameters; keep the name reply.
    const char* const name = static_cast<const char*>(reinterpret_cast<const ::nfs::race::RaceParameters*>(parameters)->BarrierName(static_cast<int>(index)));
    const unsigned char flag = static_cast<unsigned char>(reinterpret_cast<const ::nfs::race::RaceParameters*>(parameters)->BarrierHasPrefix(static_cast<int>(index)));
    ::nfs::world::SceneryGroupRegistry::EnableNamed(name, frame | flag);
}

void RaceStatus::FinishRaceBarrierPublication() {
    ::nfs::world::CollisionWorldState::Reset(::nfs::world::CollisionWorld().root);
    ::nfs::world::RoadBarrierResolution::Resolve(reinterpret_cast<void*>(::nfs::world::PublishedRoadNetwork().bookkeeping));
}

// 0x005FE330: native thiscall0; the initial null case skips both final calls.
void NFS_THISCALL RaceStatus::ApplyRaceBarriers(RaceStatus* status) {
    if (status->parameters == nullptr) return;
    // Native preserves the incoming self word's high three bytes beside AL.
    const unsigned frame = reinterpret_cast<unsigned>(status) & 0xffffff00u;
    unsigned index = 0;
    for (;;) {
        const unsigned count = status->RefreshBarrierCount();
        if (index >= count) break;
        status->PublishRaceBarrier(index, frame);
        ++index;
    }
    FinishRaceBarrierPublication();
}
} // namespace nfs::race

NFS_BIND_CODE(0x005fe330, nfs::race::RaceStatus::ApplyRaceBarriers);
NFS_DIAGNOSTIC_CODE(0x005fe330, nfs::race::RaceStatus::ApplyRaceBarriers);
