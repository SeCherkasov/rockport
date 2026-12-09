#include "game/render/passes/effect_draw_numeric.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <cstring>

namespace nfs::render {
int EffectBoundsDepth(const float* box, const void* frame, const void* viewProjection,
                      const float& cameraDepth) {
    float bounds[6];
    std::memcpy(bounds, box, sizeof(bounds));
    math::TransformBoundsInPlaceBody(frame, bounds, bounds + 3);
    return math::WithPrecision([&]<class Real>() {
        alignas(16) float center[4]{}, projected[4];
        for (unsigned i = 0; i < 3; ++i) {
            const auto sum = math::RoundCalculation<Real>(math::Calculation(bounds[i+3]) + bounds[i]);
            center[i] = math::StoreCalculation32(math::RoundCalculation<Real>(sum * 0.5));
        }
        math::eMulVector3(projected, viewProjection, center);
        return math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(
            math::Calculation(cameraDepth) - projected[2]));
    });
}

unsigned CompositorBlendColour(bool useView, float amount, float scale, bool grading) {
    return math::WithPrecision([&]<class Real>() {
        const auto round = math::RoundCalculation<Real>;
        const auto level = useView ? round(round(math::Calculation(amount) * scale) * 200)
                                   : round(math::Calculation(grading ? 0.6f : 0.8f) * 255);
        const unsigned grey = static_cast<unsigned>(math::IntegerConversion::ToInt32(level));
        return (((grey << 8 | grey) << 8 | grey) << 8) | grey;
    });
}

float EffectFogLevel(float base, float effect) {
    return math::WithPrecision([&]<class Real>() {
        const auto remaining = math::RoundCalculation<Real>(math::Calculation(1) - effect);
        return math::StoreCalculation32(math::RoundCalculation<Real>(base + remaining));
    });
}
}
