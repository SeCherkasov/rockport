#if defined(__x86_64__)
#include "game/audio/mixer/linear_sample_resampler.h"
#include "game/audio/mixer/cubic_sample_resampler.h"
#include "game/math/calculation.h"
#include <cstdint>

namespace nfs::audio {
namespace {
struct Position {
    unsigned index;
    unsigned fraction;
    void Advance(unsigned whole, unsigned fractionStep) {
        const std::uint64_t next = std::uint64_t(fraction) + fractionStep;
        fraction = static_cast<unsigned>(next);
        index += whole + static_cast<unsigned>(next >> 32);
    }
};
template<class Real> float Linear(const float* p, unsigned phase) {
    const Real slope = Real(p[1]) - Real(p[0]);
    // FILD supplies the complete phase word before the product is rounded.
    const Real product = static_cast<Real>(static_cast<double>(slope) * static_cast<double>(phase));
    const Real weighted = product * Real(0x1p-32f);
    return static_cast<float>(weighted + Real(p[0]));
}
template<class Real> float Cubic(const float* p, Real t) {
    const Real square = t * t;
    Real a = (Real(p[0]) - Real(p[1])) * Real(3);
    a = a - Real(p[-1]);
    a = a + Real(p[2]);
    const Real cubic = (a * Real(.5)) * (square * t);
    const Real next = p[1];
    Real b = (next + next) + Real(p[-1]);
    Real other = Real(p[0]) * Real(5);
    other = other + Real(p[2]);
    b = (b - other * Real(.5)) * square;
    const Real sum = cubic + b;
    const Real linear = ((Real(p[1]) - Real(p[-1])) * Real(.5)) * t;
    return static_cast<float>((sum + linear) + Real(p[0]));
}
float CubicVector(const float* p, float t) {
    float a = (p[0] - p[1]) * 3.0f;
    a = a - p[-1];
    a = a + p[2];
    a = a * .5f;
    float b = 2.0f * p[1];
    b = b + p[-1];
    float other = 5.0f * p[0];
    other = other + p[2];
    other = other * .5f;
    b = b - other;
    float c = (p[1] - p[-1]) * .5f;
    c = c * t;
    t = t * t;
    b = b * t;
    t = t * t;
    a = a * t;
    c = c + b;
    return (p[0] + a) + c;
}
}
void LinearSampleResampler::Scalar(int count, const float* source, float* destination,
        int* index, unsigned* fraction, int stepWhole, unsigned stepFraction) {
    Position cursor{__builtin_bit_cast(unsigned, *index), *fraction};
    nfs::math::WithPrecision([&]<class Real>() {
        for (int i = 0; i < count; ++i) {
            const float value = Linear<Real>(source + __builtin_bit_cast(int, cursor.index), cursor.fraction);
            cursor.Advance(__builtin_bit_cast(unsigned, stepWhole), stepFraction);
            destination[i] = value;
        }
    });
    *fraction = cursor.fraction;
    *index = __builtin_bit_cast(int, cursor.index);
}
void LinearSampleResampler::Vector(int count, const float* source, float* destination,
        int* index, unsigned* fraction, int stepWhole, unsigned stepFraction) {
    Position cursor{__builtin_bit_cast(unsigned, *index), *fraction};
    for (int at = 0; at < count;) {
        const int lanes = count - at >= 8 ? 8 : 1;
        float left[8], right[8], phase[8];
        for (int lane = 0; lane < lanes; ++lane) {
            const float* p = source + __builtin_bit_cast(int, cursor.index);
            cursor.fraction >>= 1;
            right[lane] = p[1];
            left[lane] = p[0];
            phase[lane] = static_cast<float>(cursor.fraction) * 0x1p-31f;
            cursor.fraction <<= 1;
            cursor.Advance(__builtin_bit_cast(unsigned, stepWhole), stepFraction);
        }
        for (int lane = 0; lane < lanes; ++lane) destination[at + lane] = (right[lane] - left[lane]) * phase[lane] + left[lane];
        at += lanes;
    }
    *fraction = cursor.fraction;
    *index = __builtin_bit_cast(int, cursor.index);
}
void CubicSampleResampler::Scalar(int count, const float* source, float* destination,
        int* index, unsigned* fraction, unsigned stepWhole, unsigned stepFraction) {
    volatile unsigned& phase = *fraction;
    phase = phase >> 16;
    const unsigned rate = (stepWhole << 16) | (stepFraction >> 16);
    nfs::math::WithPrecision([&]<class Real>() {
        for (int i = 0; i < count; ++i) {
            const Real t = Real(phase) * Real(__builtin_bit_cast(float, 0x377ffc9cu));
            destination[i] = Cubic<Real>(source + *index, t);
            phase = phase + rate;
            *index = __builtin_bit_cast(int, __builtin_bit_cast(unsigned, *index) + (phase >> 16));
            phase = phase & 65535;
        }
    });
    *fraction = phase << 16;
}
void CubicSampleResampler::Vector(int count, const float* source, float* destination,
        int* index, unsigned* fraction, unsigned stepWhole, unsigned stepFraction) {
    Position cursor{__builtin_bit_cast(unsigned, *index), *fraction};
    for (int at = 0; at < count;) {
        const int lanes = count - at >= 4 ? 4 : 1;
        float samples[4][4], phase[4];
        for (int lane = 0; lane < lanes; ++lane) {
            const float* p = source + __builtin_bit_cast(int, cursor.index);
            cursor.fraction >>= 1;
            samples[lane][0] = p[-1];
            samples[lane][1] = p[0];
            samples[lane][2] = p[1];
            samples[lane][3] = p[2];
            phase[lane] = static_cast<float>(cursor.fraction) * 0x1p-31f;
            cursor.fraction <<= 1;
            cursor.Advance(stepWhole, stepFraction);
        }
        for (int lane = 0; lane < lanes; ++lane) destination[at + lane] = CubicVector(samples[lane] + 1, phase[lane]);
        at += lanes;
    }
    *fraction = cursor.fraction;
    *index = __builtin_bit_cast(int, cursor.index);
}
}

#endif
