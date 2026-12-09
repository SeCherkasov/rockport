#include "game/video/decoder/inverse_transform.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cstdint>

namespace nfs::video {
namespace {
unsigned ScaleRoot(unsigned value) {
    const auto product = static_cast<std::int64_t>(std::bit_cast<int>(value)) * 0x5a82799a;
    return static_cast<unsigned>(product >> 32) * 2u;
}

template<class Real, unsigned Stride>
void TransformEight(const unsigned* input, unsigned* out) {
    if constexpr (Stride == 9) {
        if (!(input[1] | input[2] | input[3] | input[4] | input[5] | input[6] | input[7])) {
            for (unsigned i = 0; i != 8; ++i) out[i * Stride] = input[0];
            return;
        }
    }
    const unsigned inner = input[3] + input[5], outer = input[7] + input[1];
    const int lower = std::bit_cast<int>(input[5] - input[3]);
    const int upper = std::bit_cast<int>(input[1] - input[7]);
    const Real sum = static_cast<Real>(static_cast<std::int64_t>(upper) + lower);
    const Real turn = sum * std::bit_cast<float>(0x3ec3ef15u);
    const Real left = math::IntegerFloatProduct<Real>(lower, std::bit_cast<float>(0x3f0a8bd4u));
    const Real right = math::IntegerFloatProduct<Real>(upper, std::bit_cast<float>(0x3fa73d75u));
    constexpr float bias = 0x1.8p52f;
    const double biasedFirst = static_cast<double>((left + turn) + Real(bias));
    const double biasedSecond = static_cast<double>((right - turn) + Real(bias));
    const unsigned first = static_cast<unsigned>(std::bit_cast<std::uint64_t>(biasedFirst));
    const unsigned second = static_cast<unsigned>(std::bit_cast<std::uint64_t>(biasedSecond));
    const unsigned odd = ScaleRoot(outer - inner), even = ScaleRoot(input[2] - input[6]);
    const unsigned rise = input[0] - input[4] + even, fall = input[0] - input[4] - even;
    const unsigned total = input[6] + input[2] + even;
    const unsigned head = input[0] + input[4] + total, tail = input[0] + input[4] - total;
    const unsigned lifted = second + inner + outer;
    out[2 * Stride] = fall + first + odd;
    out[5 * Stride] = fall - (first + odd);
    out[3 * Stride] = tail + first;
    out[4 * Stride] = tail - first;
    out[0] = head + lifted;
    out[Stride] = second + odd + rise;
    out[6 * Stride] = rise - (second + odd);
    out[7 * Stride] = head - lifted;
}
}

void InverseTransformBlock(const unsigned (&columns)[8][8], unsigned* destination, unsigned stride) {
    math::WithPrecision([&]<class Real>() {
        unsigned work[72];
        for (unsigned col = 0; col != 8; ++col)
            TransformEight<Real, 9>(columns[col], work + col);
        for (unsigned row = 0; row != 8; ++row)
            TransformEight<Real, 1>(work + 9 * row, destination + stride * row);
    });
}
}
