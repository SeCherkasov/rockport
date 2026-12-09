#include "game/race/racers/racer_info.h"
#include "game/math/vectors/vector_constants.h"
#include "game/sim/clock.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
namespace {
void InitializeTimer(time::Timer& timer) {
    auto& fields = static_cast<volatile time::Timer&>(timer);
    fields.accumulated = 0.0f;
    fields.startedAt = sim::SimulationClock::ElapsedSeconds();
}

void RestartTimer(time::Timer& timer) {
    auto& fields = static_cast<volatile time::Timer&>(timer);
    // The native reset publishes the rounded elapsed value even when stopped,
    // before clearing it and taking the next simulation-clock sample.
    fields.accumulated = static_cast<float>(timer.Elapsed());
    fields.running = 0;
    fields.accumulated = 0.0f;
    fields.startedAt = sim::SimulationClock::ElapsedSeconds();
}
} // namespace

RacerInfo* RacerInfo::Construct(void* storage) {
    auto* const racer = static_cast<RacerInfo*>(storage);
    InitializeTimer(racer->raceTimer);
    InitializeTimer(racer->lapTimer);
    InitializeTimer(racer->checkpointTimer);
    racer->InitializeIdentity();
    return racer;
}

void RacerInfo::InitializeIdentity() {
    auto& fields = *static_cast<volatile RacerInfo*>(this);
    fields.racerHandle = 0;
    fields.driver = nullptr;
    fields.displayName = 0;
    fields.unk_17c = 0.0f;
    fields.savedSpeed = 0.0f;
    fields.index = 0xffffffffu;
    // Each word is borrowed again at its native publication boundary.
    fields.savedPosition[0] = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    fields.savedPosition[1] = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    fields.savedPosition[2] = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    fields.savedHeading[0] = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    fields.savedHeading[1] = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    fields.savedHeading[2] = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    ResetForRace();
}

void RacerInfo::ResetForRace() {
    ResetProgressFields();
    RestartTimer(raceTimer);
    RestartTimer(lapTimer);
    RestartTimer(checkpointTimer);
    ClearProgressHistory();
}

void RacerInfo::ResetProgressFields() {
    auto& fields = *static_cast<volatile RacerInfo*>(this);
    fields.position = 0;
    fields.driverPosition = 0;
    fields.distancePercent = 0.0f;
    fields.stopFlags[0] = 0;
    fields.stopFlags[1] = 0;
    fields.stopFlags[2] = 0;
    fields.stopFlags[3] = 0;
    fields.unk_20 = 0;
    fields.finished = 0;
    fields.unk_22[0] = 0;
    fields.checkpointPercent = 0.0f;
    fields.lapIndex = 0;
    fields.checkpointIndex = 0;
    fields.unk_30_word = 0;
    fields.unk_74 = 0;
    fields.unk_f8 = 0;
    fields.distanceTravelled = 0.0f;
    fields.topSpeed = 0.0f;
    fields.finishSpeed = 0.0f;
    fields.unk_108 = 0.0f;
    fields.raceTimeSample = 0.0f;
    fields.elapsedTime = 0.0f;
    fields.standingsMetric = 0.0f;
    fields.speedAwardTime = 0.0f;
    fields.distanceAwardTime = 0.0f;
    fields.unk_114_words[0] = 0;
    fields.unk_114_words[1] = 0;
    fields.activeTime = 0.0f;
    fields.finishStatisticsCutShort = 0;
}

void RacerInfo::ClearProgressHistory() {
    auto& fields = *static_cast<volatile RacerInfo*>(this);
    for (unsigned i = 0; i < 16; ++i) fields.unk_34[i] = 0;
    for (unsigned i = 0; i < 16; ++i) {
        fields.unk_78[i] = 0;
        fields.unk_b8[i] = -1;
    }
    for (unsigned i = 0; i < 4; ++i) {
        fields.progressTimes[i] = 0.0f;
        fields.progressPositions[i] = 0;
    }
}
} // namespace nfs::race
