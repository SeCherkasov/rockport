#include "game/render/postprocess/screen_effect_geometry.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>

namespace nfs::render {
void RenderRainDrops(RainDropPass& pass) {
    math::WithPrecision([&]<class Real>() {
        auto round = [](double value) { return math::RoundCalculation<Real>(value); };
        const auto store = math::StoreCalculation32;
        for (int i = 0; i < pass.Count(); ++i) {
            const RainDropRecord drop = pass.Record(i);
            const float fade = store(round(double(drop.elapsed) / drop.duration));
            pass.SetFade(store(round(double(fade) * 3)));
            const float left = store(round(round(double(drop.x) + drop.x) - 1));
            const float top = store(round(1 - round(double(drop.y) + drop.y)));
            const double span = round(double(drop.size) * 0.12f);
            const double shift = round(0.25 * span);
            float center[] = {store(round(double(drop.x) - shift)),store(round(shift + drop.y)),
                              store(span), store(-span)};
            pass.SetLocalCenter(center);
            const float extent = store(span);
            const float right = store(round(round(double(extent) * round(0.5 / pass.Aspect())) + left));
            const float bottom = store(round(round(double(extent) * 0.5) + top));
            const RainVertex quad[4] = {{left,top,0,~0u,0,0},{right,top,0,~0u,1,0},
                                         {left,bottom,0,~0u,0,1},{right,bottom,0,~0u,1,1}};
            pass.Draw(quad);
        }
    });
}

void CenterBlurRectangle(ScreenRectangle& rect) {
    rect.x = math::StoreCalculation32(double(rect.x) - double(rect.width) * 0.5);
    rect.y = math::StoreCalculation32(double(rect.y) - double(rect.height) * 0.5);
}
void BuildBlurRectangle(const ScreenRectangle& rect, float scaleU, float scaleV, ScreenQuad& quad) {
    math::WithPrecision([&]<class Real>() {
        const double right = math::RoundCalculation<Real>(double(rect.x) + rect.width);
        const double bottom = math::RoundCalculation<Real>(double(rect.y) + rect.height);
        for (unsigned i = 0; i < 4; ++i) {
            const double x = i == 1 || i == 2 ? right : rect.x;
            const double y = i >= 2 ? bottom : rect.y;
            quad.position[i][0] = math::StoreCalculation32(x);
            quad.position[i][1] = math::StoreCalculation32(y);
            quad.position[i][2] = 0;
            quad.uv[i][0] = math::StoreCalculation32(x * scaleU);
            quad.uv[i][1] = math::StoreCalculation32(y * scaleV);
            quad.colour[i] = ~0u;
        }
    });
}

void SetBlurSurfaceQuad(const ScreenRectangle& centered, float scaleU, float scaleV, FrontendQuadShape& shape) {
    ScreenQuad quad;
    BuildBlurRectangle(centered, scaleU, scaleV, quad);
    for (unsigned i = 0; i < 4; ++i) {
        for (unsigned j = 0; j < 3; ++j) shape.position[i][j] = quad.position[i][j];
        for (unsigned j = 0; j < 2; ++j) shape.uv[0][i][j] = quad.uv[i][j];
        shape.colour[i] = quad.colour[i];
    }
}

unsigned TreatmentColour(const float* channels, float mix, float level, float& retained) {
    return math::WithPrecision([&]<class Real>() {
        auto round = [](double value) { return math::RoundCalculation<Real>(value); };
        constexpr float weights[] = {std::bit_cast<float>(0x3eaaa64cu), std::bit_cast<float>(0x3eaab368u),
                                     std::bit_cast<float>(0x3eaa7efau)};
        const double first = round(double(channels[0]) * weights[0]);
        const double pair = round(first + round(double(channels[1]) * weights[1]));
        const double mean = round(pair + round(double(channels[2]) * weights[2]));
        retained = math::StoreCalculation32(1 - double(mix));
        const double bias = round(mean * mix), gain = round(double(level) * 255);
        unsigned colour = 0;
        for (unsigned i = 0; i < 3; ++i) {
            const double value = round(round(round(double(retained) * channels[i]) + bias) * gain);
            colour = (colour << 8) | (math::IntegerConversion::ToInt32(value) & 255u);
        }
        return colour;
    });
}
}
