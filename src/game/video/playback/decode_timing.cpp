#include "game/math/native_exponent.h"
#include "game/video/playback/decode_timing.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cmath>
#include <type_traits>

namespace nfs::video {
namespace {
template<class Real> math::Calculation FramePosition(unsigned ticks, float frameRate) {
    const volatile math::Calculation scaled = math::Calculation(frameRate) * 0x1.0624dep-10f;
    const auto rate = math::RoundCalculation<Real>(scaled);
    if (ticks > 0x7fffffffu) {
        const auto adjusted = math::RoundCalculation<Real>(math::Calculation(std::bit_cast<int>(ticks)) + 0x1p32);
        return math::RoundCalculation<Real>(adjusted * rate);
    }
    if constexpr (std::is_same_v<Real, float>) {
        // The original loads the entire unsigned counter before FMUL. A
        // premature float conversion of ticks changes frames after 2^24.
        if (ticks && std::isfinite(rate) && rate != 0) {
            int exponent;
            const auto fraction = ::nfs::math::NativeFrexp(rate, &exponent);
            const auto significand = static_cast<long long>(::nfs::math::NativeLdexp(fraction, 24));
            const long long product = static_cast<long long>(ticks) * significand;
            const volatile float rounded = static_cast<float>(product);
            return ::nfs::math::NativeLdexp(static_cast<double>(rounded), exponent - 24);
        }
    }
    return math::Calculation(ticks) * rate;
}
}
bool UpdateDecodePosition(unsigned ticks, float frameRate, const volatile unsigned& threshold,
                          float& storedPosition) {
    return math::WithPrecision([&]<class Real>() {
        const auto position = FramePosition<Real>(ticks, frameRate);
        storedPosition = static_cast<float>(position);
        const unsigned word = threshold;
        const auto limit = word <= 0x7fffffffu ? math::Calculation(word)
            : math::RoundCalculation<Real>(math::Calculation(std::bit_cast<int>(word)) + 0x1p32);
        return position > limit;
    });
}
}
