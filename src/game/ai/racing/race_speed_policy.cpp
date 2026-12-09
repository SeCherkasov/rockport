#include "game/math/native_exponent.h"
#include "game/ai/racing/race_speed_policy.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/sampling/sample_table.h"
#include <bit>
#include <cmath>
#include <limits>
#include <type_traits>
namespace nfs::math {
Calculation UMath_Normalize(float*);
}
namespace nfs::ai {
namespace {
constexpr float responseSamples[]{0.85f, 1.0f};
constexpr math::SampleTable response{2, 0, 1, 1, responseSamples};
template <class Real> struct SpeedKernel {
    static Real Number(float value) { return Real(value); }
    static float Store(Real value) {
        volatile float home = static_cast<float>(value);
        return home;
    }
    static float Clamp(float value, float low, float high) {
        float result = value > low ? value : low;
        if (high < result)
            result = high;
        return result;
    }
    static float Dot(const float* a, const float* b) {
        return Store((Number(a[2]) * Number(b[2]) + Number(a[1]) * Number(b[1])) +
                     Number(a[0]) * Number(b[0]));
    }
    static void Subtract(const float* a, const float* b, float* out) {
        for (int i = 0; i != 3; ++i)
            out[i] = Store(Number(a[i]) - Number(b[i]));
    }
    static math::Calculation Run(volatile RaceSpeedArguments& args, const RaceSpeedSource& s,
                                 const RaceSpeedTuning& t) {
        float cutoff = -1;
        float speed;
        if (s.maximumSpeed <= 0)
            speed = 0;
        else if (static_cast<unsigned char>(args.direct.bits))
            speed = s.maximumSpeed;
        else if (!s.engaged || s.fleeing) {
            void* nav = s.navigator(s.context);
            if (s.stopped(s.context, nav))
                return 0;
            const float key = std::bit_cast<float>(unsigned(args.skill.bits));
            const Real sampled = Real(s.roadResponse(s.context, key));
            const Real low = Number(s.minimumGrip);
            const Real high = Number(s.maximumGrip);
            const float scratch = float(low);
            const float top = s.maximumSpeed;
            const float road = std::bit_cast<float>(unsigned(args.road.bits));
            const float fraction =
                Store(((high - low) * sampled + low - Number(scratch)) / Number(s.maximumSpeed));
            speed = Store(Real(s.limit(s.context, road, scratch, fraction, top)));
        } else {
            void* const nav = s.navigator(s.context);
            float forward[3], heading[3], direction[3], toward[3], course[3], offset[3], from[3];
            s.bodyHeading(s.context, forward);
            __builtin_memcpy(heading, s.navHeading(s.context, nav), sizeof heading);
            math::UMath_Normalize(heading);
            void* const target = s.target(s.context);
            const float* const spot = s.targetPosition(s.context, target);
            Subtract(s.goalPosition(s.context), spot, direction);
            math::UMath_Normalize(direction);
            const float* place = s.bodyPosition(s.context);
            Subtract(s.navPosition(s.context, nav), place, toward);
            __builtin_memcpy(course, toward, sizeof course);
            if (const float* leader = s.leaderPosition(s.context, target))
                Subtract(leader, spot, course);
            math::UMath_Normalize(toward);
            math::UMath_Normalize(course);
            __builtin_memcpy(from, spot, sizeof from);
            const float* const here = s.bodyPosition(s.context);
            offset[0] = Store(Number(here[0]) - Number(from[0]));
            offset[1] = Store(Number(here[1]) - Number(from[1]));
            const Real z = Number(here[2]) - Number(from[2]);
            offset[2] = Store(z);
            const float ahead = Store((z * Number(direction[2]) + Number(offset[1]) * Number(direction[1])) +
                                      Number(offset[0]) * Number(direction[0]));
            const Real targetSpeed = Real(s.targetSpeed(s.context, target));
            float wanted =
                Store(targetSpeed - Number(ahead) * Number(ahead > 0 ? t.frontScale : t.backScale));
            float cap = Store(Number(s.attributeCap(s.context)) * Number(t.frontScale));
            if (s.driverEnhanced(s.context))
                cap = Store(Number(cap) * Number(std::bit_cast<float>(0x3f8ccccdu)));
            const float top = cap;
            wanted = Clamp(wanted, std::bit_cast<float>(0x4031c71du), top);
            float lower;
            if (ahead > 0) {
                const Real scaled = Number(ahead) * Number(t.lowerScale);
                lower = Store(scaled - Real(s.targetSpeed(s.context, target)));
            } else
                lower = cap;
            lower = Clamp(lower, std::bit_cast<float>(0x4131c71du), top);
            const float weight = Clamp(Store((Number(forward[2]) * Number(direction[2]) +
                                              Number(forward[1]) * Number(direction[1])) +
                                             Number(forward[0]) * Number(direction[0]) + Real(0.5)),
                                       0, 1);
            const float blend = Store((Number(wanted) - Number(lower)) * Number(weight) + Number(lower));
            float miss[3];
            const Real backwards = -Number(ahead);
            for (int i = 0; i != 3; ++i)
                miss[i] = Store(Number(direction[i]) * backwards + Number(offset[i]));
            const Real missLength = Real(math::LengthOf_410180(miss)) * Real(2.5);
            Real along = Number(ahead);
            if (ahead > 0)
                along *= Real(0.5);
            const float square = Store(along * along + missLength * missLength);
            const float fadeValue =
                Store(Real(1) - (Real(math::SquareRootRaw(square)) - Real(150)) * Number(t.fadeScale));
            const float fade = Clamp(fadeValue, 0, 1);
            Real alignment = (Number(course[2]) * Number(toward[2]) + Number(course[1]) * Number(toward[1])) +
                             Number(course[0]) * Number(toward[0]);
            if (alignment < 0)
                alignment = -alignment;
            const float headingValue = Store(alignment + Number(std::bit_cast<float>(0x3e4ccccdu)));
            const float share = Clamp(headingValue, 0, 1);
            const Real weightWithFade = Number(share) * Number(fade);
            const float blended =
                Store((Real(1) - weightWithFade) * Number(cap) + weightWithFade * Number(blend));
            const float result = Clamp(blended, 0, top);
            const bool stopped = s.stopped(s.context, nav);
            Real limit;
            if (stopped)
                limit = 0;
            else {
                const Real span = Number(s.maximumGrip) - Number(s.minimumGrip);
                const float topSpeed = s.maximumSpeed;
                const float low = s.minimumGrip;
                const float road = std::bit_cast<float>(unsigned(args.road.bits));
                const float fraction = Store(span / Number(s.maximumSpeed));
                limit = Real(s.limit(s.context, road, low, fraction, topSpeed));
            }
            cutoff = result;
            speed = Store(Number(result) < limit ? Number(result) : limit);
        }
        args.road.bits = s.strengthBits(s.context);
        unsigned boost = 0;
        if (s.engaged && s.raceEnhanced(s.context))
            boost = 1;
        if (!boost && s.driverEnhanced(s.context))
            boost = 2;
        if (boost) {
            const Real strength = Number(std::bit_cast<float>(unsigned(args.road.bits)));
            args.road.bits = std::bit_cast<unsigned>(Store(
                boost == 1 ? strength + strength : strength * Number(std::bit_cast<float>(0x3f99999au))));
        }
        const float key = std::bit_cast<float>(unsigned(args.skill.bits));
        const Real sampled = Real(response.Sample(key));
        const float strength = std::bit_cast<float>(unsigned(args.road.bits));
        if constexpr (std::is_same_v<Real, float>) {
            // x87 PC24 retains its exponent range between the two products.
            // Normalize only at the finite range boundary, keeping the same
            // float significand operations and restoring the exponent in the
            // native reply after the last multiplication.
            if (std::isfinite(strength) && std::isfinite(speed) && strength != 0 && speed != 0 &&
                (std::fabs(strength) < std::numeric_limits<float>::min() ||
                 std::fabs(speed) < std::numeric_limits<float>::min() || std::fabs(strength) > 0x1p100f ||
                 std::fabs(speed) > 0x1p100f)) {
                int strengthExponent, speedExponent;
                const float unitStrength = ::nfs::math::NativeFrexp(strength, &strengthExponent);
                const float unitSpeed = ::nfs::math::NativeFrexp(speed, &speedExponent);
                const Real product = (sampled * unitStrength) * unitSpeed;
                math::Calculation answer =
                    ::nfs::math::NativeScalbn(math::Calculation(product), strengthExponent + speedExponent);
                if (cutoff > 0 && math::Calculation(cutoff) < answer)
                    answer = cutoff;
                return answer;
            }
        }
        Real answer = sampled * Number(strength) * Number(speed);
        if (cutoff > 0 && Number(cutoff) < answer)
            answer = Number(cutoff);
        return answer;
    }
};
} // namespace
math::Calculation PotentialRaceSpeed(volatile RaceSpeedArguments& args, const RaceSpeedSource& source,
                                     const RaceSpeedTuning& tuning) {
    return math::WithPrecision(
        [&]<class Real>() -> math::Calculation { return SpeedKernel<Real>::Run(args, source, tuning); });
}
} // namespace nfs::ai
