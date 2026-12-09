#include "game/world/weather/rain_drop_state.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"

namespace nfs::world {
void SeedRainDropList(RainDropList& list, unsigned& seed) {
    list.count = 0;
    math::WithPrecision([&]<class Real>() {
        for (unsigned i = 0; i < 20; ++i) {
            auto& drop = list.drops[i];
            drop.x = drop.y = drop.elapsed = 0;
            const auto life = math::RandomScaledFrom_45d9e0(5, &seed);
            drop.duration = math::StoreCalculation32(math::RoundCalculation<Real>(life + 0.3f));
            const auto speed = math::RandomScaledFrom_45d9e0(0.1f, &seed);
            drop.velocity = math::StoreCalculation32(math::RoundCalculation<Real>(speed + 0.02));
            drop.size = math::StoreCalculation32(math::RandomScaledFrom_45d9e0(1, &seed));
            drop.tag = i & 3;
        }
    });
}

void SetRainFraction(RainDriftState& state, float fraction) {
    state.fraction = fraction;
    math::WithPrecision([&]<class Real>() {
        const auto distance = math::RoundCalculation<Real>(math::Calculation(1) - fraction);
        state.angles[1] = math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(distance * 350));
        state.baseAngle = std::bit_cast<int>(350u - unsigned(state.angles[1]));
        state.factors[1] = math::StoreCalculation32(math::Calculation(1) - state.factors[0]);
    });
}
void StoreRainDrift(RainDriftState& state, unsigned slot, float factor) {
    math::WithPrecision([&]<class Real>() {
        auto angle = math::Calculation(state.baseAngle);
        if (state.baseAngle < 0) angle = math::RoundCalculation<Real>(angle + 0x1p32);
        state.factors[slot] = factor;
        state.angles[slot] = math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(angle * factor));
    });
}
}
