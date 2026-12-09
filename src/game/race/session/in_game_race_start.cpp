#include "game/race/status/race_publication.h"
#include "game/race/database/race_bin.h"
#include "game/attrib/vaults/gameplay_vault.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/activities/gameplay_activity.h"
#include "game/race/database/race_database.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/status/race_status.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"


namespace nfs::race {
namespace {

RaceStatus& CurrentStatus() {
    return **reinterpret_cast<RaceStatus* volatile*>(::nfs::race::PublishedRaceStatus::Address());
}

void SuspendDifferentBin(RaceParameters& race) {
    auto* const current = static_cast<RaceBin*>(CurrentStatus().binBarriers);
    if (current != nullptr &&
        race.firstPending != current->vault) {
        RaceDatabase::SuspendActiveBinActivities();
        CurrentStatus().binTransitionRequested = 1;
    }
}

void LoadPendingVaults(RaceParameters& race) {
    attrib::GameplayVault* const first = race.firstPending;
    if (first != nullptr && first->image == nullptr) {
        attrib::GameplayManager::Current()->LoadVault(first);
    }
    // Loading the first vault can replace the second vault and the manager.
    attrib::GameplayVault* const second = race.secondPending;
    if (second != nullptr && second->image == nullptr) {
        attrib::GameplayManager::Current()->LoadVault(second);
    }
}

void RestartActivity(RaceParameters& race) {
    auto* const activity = static_cast<GameplayActivity*>(race.Activity());
    activity->Shutdown();
    activity->Start();
}

}  // namespace
}  // namespace nfs::race

namespace nfs::attrib {

void NFS_THISCALL GameplayManager::StartRaceFromInGame(
    GameplayManager*, unsigned eventHash) {
    if (race::CurrentStatus().racePhase != 0) {
        return;
    }
    race::RaceParameters* const parameters = race::RaceDatabase::Current()->FindByEventHash(eventHash);
    if (parameters == nullptr) {
        return;
    }
    race::SuspendDifferentBin(*parameters);
    race::LoadPendingVaults(*parameters);
    race::RestartActivity(*parameters);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005fdcb0, nfs::attrib::GameplayManager::StartRaceFromInGame);
NFS_DIAGNOSTIC_CODE(0x005fdcb0, nfs::attrib::GameplayManager::StartRaceFromInGame);
