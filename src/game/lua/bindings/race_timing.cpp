#include "game/race/status/race_publication.h"
#include "game/lua/bindings/race_timing.h"
#include "game/race/status/race_status.h"
#include "game/race/racers/racer_info.h"
#include "game/time/gtimer.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib { int Game_GetRacerIndex(unsigned wanted); }

namespace nfs::lua {
namespace {
race::RaceStatus* CurrentRace() {
    return *reinterpret_cast<race::RaceStatus* volatile*>(::nfs::race::PublishedRaceStatus::Address());
}

race::RacerInfo* RacerAt(race::RaceStatus* status, unsigned index) {
    // Missing handles retain the original wrapped index/address calculation.
    const unsigned address = reinterpret_cast<unsigned>(status) +
        offsetof(race::RaceStatus, racers) + index * sizeof(race::RacerInfo);
    return reinterpret_cast<race::RacerInfo*>(address);
}
} // namespace

long double NFS_THISCALL RaceTiming::LapElapsed(race::RacerInfo* racer) {
    return racer->lapTimer.Elapsed();
}

long double NFS_THISCALL RaceTiming::CheckpointElapsed(race::RacerInfo* racer) {
    return racer->checkpointTimer.Elapsed();
}

bool RaceTiming::SetNamedTimer(const char* name, unsigned periodBits) {
    return attrib::GameplayManager::Current()->SetTimer(name, periodBits);
}

unsigned RaceTiming::KillNamedTimer(const char* name) {
    return attrib::GameplayManager::Current()->KillTimer(name);
}

void RaceTiming::StartAll() {
    CurrentRace()->StartMasterTimer();
    unsigned index = 0;
    while (__builtin_bit_cast(int, index) <
           static_cast<volatile race::RaceStatus*>(CurrentRace())->racerCount) {
        RacerAt(CurrentRace(), index)->StartRace();
        ++index;
    }
}

race::RacerInfo* RaceTiming::FindRacer(unsigned racerHandle) {
    const unsigned index = static_cast<unsigned>(attrib::Game_GetRacerIndex(racerHandle)) - 1u;
    return RacerAt(CurrentRace(), index);
}

long double RaceTiming::Elapsed(unsigned racerHandle) {
    // The elapsed reply remains wide; this native operation has no null guard.
    return FindRacer(racerHandle)->raceTimer.Elapsed();
}

void RaceTiming::Stop(unsigned racerHandle) {
    if (racerHandle == 0) return;
    FindRacer(racerHandle)->StopTimers(0x1du);
}
} // namespace nfs::lua
