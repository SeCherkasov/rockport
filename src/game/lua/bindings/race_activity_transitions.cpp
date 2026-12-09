#include "game/sim/interface_index_storage.h"
#include "game/lua/bindings/race_activity_transitions.h"
#include "game/race/activities/gameplay_activity.h"
#include "game/race/database/race_database.h"
#include "game/race/parameters/race_parameters.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::lua {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
using PlayerProgress = void* NFS_THISCALL(void*);
using CommitProgress = void NFS_THISCALL(void*);
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = *static_cast<void* const volatile*>(object);
    return *reinterpret_cast<Fn* const volatile*>(
        static_cast<unsigned char*>(table) + offset);
}
} // namespace

void RaceActivityTransitions::Restart(race::GameplayActivity* activity) {
    auto* const parameters = race::RaceDatabase::Current()->FindForActivity(activity);
    if (parameters != nullptr) parameters->Refresh();
    activity->Shutdown();
    activity->Start();
}

void RaceActivityTransitions::CommitUnlock(race::RaceParameters* parameters) {
    // The database is held before EventHash's attribute callbacks run.
    auto* const database = race::RaceDatabase::Current();
    const unsigned hash = parameters->EventHash();
    volatile race::RaceScore* const score = database->FindOrClaimScore(hash);
    if (parameters->ReadFlag(0xa4e6fcfdu, 14u) == 0) score->flags = score->flags | 4u;
    score->flags = score->flags | 8u;
}

void RaceActivityTransitions::RefreshPlayerProgress() {
    constexpr unsigned firstPlayerOffset = ::nfs::sim::kWorldPlayerWordsOffset;
    constexpr unsigned playerCountOffset = ::nfs::sim::kWorldPlayerCountOffset;
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(playerCountOffset)) == 0) return;
    void** const players = Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(firstPlayerOffset));
    void* const player = *static_cast<void* const volatile*>(players);
    if (player == nullptr) return;
    void* const progress = Slot<PlayerProgress>(player, 0x20)(player);
    if (progress != nullptr) Slot<CommitProgress>(progress, 0x2c)(progress);
}

void RaceActivityTransitions::Unlock(race::GameplayActivity* activity) {
    if (activity == nullptr) return;
    static_cast<void>(Global<unsigned char>(NFS_AT(bss_0091E0DC)));
    auto* const parameters = race::RaceDatabase::Current()->FindForActivity(activity);
    if (parameters == nullptr) return;
    CommitUnlock(parameters);
    RefreshPlayerProgress();
    attrib::GameplayManager::RefreshEngageTriggerIcons();
}
} // namespace nfs::lua
