#include "game/race/status/race_post_race_rating_internal.h"
#include "game/race/status/race_progress_thresholds.h"
#include "game/math/scalar/interval.h"

namespace nfs::math {
float Larger(float, float);
float LargerThenCapped(float, float, float);
Calculation FMod_45dac0(float, float);
}

namespace nfs::race::detail {

constinit const float kProgressScale = 100.0f;
constinit const float kVehicleEligibilityThreshold = 4.0f;

namespace {
constinit const volatile float kWinningRatingMultiplier = 0.4f;
constinit const volatile float kMetricGainMultiplier = 0.2f;
constinit const volatile float kMetricLossMultiplier = -0.2f;
constinit const volatile float kGroupGapRatingMultiplier = -0.4f;
constinit const volatile float kPercent = 0.01f;
constinit const volatile float kLapLossMultiplier = -0.3f;
constinit const volatile float kLapLossOffset = 0.1f;
} // namespace

float RatingPercent() { return kPercent; }

math::Calculation PostRaceRatingAdjustment::RemainingDistance(float distance) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const auto remaining = RatingRound<Real>(static_cast<math::Calculation>(static_cast<const volatile float&>(ProgressScale())) - distance);
        const auto meters = RatingRound<Real>(remaining * runtime.totalLength);
        return RatingRound<Real>(meters * RatingPercent());
    });
}

void PostRaceRatingAdjustment::Nudge(math::Calculation change) {
    // Native FSTP32 at the clamp argument, followed by a binary32 clamp reply.
    const float proposed = math::WithPrecision([&]<class Real>() -> float {
        return static_cast<float>(RatingRound<Real>(change + __builtin_bit_cast(float, ratingBits)));
    });
    ratingBits = __builtin_bit_cast(unsigned, math::LargerThenCapped(proposed, -1.0f, 1.0f));
}

math::Calculation WinningRatingTerm(float behind) {
    const math::Calculation ramp = math::InverseLerp_401ae0(behind, 200.0f, 750.0f);
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        return RatingRound<Real>(ramp * kWinningRatingMultiplier);
    });
}

math::Calculation LapRatingRamp(float behind) {
    const math::Calculation ramp = math::InverseLerp_401ae0(behind, 0.0f, 300.0f);
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const auto scaled = RatingRound<Real>(ramp * kLapLossMultiplier);
        return RatingRound<Real>(scaled - kLapLossOffset);
    });
}

void PostRaceRatingAdjustment::AdjustGroupGap() {
    const float second = arguments.Second();
    const float first = arguments.First();
    if (!(second > first) || !(arguments.First() > 0.0f)) return;
    const math::Calculation gap = math::WithPrecision([&]<class Real>() -> math::Calculation {
        const auto difference = RatingRound<Real>(static_cast<math::Calculation>(arguments.Second()) - arguments.First());
        const auto meters = RatingRound<Real>(difference * runtime.totalLength);
        return RatingRound<Real>(meters * RatingPercent());
    });
    const math::Calculation ramp = math::InverseLerp_401ae0(static_cast<float>(gap), 0.0f, 300.0f);
    // The original first work cell is reread after the ramp callback.
    Nudge(math::WithPrecision([&]<class Real>() -> math::Calculation {
        const auto scaled = RatingRound<Real>(ramp * kGroupGapRatingMultiplier);
        const auto change = RatingRound<Real>(scaled * arguments.First());
        return RatingRound<Real>(change * RatingPercent());
    }));
}

bool PostRaceRatingAdjustment::AdjustMetricRace() {
    arguments.second = 0;
    arguments.first = 0;
    for (int index = 0; index < count; ++index) {
        auto& record = *static_cast<volatile RacerInfo*>(runtime.queries.racerAt(runtime.context, static_cast<unsigned>(index)));
        if (record.finished == 0) return false;
        if (record.driver != nullptr) {
            const float metric = __builtin_bit_cast(float, RatingBits(record.standingsMetric));
            const float previous = arguments.First();
            arguments.First(math::Larger(previous, metric));
        } else arguments.second = RatingBits(record.standingsMetric);
    }
    const float best = arguments.First();
    const float own = arguments.Second();
    const math::Calculation wideLarger = math::Larger(own, best);
    volatile float larger = static_cast<float>(wideLarger);
    if (!(wideLarger > 0.0) || !(arguments.First() > 0.0f) ||
        !(arguments.Second() > 0.0f)) return false;
    const math::Calculation ratio = math::WithPrecision([&]<class Real>() -> math::Calculation {
        const auto difference = RatingRound<Real>(static_cast<math::Calculation>(arguments.Second()) - arguments.First());
        return RatingRound<Real>(difference / larger);
    });
    // 5FF59B publishes the rounded ratio; its branch still tests the wide ST0.
    arguments.First(static_cast<float>(ratio));
    math::Calculation change;
    if (ratio > 0.0) {
        const math::Calculation ramp = math::InverseLerp_401ae0(arguments.First(), 0.05f, 0.2f);
        change = math::WithPrecision([&]<class Real>() -> math::Calculation {
            return RatingRound<Real>(ramp * kMetricGainMultiplier);
        });
    } else {
        const math::Calculation ramp = math::InverseLerp_401ae0(-arguments.First(), 0.0f, 0.2f);
        change = math::WithPrecision([&]<class Real>() -> math::Calculation {
            return RatingRound<Real>(ramp * kMetricLossMultiplier);
        });
    }
    Nudge(change);
    return true;
}

bool PostRaceRatingAdjustment::AdjustLastLap() {
    const int laps = runtime.queries.lapCount(runtime.parameters);
    arguments.first = static_cast<unsigned>(laps);
    if (laps <= 1) arguments.first = 1;
    auto& record = *static_cast<volatile RacerInfo*>(finisher);
    arguments.Second(static_cast<float>(RemainingDistance(record.distancePercent)));
    const int divisor = __builtin_bit_cast(int, arguments.first);
    const float perLap = math::WithPrecision([&]<class Real>() -> float {
        // FILD32 supplies the exact integer to the division before PC24 rounds.
        return static_cast<float>(RatingRound<Real>(static_cast<math::Calculation>(runtime.totalLength) / divisor));
    });
    const math::Calculation remainder = math::FMod_45dac0(arguments.Second(), perLap);
    // FST32 into the first actual word does not narrow the subsequent test.
    arguments.First(static_cast<float>(remainder));
    if (!(remainder > 0.0)) return false;
    const math::Calculation ramp = LapRatingRamp(arguments.First());
    // Native reads the held finisher's distance after InverseLerp, not before it.
    Nudge(math::WithPrecision([&]<class Real>() -> math::Calculation {
        const auto change = RatingRound<Real>(ramp * record.distancePercent);
        return RatingRound<Real>(change * RatingPercent());
    }));
    return true;
}
} // namespace nfs::race::detail
