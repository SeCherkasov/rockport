#include "game/race/parameters/custom_race.h"
#include "game/race/parameters/custom_race_settings.h"
#include "core/hook.h"

namespace nfs::race {

void CustomRace::ApplyCatchUpAndCops(
    CustomRace* race, const volatile CustomRaceSettings* settings) {
    SetCatchUpEnabled(race, settings->catchUpEnabled);
    SetCopsEnabled(race, settings->copsEnabled);
    // The setter may change the borrowed record. Test this byte again before
    // reading the related value, and leave the unproved field name unchanged.
    if (settings->copsEnabled != 0)
        static_cast<volatile CustomRace*>(race)->unk_20 = settings->unk_09;
}

void CustomRace::ApplyRaceConditions(
    CustomRace* race, const volatile CustomRaceSettings* settings) {
    SetDifficulty(race, settings->difficulty);
    SetLapCount(race, settings->lapCount);
    race->SetOpponentCount(settings->opponentCount);
}

void CustomRace::ApplyTrafficAndDirection(
    CustomRace* race, const volatile CustomRaceSettings* settings) {
    int density;
    switch (settings->trafficLevel) {
        case 1: density = 10; break;
        case 2: density = 30; break;
        case 3: density = 50; break;
        default: density = 0; break;
    }
    SetTrafficDensity(race, density);
    // Native accepts exactly 1, not every nonzero direction byte.
    race->SetReversed(settings->reversed == 1);
}

void NFS_STDCALL CustomRace::ApplySavedSettings(
    CustomRace* race, const volatile CustomRaceSettings* settings) {
    if (settings == nullptr) return;
    if (race == nullptr) return;
    ApplyCatchUpAndCops(race, settings);
    ApplyRaceConditions(race, settings);
    ApplyTrafficAndDirection(race, settings);
}
}  // namespace nfs::race

NFS_BIND_CODE(0x0056dd20, nfs::race::CustomRace::ApplySavedSettings);
NFS_DIAGNOSTIC_CODE(0x0056dd20, nfs::race::CustomRace::ApplySavedSettings);
