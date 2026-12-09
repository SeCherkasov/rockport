#pragma once
#include "game/math/native_exponent.h"

#include "game/race/status/post_race_rating_runtime.h"
#if defined(__x86_64__)
#include <cmath>
#include <type_traits>
#endif

namespace nfs::race {

namespace detail {
float RatingPercent();
template<class Real>
math::Calculation RatingRound(math::Calculation value) {
#if defined(__x86_64__)
    if constexpr (std::is_same_v<Real, float>) {
        const double magnitude = std::fabs(value);
        if (std::isfinite(value) && magnitude != 0.0 &&
            (magnitude < 0x1p-126 || magnitude > 0x1.fffffep127)) {
            // PC24 rounds the significand without narrowing the exponent.
            // A tiny rating change must survive until the final addition.
            int exponent;
            const double fraction = ::nfs::math::NativeFrexp(value, &exponent);
            const float rounded = static_cast<float>(fraction);
            return ::nfs::math::NativeLdexp(static_cast<double>(rounded), exponent);
        }
        return static_cast<float>(value);
    }
#endif
    return value;
}
math::Calculation WinningRatingTerm(float behind);
math::Calculation LapRatingRamp(float behind);
using RatingWord = unsigned __attribute__((may_alias));
inline unsigned RatingBits(const volatile float& value) {
    return *reinterpret_cast<const volatile RatingWord*>(&value);
}
// A single adjustment holds the entry count/rating and borrows the native work
// cells. Racer records and status fields remain fresh across provider calls.
class PostRaceRatingAdjustment {
public:
    PostRaceRatingAdjustment(const PostRaceRatingRuntime& runtime,
                             volatile PostRaceRatingArguments& arguments)
        : runtime(runtime), arguments(arguments) {}
    void Run();

private:
    const PostRaceRatingRuntime& runtime;
    volatile PostRaceRatingArguments& arguments;
    int count = 0;
    unsigned ratingBits = 0;
    RacerInfo* winner = nullptr;
    RacerInfo* finisher = nullptr;
    RacerInfo* otherWinner = nullptr;

    bool Eligible();
    bool CaptureFinishGroups();
    void GatherDistanceGroups(bool excludeStopped);
    bool AdjustMetricRace();
    void AdjustWinningGroup();
    bool AdjustLosingGroup();
    bool AdjustLastLap();
    void AdjustGroupGap();
    math::Calculation RemainingDistance(float distance);
    void Nudge(math::Calculation change);
    void Publish();
};
}  // namespace detail
}  // namespace nfs::race
