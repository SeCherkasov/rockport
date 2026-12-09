#include "game/race/events/route_math.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cstring>
namespace nfs::race {
using math::Calculation;
using math::IntegerFloatProduct;
using math::RoundCalculation;
using math::StoreCalculation32;
float RouteStraightSquare(const float* start, const float* goal) {
    return math::WithPrecision([&]<class Real>() {
        const Calculation x = RoundCalculation<Real>(Calculation(start[0]) - Calculation(goal[0]));
        const Calculation y = RoundCalculation<Real>(Calculation(start[1]) - Calculation(goal[1]));
        const Calculation z = RoundCalculation<Real>(Calculation(start[2]) - Calculation(goal[2]));
        const Calculation xz =
            RoundCalculation<Real>(RoundCalculation<Real>(x * x) + RoundCalculation<Real>(z * z));
        return StoreCalculation32(RoundCalculation<Real>(xz + RoundCalculation<Real>(y * y)));
    });
}
float RouteStoredSum(float a, float b) {
    return math::WithPrecision([&]<class Real>() {
        return StoreCalculation32(RoundCalculation<Real>(Calculation(a) + Calculation(b)));
    });
}
float RouteStoredDifference(float a, float b) {
    return math::WithPrecision([&]<class Real>() {
        return StoreCalculation32(RoundCalculation<Real>(Calculation(a) - Calculation(b)));
    });
}
float RouteSpan(int words, float scale) {
    return math::WithPrecision(
        [&]<class Real>() { return StoreCalculation32(IntegerFloatProduct<Real>(words, scale)); });
}
float RouteStep(float position, float span, float one, float floor) {
    return math::WithPrecision([&]<class Real>() {
        const Calculation step = RoundCalculation<Real>(
            RoundCalculation<Real>(Calculation(one) - Calculation(position)) * Calculation(span));
        return Calculation(floor) > step ? floor : StoreCalculation32(step);
    });
}
Calculation RouteAddWeight(Calculation sum, int weight, float scale) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        return RoundCalculation<Real>(sum + IntegerFloatProduct<Real>(weight, scale));
    });
}
bool RouteWeightScale(Calculation sum, float gap, float factor, int& result) {
    return math::WithPrecision([&]<class Real>() {
        if (!(sum > 0))
            return false;
        const Calculation quotient =
            RoundCalculation<Real>(RoundCalculation<Real>(Calculation(gap) + sum) / sum);
        const Calculation value = RoundCalculation<Real>(quotient * Calculation(factor));
        result = math::IntegerConversion::ToInt32(value) >> 8;
        return true;
    });
}
float RouteRaceTotal(int additionalLaps, float first, float last) {
    return math::WithPrecision([&]<class Real>() {
        return StoreCalculation32(
            RoundCalculation<Real>(IntegerFloatProduct<Real>(additionalLaps, first) + Calculation(last)));
    });
}
void RemapRoutePosition(const void* source, void* output) {
    const auto* bytes = static_cast<const unsigned char*>(source);
    using Word = unsigned __attribute__((may_alias, aligned(1)));
    const auto* words = reinterpret_cast<const volatile Word*>(bytes);
    unsigned first, third;
    float middle = std::bit_cast<float>(static_cast<unsigned>(words[1]));
    // Loading through Calculation preserves the x87 quieting of an sNaN.
    volatile Calculation loaded = middle;
    third = words[2];
    first = words[0];
    middle = StoreCalculation32(-loaded);
    auto* out = static_cast<unsigned char*>(output);
    std::memcpy(out, &middle, 4);
    std::memcpy(out + 4, &third, 4);
    std::memcpy(out + 8, &first, 4);
}
float RouteHeadingTurns(float bias, float rotation, float scale) {
    return math::WithPrecision([&]<class Real>() {
        const Calculation sum = RoundCalculation<Real>(Calculation(bias) + Calculation(rotation));
        return StoreCalculation32(RoundCalculation<Real>(sum * Calculation(scale)));
    });
}
} // namespace nfs::race
