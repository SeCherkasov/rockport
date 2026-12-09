#include "game/net/sessions/online_manager_storage.h"
#include "game/race/status/race_publication.h"
#include "game/race/status/race_status.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/race/racers/racer_info.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
unsigned NFS_THISCALL Pending_735620(void* self);
using Pending_735620Fn = unsigned NFS_THISCALL(void* self);
}  // namespace nfs::race

// GRacerInfo_StartCheckpoint, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// This call narrows the countdown seed to float before storing it.
using QueryLeadFn = float NFS_THISCALL(void* self);

}  // namespace

// Original entry: 0x00600660. Fresh clock reads and their order are part of
// the timer contract; the second read observes the stamp written by the first.
void RacerInfo::StartCheckpoint(int phase) {
    const int advanced = checkpointIndex + 1;
    if (phase == advanced) {
        checkpointIndex = advanced;
    }

    float seed = 0.0f;
    if (::nfs::Named<::nfs::race::Pending_735620Fn>(&::nfs::race::Pending_735620)(
            reinterpret_cast<void*>(NFS_AT(onlineManagerStorage))) != 0 &&
        lapIndex == 0 && phase == 0) {
        seed = ::nfs::CodeAt<QueryLeadFn>(0x005fe090u)(Global<void*>(::nfs::race::PublishedRaceStatus::Address()));
    }
    checkpointTimer.accumulated = seed;

    checkpointTimer.startedAt = ::nfs::sim::SimulationClock::ElapsedSeconds();
    if (checkpointTimer.running != 0) {
        checkpointTimer.accumulated = ::nfs::sim::SimulationClock::ElapsedSeconds() -
                                 checkpointTimer.startedAt +
                                 checkpointTimer.accumulated;
    }

    checkpointTimer.startedAt = ::nfs::sim::SimulationClock::ElapsedSeconds();
    checkpointTimer.running = 1;

    if (raceTimer.running != 0) {
        raceTimeSample = ::nfs::sim::SimulationClock::ElapsedSeconds() -
                                 raceTimer.startedAt +
                                 raceTimer.accumulated;
    } else {
        raceTimeSample = raceTimer.accumulated;
    }
    unk_f8 = 0;
}

}  // namespace nfs::race

namespace nfs::race {
void RacerInfo::StopTimers(unsigned flagOffset) {
    if (finished != 0) return;
    *reinterpret_cast<unsigned char*>(reinterpret_cast<unsigned char*>(this) + flagOffset) = 1;
    raceTimer.Stop();
    lapTimer.Stop();
    checkpointTimer.Stop();
    void* const owner = *reinterpret_cast<void**>(::nfs::race::PublishedRaceStatus::Address());
    static_cast<RaceStatus*>(owner)->SortStandings();
}
}  // namespace nfs::race
