#include "game/race/status/race_publication.h"
#include "game/race/activities/gameplay_activity.h"
#include "game/attrib/vaults/gameplay_manager.h"

#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/race/parameters/custom_race.h"
#include "game/race/database/race_database.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/status/race_status.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
namespace {

template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

race::RaceDatabase* CurrentRaceDatabase() {
    return Global<race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address());
}

race::RaceStatus* CurrentRaceStatus() {
    return Global<race::RaceStatus*>(::nfs::race::PublishedRaceStatus::Address());
}

struct __attribute__((may_alias)) ActivityInstance {
    CollectionHandle attributes;
    unsigned unk_14;
};
static_assert(offsetof(ActivityInstance, unk_14) == 0x14);

}  // namespace

void GameplayManager::PreBeginGameplay() {
    void* const request = field_2d4;
    if (request == nullptr) {
        return;
    }
    auto* const resolved = CurrentRaceDatabase()->FindByEventHash(
        reinterpret_cast<unsigned>(request));
    auto* const acquired = reinterpret_cast<race::CustomRace*>(
        race::RaceDatabase::CreateCustomRace(CurrentRaceDatabase(), resolved));

    race::RaceDatabase* const database = CurrentRaceDatabase();
    database->SelectCurrentRace(reinterpret_cast<race::RaceParameters*>(acquired), 2);

    if (acquired != nullptr) {
        race::RaceDatabase* const current = CurrentRaceDatabase();
        if (reinterpret_cast<race::RaceParameters*>(acquired) == current->currentRace) {
            acquired->owned = 1;
            field_2d4 = nullptr;
            return;
        }
        current->RemoveCustomRace(acquired);
    }
    field_2d4 = nullptr;
}

void GameplayManager::StartActivities() {
    bool start = Global<void*>(NFS_AT(bss_00926064)) == nullptr;
    bool diverted = false;
    auto* const custom = reinterpret_cast<race::CustomRace*>(CurrentRaceDatabase()->currentRace);
    auto* const instance = static_cast<ActivityInstance*>(CurrentRaceStatus()->binBarriers);
    if (custom != nullptr) {
        static_cast<::nfs::race::GameplayActivity*>(custom->activity)->Start();
        const int mode = CurrentRaceDatabase()->currentRaceMode;
        CurrentRaceStatus()->mode = mode;
        if (mode != 2) {
            start = false;
        }
        if (instance != nullptr &&
            reinterpret_cast<unsigned>(custom->params.firstPending) != instance->unk_14) {
            diverted = true;
            if (mode == 2) {
                CurrentRaceStatus()->unk_19a5 = 1;
            }
        }
    }
    if (!start) {
        return;
    }
    // This worker is stdcall and has no receiver, despite the old caller's ECX.
    race::GameplayActivity::StartMarkedActivities(custom == nullptr);
    if (diverted || instance == nullptr) {
        return;
    }
    GameplayManager* const manager = Current();
    const unsigned key = instance->attributes.Key();
    auto* const activity = reinterpret_cast<race::GameplayActivity*>(
        manager->LookupEntry(key));
    if (activity->running == 0) {
        activity->Start();
    }
}

}  // namespace nfs::attrib
