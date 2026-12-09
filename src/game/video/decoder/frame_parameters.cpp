#include "game/video/decoder/frame_parameters.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cmath>

namespace nfs::video {
namespace {
template<class Real> math::Calculation LoadUnsigned(unsigned value) {
    if (value <= 0x7fffffffu) return value;
    return math::RoundCalculation<Real>(math::Calculation(std::bit_cast<int>(value)) + 0x1p32);
}
}
unsigned EstimateDecoderClock(unsigned cycles, unsigned frequency, unsigned counts) {
    const unsigned mhz = math::WithPrecision([&]<class Real>() {
        const auto first = LoadUnsigned<Real>(cycles), second = LoadUnsigned<Real>(frequency);
        const auto exactProduct = static_cast<unsigned long long>(first) *
                                  static_cast<unsigned long long>(second);
        math::Calculation product;
        if (first == 0x1p32 && second == 0x1p32) product = 0x1p64;
        else if constexpr (std::is_same_v<Real, float>) product = static_cast<float>(exactProduct);
        else product = static_cast<math::Calculation>(exactProduct);
        const auto rate = math::RoundCalculation<Real>(product / LoadUnsigned<Real>(counts));
        return static_cast<unsigned>(math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(rate * 1e-6)));
    });
    const unsigned third = (mhz * 3 + 100) / 200 * 200 / 3;
    const unsigned fifty = (mhz + 25) / 50 * 50;
    auto distance = [mhz](unsigned value) {
        const unsigned difference = value - mhz;
        return (difference >> 31) ? 0u - difference : difference;
    };
    if (distance(fifty) < distance(third)) return fifty;
    return third == 666 ? 667 : third;
}

float MadFrameRate(int rate) {
    return math::WithPrecision([&]<class Real>() {
        const auto denominator = math::IntegerFloatProduct<Real>(rate, std::bit_cast<float>(0x37800080u));
        return static_cast<float>(math::RoundCalculation<Real>(1000 / denominator));
    });
}
float Vp6FrameRate(unsigned rate, unsigned short scale) {
    return math::WithPrecision([&]<class Real>() {
        return static_cast<float>(math::RoundCalculation<Real>(LoadUnsigned<Real>(rate) / scale));
    });
}
unsigned Vp6BudgetLevel(unsigned width, unsigned height, unsigned rate, unsigned percent) {
    return math::WithPrecision([&]<class Real>() -> unsigned {
        const auto root = math::RoundCalculation<Real>(std::sqrt(LoadUnsigned<Real>(width * height)));
        const unsigned budget = rate * percent / 100u;
        const auto fraction = math::RoundCalculation<Real>(root / budget);
        const auto ratio = math::RoundCalculation<Real>(fraction * 100);
        if (ratio > 150) return 0;
        if (ratio > 100) return 8;
        if (ratio > 90) return 4;
        if (ratio > 80) return 5;
        return 6;
    });
}
}
