#include "game/race/status/race_loading_poll.h"
#include "game/race/status/race_gameplay.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include "game/math/precision_arithmetic.h"

namespace nfs::race {
using math::Calculation;
using math::RoundCalculation;
using math::StoreCalculation32;
math::Calculation RemainingRaceTime(float timeLimit, float bonus, const time::Timer& timer,
                                    RacerClock& clock) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const Calculation wide = RoundCalculation<Real>(Calculation(timeLimit) + Calculation(bonus));
        volatile float slot = static_cast<float>(wide);
        if (!(wide > 0.0f))
            return 0.0f;
        const Calculation left = RoundCalculation<Real>(Calculation(slot) - RacerElapsed(timer, clock));
        return left < 0.0f ? Calculation(0.0f) : left;
    });
}
namespace {
float CaptureElapsed(RaceFrameState& race, RacerClock& clock) {
    return race.parameters != nullptr ? static_cast<float>(RacerElapsed(race.masterTimer, clock)) : 0.0f;
}
math::Calculation Remaining(RaceFrameState& race, RaceFrameServices& services) {
    if (race.parameters == nullptr)
        return 0.0f;
    const float limit = services.TimeLimit();
    return RemainingRaceTime(limit, race.bonusTime, race.masterTimer, services);
}
void SynchronizeClock(RaceFrameState& race, RaceFrameServices& services) {
    if (services.PublishedRaceType() != 8)
        return;
    if (race.timerPauseRequested == 1) {
        if (race.masterTimer.running == 0)
            return;
        math::WithPrecision([&]<class Real>() {
            const Calculation delta =
                RoundCalculation<Real>(Calculation(services.Now()) - Calculation(race.masterTimer.startedAt));
            race.masterTimer.running = 0;
            race.masterTimer.accumulated =
                StoreCalculation32(RoundCalculation<Real>(delta + Calculation(race.masterTimer.accumulated)));
        });
    } else if (race.masterTimer.running == 0) {
        race.masterTimer.accumulated = static_cast<float>(RacerElapsed(race.masterTimer, services));
        race.masterTimer.startedAt = static_cast<float>(services.Now());
        race.masterTimer.running = 1;
    }
}
void ExpireTime(RaceFrameState& race, RaceFrameServices& services) {
    if (race.timeExpired != 0 || !(Remaining(race, services) <= 0.0f))
        return;
    services.PostExpiredTime();
    const int count = race.racerCount;
    race.timeExpired = 1;
    if (count <= 0)
        return;
    unsigned index = 0;
    do {
        const auto& racer = race.racers[index];
        if (racer.driver == nullptr && racer.finished == 0 && racer.racerHandle != 0)
            services.RetireRacer(racer.racerHandle);
        ++index;
    } while (std::bit_cast<int>(index) < race.racerCount);
}
void FinishLoading(RaceFrameState& race, RaceFrameServices& services) {
    PollRaceLoading(race.loadingNotificationArmed,services);
}

} // namespace
void UpdateRaceFrame(RaceFrameState& race, volatile unsigned& stepBits, RaceFrameServices& services) {
    const unsigned phase = race.racePhase;
    if (phase == 1 && race.binTransitionRequested != 0) {
        race.binEntryPending = 1;
        race.binTransitionRequested = 0;
    }
    if (phase == 0 && race.binEntryPending != 0) {
        services.EnterBin(services.CurrentBinNumber());
        race.binEntryPending = 0;
    }
    if (race.racePhase == 0) {
        void* pending = race.pendingActivity;
        if (pending != nullptr && services.ReleasePendingActivity(pending))
            race.pendingActivity = nullptr;
    }
    if (race.racePhase == 1) {
        const int count = race.racerCount;
        if (count > 0) {
            int drivers = 0;
            for (int index = 0; index != count; ++index)
                if (race.racers[index].driver != nullptr)
                    ++drivers;
            float weighted = 0.0f, weight = 0.0f;
            for (int index = 0; index != count; ++index) {
                RacerInfo& racer = race.racers[index];
                const unsigned encodedStep = stepBits;
                auto& progress = services.ProgressServices(racer);
                UpdateRacerProgress(racer, std::bit_cast<float>(encodedStep), progress);
                if (racer.racerHandle != 0)
                    AccumulateRaceProgress(weighted, weight, drivers, racer.driver != nullptr,
                                           racer.distancePercent);
            }
            race.averageRaceProgress = RaceProgressAverage(weighted, weight);
            services.SortStandings();
            for (int index = 0; index != count; ++index)
                RecordRacerProgressSplit(race.racers[index], services);
            const bool enabled = services.TimeLimitEnabled();
            const float elapsed = CaptureElapsed(race, services);
            const float remaining = static_cast<float>(Remaining(race, services));
            services.PostFrameTime(elapsed, enabled, remaining);
            const float elapsedAgain = CaptureElapsed(race, services);
            const int second = math::IntegerConversion::ToInt32FromFloat(elapsedAgain);
            if (second > race.lastNotifiedSecond) {
                race.lastNotifiedSecond = second;
                services.PostElapsedSecond(elapsedAgain);
            }
            if (services.TimeLimitEnabled()) {
                SynchronizeClock(race, services);
                ExpireTime(race, services);
            }
        }
    }
    FinishLoading(race, services);
}
} // namespace nfs::race
