#include "game/audio/vehicle/pitch_curve.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
namespace nfs::audio {
namespace {
PitchCurveTables current;
template<class Real> math::Calculation Ratio(int steps, const PitchCurveTables& tables) {
    using Wide = math::Calculation;
    const auto round = [](Wide value) { return math::RoundCalculation<Real>(value); };
    const bool below = steps < 0;
    Wide value = 1;
    if (steps >= 1200) {
        unsigned whole = unsigned(steps) / 1200u;
        steps = std::bit_cast<int>(unsigned(steps) - whole * 1200u);
        do value = round(value + value); while (--whole != 0);
    }
    if (steps <= -1200) {
        unsigned whole = (0u - 1200u - unsigned(steps)) / 1200u + 1u;
        steps = std::bit_cast<int>(unsigned(steps) + whole * 1200u);
        do value = round(value + value); while (--whole != 0);
    }
    const int magnitude = below ? -steps : steps;
    const float coarse = tables.semitoneRatio[magnitude / 100];
    const float fine = tables.centRatio[magnitude % 100];
    if (!below) return round(value * round(Wide(fine) * coarse));
    return round(round(round(Wide(1) / coarse) / value) * round(Wide(1) / fine));
}
}
math::Calculation PitchRatio(int steps, const PitchCurveTables& tables) {
    return math::WithPrecision([&]<class Real> { return Ratio<Real>(steps, tables); });
}
int PitchMultiplier(unsigned packedCents, const PitchCurveTables& tables) {
    if ((packedCents & 0x8000u) != 0) packedCents |= 0xffff0000u;
    return math::WithPrecision([&]<class Real> {
        const auto ratio = Ratio<Real>(std::bit_cast<int>(packedCents), tables);
        return math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(ratio * 4096.0f));
    });
}
void BindPitchCurveTables(const PitchCurveTables& tables) { current = tables; }
const PitchCurveTables& CurrentPitchCurveTables() { return current; }
}
