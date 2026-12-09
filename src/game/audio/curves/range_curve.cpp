#include "game/audio/curves/range_curve.h"
#if !defined(__x86_64__)
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#endif
#include "game/math/precision_arithmetic.h"
#include <cmath>
#include <cstring>

namespace nfs::audio {
namespace {
using RawWord = unsigned __attribute__((may_alias));
#if !defined(__x86_64__)
float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}
#endif
}  // namespace

void RangeCurve::Recalculate() {
#if defined(__x86_64__)
    math::WithPrecision([&]<class Real> {
        using Wide = math::Calculation;
        const auto round = [](Wide value) { return math::RoundCalculation<Real>(value); };
        const auto fraction = round(round(Wide(input) - inputStart) /
                                    round(Wide(inputEnd) - inputStart));
        volatile float rounded = static_cast<float>(fraction);
        float clamped = rounded;
        if (!(fraction > 0)) clamped = 0;
        else if (1.0f < clamped) clamped = 1;
        auto& output = *static_cast<volatile RangeCurve*>(this);
        output.dirty = 0;
        output.value = math::StoreCalculation32(round(
            round(round(Wide(outputEnd) - outputStart) * clamped) + outputStart));
    });
#else
    // Native 4b0721..2d keeps both differences and the quotient wide.
    const long double fraction =
        (static_cast<long double>(input) - inputStart) /
        (static_cast<long double>(inputEnd) - inputStart);
    // 4b072f stores a float, then compares the still-wide quotient with zero.
    volatile float rounded = static_cast<float>(fraction);
    float clamped = rounded;
    if (!(fraction > Constant(NFS_AT_INT(sharedFloatZero)))) {
        clamped = Constant(NFS_AT_INT(sharedFloatZero));
    } else if (Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) < clamped) {
        clamped = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    auto& output = *static_cast<volatile RangeCurve*>(this);
    output.dirty = 0;
    output.value = static_cast<float>(
        (static_cast<long double>(outputEnd) - outputStart) * clamped + outputStart);
#endif
}

void InitializeRangeCurve(RangeCurve& curve, float a, float b, float c, float d) {
    std::memcpy(&curve.outputStart, &a, 4);
    std::memcpy(&curve.outputEnd, &b, 4);
    std::memcpy(&curve.inputStart, &c, 4);
    std::memcpy(&curve.inputEnd, &d, 4);
    math::WithPrecision([&]<class Real> {
        const auto delta = math::RoundCalculation<Real>(math::Calculation(d) - c);
        if (std::fabs(delta) < 1.e-6f)
            curve.inputEnd = math::StoreCalculation32(math::RoundCalculation<Real>(
                math::Calculation(d) + 1.e-6f));
    });
    std::memcpy(&curve.value, &a, 4);
    curve.input = 0;
}

float RangeCurve::Read() {
    if (dirty != 0) Recalculate();
    return static_cast<volatile RangeCurve*>(this)->value;
}

float RangeCurve::Sample(unsigned inputWord) {
    SetInput(inputWord);
    return static_cast<volatile RangeCurve*>(this)->value;
}

void RangeCurve::SetInput(unsigned inputWord) {
    *reinterpret_cast<volatile RawWord*>(&input) = inputWord;
    Recalculate();
}
}  // namespace nfs::audio
