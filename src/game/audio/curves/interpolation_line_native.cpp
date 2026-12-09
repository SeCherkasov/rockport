#if defined(__x86_64__)
#include "game/audio/curves/interpolation_line.h"
#include "game/audio/curves/gain_curve.h"
#include "game/math/calculation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
namespace nfs::audio {
namespace {
float Float(unsigned word) { return __builtin_bit_cast(float, word); }
constexpr float kMilliseconds = __builtin_bit_cast(float, 0x3a83126fu);
constexpr float kMinimum = __builtin_bit_cast(float, 0x3c23d70au);
constexpr float kSigned16Scale = __builtin_bit_cast(float, 0x38000100u);
}
InterpolationLine* InterpolationLine::Reset() {
    value = elapsed = from = to = duration = 0.0f;
    shape = 0;
    complete = 1;
    return this;
}
void InterpolationLine::Destroy(InterpolationLine*) {}
void InterpolationLine::Initialize(unsigned firstWord, unsigned secondWord,
                                    int milliseconds, unsigned shapeWord) {
    nfs::math::WithPrecision([&]<class Real>() {
        const auto seconds = nfs::math::IntegerFloatProduct<Real>(milliseconds, kMilliseconds);
        duration = static_cast<float>(seconds);
        if (seconds <= Real(0)) duration = kMinimum;
    });
    to = Float(secondWord);
    from = Float(firstWord);
    shape = __builtin_bit_cast(int, shapeWord);
    complete = 0;
    value = Float(firstWord);
    elapsed = 0;
}
void InterpolationLine::Rewind() {
    elapsed = 0;
    complete = 0;
    value = from;
}
void InterpolationLine::Advance(unsigned stepWord) {
    if (complete) return;
    nfs::math::WithPrecision([&]<class Real>() {
        using Wide = nfs::math::Calculation;
        const auto round = [](Wide value) { return nfs::math::RoundCalculation<Real>(value); };
        const auto store = [](Wide value) { return nfs::math::StoreCalculation32(value); };
        const Wide moved = round(Wide(Float(stepWord)) + Wide(elapsed));
        const float length = duration;
        elapsed = store(moved);
        if (moved > Wide(length)) {
            value = to;
            complete = 1;
            return;
        }
        const float source = from, target = to;
        if (shape == 1) {
            const Wide part = round(moved / Wide(length));
            const Wide span = round(Wide(target) - Wide(source));
            value = store(round(round(round(span * part) * part) + Wide(source)));
        } else if (shape == 2) {
            const Wide part = round(round(Wide(1) / Wide(length)) * moved);
            const Wide back = round(part - Wide(1));
            const Wide shaped = round(Wide(1) - round(back * back));
            const Wide span = round(Wide(target) - Wide(source));
            value = store(round(round(shaped * span) + Wide(source)));
        } else if (shape == 5) {
            const float span = store(round(Wide(target) - Wide(source)));
            const Wide part = round(moved / Wide(length));
            int index = nfs::math::IntegerConversion::ToInt32(round(part * Wide(32767)));
            if (index <= 0) index = 0;
            else if (index > 32767) index = 32767;
            const int sampled = SampleGainCurve(3, index, 0);
            const Wide scaled = nfs::math::IntegerFloatProduct<Real>(sampled, kSigned16Scale);
            value = store(round(round(scaled * Wide(span)) + Wide(from)));
        } else {
            const Wide part = round(moved / Wide(length));
            const Wide span = round(Wide(target) - Wide(source));
            value = store(round(round(span * part) + Wide(source)));
        }
    });
}
void InterpolationLine::AdvanceTo(unsigned step, unsigned target) {
    to = Float(target);
    Advance(step);
    if (complete) value = Float(target);
}
}
#endif
