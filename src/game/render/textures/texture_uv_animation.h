#pragma once
#include "game/render/resources/texture_archive.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"

namespace nfs::render {
// TextureInfo +52/+58..60, published by 6C68B0 through 6BC660/6BC6A0.
// The signed remainder is intentional; a negative scroll stays negative.
inline std::array<float, 4> SampleTextureUvOffset(const TextureUvAnimation& animation,
                                               int worldClockTicks) {
    std::array<float, 4> result{};
    if (animation.kind == 0) return result;
    if (animation.kind == 3) {
        for (unsigned axis = 0; axis < 2; ++axis)
            result[axis] = float(animation.offset[axis]) * -.0009765625f;
        return result;
    }
    math::WithPrecision([&]<class Real> {
        const auto round = [](math::Calculation value) { return math::RoundCalculation<Real>(value); };
        const float elapsed = math::StoreCalculation32(math::IntegerFloatProduct<Real>(worldClockTicks, .00025f));
        const float period = float(animation.period) * .00390625f;
        for (unsigned axis = 0; axis < 2; ++axis) {
            const float scale = float(animation.speed[axis]) * .0009765625f;
            const auto phase = animation.kind == 2
                ? math::IntegerFloatProduct<Real>(math::IntegerConversion::ToInt32(
                    round(math::Calculation(elapsed) / period)), scale)
                : round(math::Calculation(elapsed) * scale);
            result[axis] = math::StoreCalculation32(round(phase - math::IntegerConversion::ToInt32(phase)));
        }
    });
    return result;
}
}
