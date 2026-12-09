#include "game/audio/curves/cached_keyframe_rate.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cstdint>
#include <cmath>

namespace nfs::audio {
namespace {
double Payload(double result, double left, double right, bool signallingRight = false) {
    if (!std::isnan(left) || !std::isnan(right)) return result;
    // FLD has already quieted the register operand. A signalling memory
    // operand yields to that quiet NaN; two quiet NaNs retain the larger
    // significand, with positive sign winning equal payloads.
    if (signallingRight) return left;
    const auto a = std::bit_cast<std::uint64_t>(left);
    const auto b = std::bit_cast<std::uint64_t>(right);
    constexpr std::uint64_t magnitude = 0x7fffffffffffffffULL;
    return (a & magnitude) > (b & magnitude) ? left
         : (a & magnitude) < (b & magnitude) ? right
         : std::bit_cast<double>(a < b ? a : b);
}
bool Signalling(float value) {
    const auto bits = std::bit_cast<unsigned>(value) & 0x7fffffffu;
    return bits > 0x7f800000u && bits < 0x7fc00000u;
}
}
void RecomputeCachedKeyframeRate(CachedKeyframeRate& state, const volatile float& updateRate) {
    math::WithPrecision([&]<class Real>() {
        const unsigned index = state.index;
        const auto* keys = static_cast<const volatile KeyframeRatePair*>(state.keyframes);
        // Materialize the arithmetic load before its first observable store.
        // A direct float-to-double-to-float assignment can elide sNaN quieting.
        volatile double loadedValue = keys[index].value;
        const double value = loadedValue;
        static_cast<volatile float&>(state.value) = math::StoreCalculation32(value);
        volatile double loadedPosition = keys[index].position;
        const double position = loadedPosition;
        const float referenceWord = static_cast<volatile float&>(state.reference);
        const double reference = referenceWord;
        const double span = Payload(math::RoundCalculation<Real>(position - reference),
                                    position, reference, Signalling(referenceWord));
        const double quotient = Payload(math::RoundCalculation<Real>(span / value), span, value);
        static_cast<volatile float&>(state.rate) = math::StoreCalculation32(quotient);
        const float updateWord = updateRate;
        const double update = updateWord;
        const double scaled = Payload(math::RoundCalculation<Real>(quotient * update),
                                      quotient, update, Signalling(updateWord));
        static_cast<volatile float&>(state.rate) = math::StoreCalculation32(scaled);
    });
}
}
