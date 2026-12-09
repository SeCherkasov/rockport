#include "game/race/status/catch_up_runtime.h"
#include "game/math/calculation.h"
#include "game/math/sampling/sample_table.h"

namespace nfs::race {
namespace {

// 0x006533B0 -- Table::GetValue. This in ecx, one float on the stack,
// `ret 0x4`. It reads the count at +0x00, the start at +0x04, the step at
// +0x0C and the array at +0x10.
//
// The answer is left in st(0) at full width, and the original narrows it only
// where it stores it: `fstp DWORD PTR [esp+0x34]` at 0x005FFAE4 for the first
// of each pair, nothing at all for the second, which goes straight into
// `fsub st,st(1)` at 0x005FFAF7 and 0x005FFB23. Declared `float`, the second
// would be rounded before the subtraction.

// Three questions about the subject at +0x1968. Each takes it in ecx, has
// nothing on the stack, and answers a byte in al.

// 0x005FAC10 -- which of the three weights at 0x008A37D8 the subject is
// standing on. This in ecx, nothing on the stack, answers an int.

// The record: only its speed is read.

// The description.

// 0x005FFADA..0x005FFB15 selects these fixed curves in high/low pairs.
constexpr float kDivisorHighSamples[] = {300.0f, 275.0f, 250.0f, 150.0f, 250.0f};
constexpr float kDivisorLowSamples[] = {1000.0f, 900.0f, 750.0f, 600.0f, 800.0f};
constexpr float kFactorHighSamples[] = {0.75f, 0.75f, 0.75f, 0.75f, 0.25f};
constexpr float kFactorLowSamples[] = {0.75f, 0.75f, 0.75f, 0.5f, 0.25f};

constexpr math::SampleTable MakeSpeedCurve(const float (&samples)[5]) {
    return {5, 0.0f, 100.0f, 0.04f, samples};
}

constexpr auto kDivisorHigh = MakeSpeedCurve(kDivisorHighSamples);
constexpr auto kDivisorLow = MakeSpeedCurve(kDivisorLowSamples);
constexpr auto kFactorHigh = MakeSpeedCurve(kFactorHighSamples);
constexpr auto kFactorLow = MakeSpeedCurve(kFactorLowSamples);

constexpr float kHalf = 0.5f;
constexpr float kHundred = 100.0f;
constexpr float kTwo = 2.0f;
constexpr float kFloor = -1.0f;
constexpr float kShareTerm = 5e-05f;
constexpr float kBaseTerm = 0.01f;

} // namespace

bool ComputeCatchUp(const CatchUpRuntime& race, const CatchUpSpeed& speedData,
                    const CatchUpTuning& tuningData, float* firstAnswer, float* secondAnswer, unsigned flag) {
    return math::WithPrecision([&]<class Real>() -> bool {
        const auto* const speedSource = &speedData;
        const auto* const tuning = &tuningData;
        const float* stands = race.bands;
        __asm__("" : "+r"(stands));

        bool wide = false;     // bl -- 0x005FC800 said yes
        bool pinFirst = false; // the byte at [esp+0xb]
        float weight;          // the fifth argument's slot

        if ((flag & 0xffu) != 0u) {
            weight = 1.0f;
        } else {
            const int mode = race.mode;
            if (mode == 2) {
                const Real mapped = (static_cast<Real>(race.state.input) + 1.0f) * kHalf;
                weight = static_cast<float>(mapped);

                // The upper clamp asks the unrounded value; the lower one asks
                // the slot, which is what the bytes do.
                Real held;
                if (mapped > 1.0f) {
                    held = 1.0f;
                } else {
                    held = weight;
                    if (!(0.0f <= weight)) {
                        held = 0.0f;
                    }
                }

                const float settled = static_cast<float>(held);
                weight = settled;

                const auto* const subject = race.subject;
                if (subject != nullptr) {
                    if (race.queries.overrideCurve(subject) != 0) {
                        wide = true;
                    }
                    const auto* const again = race.subject;
                    if (race.queries.overrideOpponents(again) != 0) {
                        pinFirst = true;
                        weight = static_cast<float>((1.0f - static_cast<Real>(settled)) * kHalf + settled);
                    }
                }
            } else if (mode == 0) {
                const auto* const subject = race.subject;
                if (subject == nullptr) {
                    return false;
                }
                if (race.queries.enabled(subject) == 0) {
                    return false;
                }
                const auto* const again = race.subject;
                weight = stands[race.queries.band(again)];
            } else {
                return false;
            }
        }

        // The speed both lookups are indexed by, and the share this entrant's
        // tier is worth.
        const float speed = speedSource->speed;
        const float base = tuning->base;

        float share;
        const unsigned tier = tuning->tier;
        if (tier != 0u) {
            share = static_cast<float>((static_cast<Real>(static_cast<int>(tier)) * tuning->perTier) /
                                       (static_cast<Real>(tuning->spread) * tuning->scale));
        } else {
            share = 0.0f;
        }

        Real shareTerm;
        Real baseTerm;
        float factor;  // multiplies the second answer
        float divisor; // the tail's divisor, before the hundred is compared

        if (!wide) {
            // The first of each pair goes through a frame slot and is rounded
            // there; the second stays on the register stack and is used twice
            // from it, once by the subtraction and once by the sum.
            const float high = static_cast<float>(kDivisorHigh.Sample(speed));
            const Real low = kDivisorLow.Sample(speed);
            divisor = static_cast<float>((static_cast<Real>(high) - low) * weight + low);

            const float wide1 = static_cast<float>(kFactorHigh.Sample(speed));
            const Real wide0 = kFactorLow.Sample(speed);
            factor = static_cast<float>((static_cast<Real>(wide1) - wide0) * weight + wide0);

            // The weight is multiplied by zero here and the two constants below
            // stand on their own. The store is dead -- the slot is written again
            // at the end -- but the multiply is in the bytes, so it is here.
            weight = static_cast<float>(static_cast<Real>(weight) * 0.0f);
            shareTerm = (static_cast<Real>(weight) + kShareTerm) * share;
            baseTerm = (static_cast<Real>(weight) + kBaseTerm) * base;
        } else {
            ::nfs::math::SampleTable ramp;

            const int nearCount = race.state.factor.count;
            ramp.count = nearCount;
            ramp.start = 0.0f;
            ramp.span = kHundred;
            ramp.step = static_cast<float>(static_cast<Real>(nearCount - 1) * kBaseTerm);
            ramp.values = &race.state.factor.samples[0];
            factor = static_cast<float>(ramp.Sample(speed));

            const int farCount = race.state.divisor.count;
            ramp.count = farCount;
            ramp.start = 0.0f;
            ramp.span = kHundred;
            ramp.step = static_cast<float>(static_cast<Real>(farCount - 1) * kBaseTerm);
            ramp.values = &race.state.divisor.samples[0];
            divisor = static_cast<float>(ramp.Sample(speed));

            shareTerm = static_cast<Real>(share) * race.state.integralGain;
            baseTerm = static_cast<Real>(base) * race.state.derivativeGain;
        }

        // The third term. The divisor is the larger of a hundred and the curve's
        // answer, and an unordered comparison takes the curve's answer.
        Real against;
        if (kHundred > divisor) {
            against = kHundred;
        } else {
            against = divisor;
        }
        weight = static_cast<float>((kTwo / against) * tuning->reach + baseTerm + shareTerm);

        Real held;
        if (weight > kFloor) {
            held = weight;
            if (1.0f <= weight) {
                held = 1.0f;
            }
        } else {
            held = kFloor;
        }

        weight = static_cast<float>(held);
        *secondAnswer = static_cast<float>(held * factor);
        *firstAnswer = pinFirst ? 1.0f : weight;
        return true;
    });
}

} // namespace nfs::race
