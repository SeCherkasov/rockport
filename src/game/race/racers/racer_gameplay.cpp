#include "game/race/racers/racer_gameplay.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/scalar/scalar_math.h"
#include <bit>
#include "game/math/precision_arithmetic.h"

namespace nfs::race {
using math::Calculation;
using math::RoundCalculation;
using math::StoreCalculation32;
float RacerProgressServices::DistanceThreshold() { return std::bit_cast<float>(0x43c92ae1u); }
float RacerProgressServices::SpeedThreshold() { return std::bit_cast<float>(0x41d6930cu); }

void UpdateRacerProgress(RacerInfo& racer, float step, RacerProgressServices& services) {
    math::WithPrecision([&]<class Real>() {
        auto& fields = static_cast<volatile RacerInfo&>(racer);
        if (fields.finished != 0 || fields.stopFlags[2] != 0 || fields.stopFlags[1] != 0 ||
            fields.stopFlags[0] != 0)
            return;
        if (!services.ResolveVehicle(racer))
            return;
        math::Calculation share;
        if (services.EngineShare(share))
            fields.unk_108 = StoreCalculation32(
                RoundCalculation<Real>(RoundCalculation<Real>(share * step) + Calculation(fields.unk_108)));
        if (services.OwnerActive())
            fields.activeTime = StoreCalculation32(
                RoundCalculation<Real>(Calculation(step) + Calculation(fields.activeTime)));
        float velocity[3];
        services.Velocity(velocity);
        const math::Calculation speed = math::LengthOf_410180(velocity);
        const float travelled = StoreCalculation32(RoundCalculation<Real>(Calculation(step) * speed));
        if (speed > fields.topSpeed)
            fields.topSpeed = static_cast<float>(speed);
        const Calculation distance =
            RoundCalculation<Real>(Calculation(travelled) + Calculation(fields.distanceTravelled));
        fields.distanceTravelled = static_cast<float>(distance);
        fields.elapsedTime =
            StoreCalculation32(RoundCalculation<Real>(Calculation(step) + Calculation(fields.elapsedTime)));
        if (fields.distanceAwardTime == 0.0f && distance >= services.DistanceThreshold())
            fields.distanceAwardTime = services.AwardTime(racer);
        if (fields.speedAwardTime == 0.0f && fields.topSpeed >= services.SpeedThreshold())
            fields.speedAwardTime = services.AwardTime(racer);
        const float cap = services.ProgressCap();
        const float measure = services.Measure();
        fields.unk_f8 = std::bit_cast<int>(measure);
        if (!(cap > 0.0f))
            return;
        const int laps = fields.lapIndex;
        float behind = laps > 0 ? services.FirstLapLength() : 0.0f;
        if (laps > 1)
            behind = StoreCalculation32(RoundCalculation<Real>(
                math::IntegerFloatProduct<Real>(laps - 1, services.LaterLapLength()) + Calculation(behind)));
        const int section = fields.checkpointIndex;
        volatile float summed = 0.0f;
        for (int index = 0; index < section; ++index)
            summed = StoreCalculation32(
                RoundCalculation<Real>(services.SectionLength(index, laps) + Calculation(summed)));
        if (measure == 0.0f)
            return;
        const Calculation reached = RoundCalculation<Real>(
            RoundCalculation<Real>(services.SectionLength(section, laps) - Calculation(measure)) +
            Calculation(summed));
        summed = static_cast<float>(reached);
        behind = StoreCalculation32(RoundCalculation<Real>(reached + Calculation(behind)));
        const math::Calculation span = services.LapSpan(static_cast<unsigned>(laps));
        if (span > 0.0f) {
            const float ratio = StoreCalculation32(RoundCalculation<Real>(Calculation(summed) / span));
            fields.checkpointPercent = StoreCalculation32(
                RoundCalculation<Real>(math::LargerThenCapped(ratio, 0.0f, 1.0f) * Calculation(100.0f)));
        } else
            fields.checkpointPercent = 100.0f;
        const float fraction =
            StoreCalculation32(RoundCalculation<Real>(Calculation(behind) / Calculation(cap)));
        fields.distancePercent = StoreCalculation32(
            RoundCalculation<Real>(math::LargerThenCapped(fraction, 0.0f, 1.0f) * Calculation(100.0f)));
    });
}
void AccumulateRaceProgress(float& weightedProgress, float& totalWeight, int drivers, bool hasDriver,
                            float progress) {
    math::WithPrecision([&]<class Real>() {
        const math::Calculation count = drivers;
        const math::Calculation weight = !hasDriver && !(1.0f > count) ? count : 1.0f;
        weightedProgress = StoreCalculation32(RoundCalculation<Real>(
            math::IntegerFloatProduct<Real>(!hasDriver && drivers >= 1 ? drivers : 1, progress) +
            Calculation(weightedProgress)));
        totalWeight = StoreCalculation32(RoundCalculation<Real>(weight + Calculation(totalWeight)));
    });
}
float RaceProgressAverage(float weightedProgress, float totalWeight) {
    return math::WithPrecision([&]<class Real>() -> float {
        const Calculation divisor = 1.0f > totalWeight ? Calculation(1.0f) : Calculation(totalWeight);
        return StoreCalculation32(RoundCalculation<Real>(Calculation(weightedProgress) / divisor));
    });
}
math::Calculation RacerElapsed(const volatile time::Timer& timer, RacerClock& clock) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        if (timer.running != 0)
            return RoundCalculation<Real>(
                RoundCalculation<Real>(Calculation(clock.Now()) - Calculation(timer.startedAt)) +
                Calculation(timer.accumulated));
        return timer.accumulated;
    });
}
bool RecordRacerProgressSplit(RacerInfo& racer, RacerClock& clock) {
    auto& fields = static_cast<volatile RacerInfo&>(racer);
    static constexpr float thresholds[4] = {20.0f, 40.0f, 60.0f, 80.0f};
    for (int slot = 3; slot >= 0; --slot) {
        if (!(fields.distancePercent >= thresholds[slot]) || fields.progressTimes[slot] != 0.0f)
            continue;
        fields.progressTimes[slot] = static_cast<float>(RacerElapsed(fields.raceTimer, clock));
        fields.progressPositions[slot] = fields.position;
        return true;
    }
    return false;
}
float RacerFinishSpeed(const float* velocity) {
    return math::WithPrecision([&]<class Real>() -> float {
        const Calculation zx = RoundCalculation<Real>(
            RoundCalculation<Real>(Calculation(velocity[2]) * Calculation(velocity[2])) +
            RoundCalculation<Real>(Calculation(velocity[0]) * Calculation(velocity[0])));
        const Calculation square = RoundCalculation<Real>(
            zx + RoundCalculation<Real>(Calculation(velocity[1]) * Calculation(velocity[1])));
        return StoreCalculation32(math::SquareRootRaw(StoreCalculation32(square)));
    });
}
void FinishRacer(RacerInfo& racer, RacerFinishServices& services) {
    auto& fields = static_cast<volatile RacerInfo&>(racer);
    fields.raceTimer.accumulated = static_cast<float>(RacerElapsed(fields.raceTimer, services));
    fields.raceTimer.running = 0;
    const unsigned key = fields.racerHandle;
    fields.finished = 1;
    if (key == 0)
        return;
    float velocity[3];
    if (services.FinishVelocity(key, velocity))
        fields.finishSpeed = RacerFinishSpeed(velocity);
}
float ProjectedRaceTime(float elapsed, float progressPercent) {
    if (!(progressPercent > 0.1f)) return elapsed;
    return math::WithPrecision([&]<class Real>() {
        const Calculation fraction =
            RoundCalculation<Real>(Calculation(progressPercent) * Calculation(0x1.47ae14p-7f));
        return StoreCalculation32(RoundCalculation<Real>(Calculation(elapsed) / fraction));
    });
}
void FinalizeRacerStatistics(RacerInfo& racer, RacerFinishServices& services) {
    auto& fields = static_cast<volatile RacerInfo&>(racer);
    math::WithPrecision([&]<class Real>() {
        if (fields.finished != 0)
            return;
        const float elapsed = static_cast<float>(RacerElapsed(fields.raceTimer, services));
        const float progress = fields.distancePercent;
        float projected = ProjectedRaceTime(elapsed, progress);
        if (services.RaceType() == 2 &&
            (fields.stopFlags[1] != 0 || fields.stopFlags[2] != 0 || progress < 0.4f)) {
            projected = 0.0f;
            fields.finishStatisticsCutShort = 1;
        }
        if (services.RaceType() == 5 && fields.driver != nullptr) {
            const int multiplier = services.ProjectedChargeCount();
            const Calculation extra = RoundCalculation<Real>(Calculation(projected) - Calculation(elapsed));
            if (extra > 0.0f) {
                const float charge =
                    StoreCalculation32(-math::IntegerCalculationProduct<Real>(multiplier, extra));
                const float metric = StoreCalculation32(
                    RoundCalculation<Real>(Calculation(charge) + Calculation(fields.standingsMetric)));
                fields.standingsMetric = 0.0f > metric ? 0.0f : metric;
            }
        }
        if (services.HasLapGrid()) {
            if (fields.driver == nullptr) {
                if (fields.finishStatisticsCutShort != 0)
                    return;
                fields.raceTimer.running = 0;
                fields.raceTimer.accumulated = projected;
                FinishRacer(racer, services);
                return;
            }
            const int rows = services.LapCount();
            unsigned row = static_cast<unsigned>(fields.lapIndex);
            Calculation sum = 0.0f;
            const unsigned column = fields.index;
            for (int walked = 0; walked < rows; ++walked) {
                const float cell = std::bit_cast<float>(services.ReadLapCell(walked, column));
                if (cell == 0.0f) {
                    row = walked;
                    break;
                }
                sum = RoundCalculation<Real>(sum + Calculation(cell));
            }
            const float result = StoreCalculation32(RoundCalculation<Real>(Calculation(projected) - sum));
            services.WriteLapCell(row, fields.index, std::bit_cast<unsigned>(result));
        }
        if (fields.driver != nullptr) {
            const Calculation measure =
                fields.finishStatisticsCutShort != 0 ? Calculation(progress) : Calculation(1.0f);
            static constexpr float fractions[4] = {0x1.99999ap-3f, 0x1.99999ap-2f, 0x1.333334p-1f,
                                                   0x1.99999ap-1f};
            for (unsigned slot = 0; slot != 4; ++slot) {
                if (fields.progressTimes[slot] == 0.0f)
                    fields.progressTimes[slot] =
                        measure >= fractions[slot]
                            ? StoreCalculation32(RoundCalculation<Real>(Calculation(projected) *
                                                                        Calculation(fractions[slot])))
                            : 0.0f;
                if (fields.progressPositions[slot] == 0)
                    fields.progressPositions[slot] = fields.position;
            }
        }
        if (fields.finishStatisticsCutShort != 0)
            return;
        fields.raceTimer.running = 0;
        fields.raceTimer.accumulated = projected;
        FinishRacer(racer, services);
    });
}
} // namespace nfs::race
