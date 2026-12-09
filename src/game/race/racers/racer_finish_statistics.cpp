#include "game/race/status/race_publication.h"
#include "game/race/racers/racer_finish_statistics_internal.h"
#include "game/race/parameters/race_parameters.h"
#include "game/sim/clock.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void* NFS_THISCALL Get_26fd42b0(void* self);
}
namespace nfs::math {
template<unsigned Field> void NFS_THISCALL AccumulateAboveZero(void* self, float amount);
}
namespace nfs::race {

namespace detail {
RaceStatus* CurrentFinishRace() {
    return *reinterpret_cast<RaceStatus* volatile*>(::nfs::race::PublishedRaceStatus::Address());
}
namespace {
RaceParameters* CurrentParameters() {
    volatile RaceStatus& race = *CurrentFinishRace();
    return static_cast<RaceParameters*>(race.parameters);
}
FinishStatistics CaptureElapsed(volatile RacerInfo& racer) {
    unsigned elapsed;
    if (racer.raceTimer.running != 0) {
        const long double now = sim::SimulationClock::ElapsedSeconds();
        const long double sinceStart = now - racer.raceTimer.startedAt;
        elapsed = RoundFinishTime(sinceStart + racer.raceTimer.accumulated);
    } else {
        elapsed = FinishBits(racer.raceTimer.accumulated);
    }
    const unsigned progress = FinishBits(racer.distancePercent);
    FinishStatistics values{elapsed, progress, elapsed};
    if ((FinishCompare(FinishFloat(progress), 0.1f) & 0x4100u) == 0) {
        const long double fraction = static_cast<long double>(FinishFloat(progress)) * 0.01f;
        values.projected = RoundFinishTime(FinishFloat(elapsed) / fraction);
    }
    return values;
}
void ApplyCutShortRule(volatile RacerInfo& racer, FinishStatistics& values) {
    RaceParameters* const parameters = CurrentParameters();
    if (parameters == nullptr || parameters->RaceType() != 2) return;
    if (racer.stopFlags[1] != 0 || racer.stopFlags[2] != 0 ||
        (FinishCompare(FinishFloat(values.progress), 0.4f) & 0x0500u) == 0x0100u) {
        values.projected = 0;
        racer.finishStatisticsCutShort = 1;
    }
}
void ApplyProjectedTimeCharge(RacerInfo& racer, const FinishStatistics& values) {
    RaceParameters* const parameters = CurrentParameters();
    if (parameters == nullptr || parameters->RaceType() != 5) return;
    volatile RacerInfo& fields = racer;
    if (fields.driver == nullptr) return;
    RaceParameters* const again = CurrentParameters();
    if (again == nullptr) return;
    const auto* const count = static_cast<const int*>(attrib::Get_26fd42b0(again->attributes));
    const long double multiplier = FinishCount(*count);
    const long double extra = static_cast<long double>(FinishFloat(values.projected)) -
                              FinishFloat(values.elapsed);
    if ((FinishCompare(extra, 0.0f) & 0x4100u) == 0) {
        const unsigned charge = RoundFinishTime(-(extra * multiplier));
        math::AccumulateAboveZero<0x120u>(&racer, FinishFloat(charge));
    }
}
}  // namespace
}  // namespace detail

void RacerInfo::FinalizeRaceStatistics() {
    volatile RacerInfo& fields = *this;
    if (fields.finished != 0) return;
    detail::FinishStatistics values = detail::CaptureElapsed(fields);
    detail::ApplyCutShortRule(fields, values);
    detail::ApplyProjectedTimeCharge(*this, values);

    RaceParameters* const parameters = detail::CurrentParameters();
    if (parameters->ReadFlag(0x6a9a6f5bu, 8u) != 0) {
        // Native owner-less lap-grid path skips the progress marks as well.
        if (fields.driver == nullptr) {
            if (fields.finishStatisticsCutShort != 0) return;
            fields.raceTimer.running = 0;
            detail::PublishFinishBits(fields.raceTimer.accumulated, values.projected);
            FinishRace();
            return;
        }
        const int rows = detail::CurrentParameters()->LapCount();
        detail::PublishLapStatistics(fields, values, rows);
    }
    if (fields.driver != nullptr) detail::PublishProgressStatistics(fields, values);
    if (fields.finishStatisticsCutShort != 0) return;
    fields.raceTimer.running = 0;
    detail::PublishFinishBits(fields.raceTimer.accumulated, values.projected);
    FinishRace();
}
}  // namespace nfs::race
