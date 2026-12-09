#if defined(__x86_64__)
#include "game/render/passes/native_postprocess_pass.h"
#include "game/render/passes/fullscreen_pass_renderer.h"
#include "game/math/calculation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/f32_nan_selection.h"
#include <bit>

namespace nfs::render {
namespace {
void Corners(PostprocessVertex (&quad)[4], unsigned colour) {
    for (unsigned i = 0; i < 4; ++i) {
        quad[i].x = i == 0 || i == 3 ? -1.0f : 1.0f;
        quad[i].y = i < 2 ? 1.0f : -1.0f;
        quad[i].z = 0;
        quad[i].colour = colour;
    }
}
template<class Real>
void Coordinates(PostprocessVertex (&quad)[4], unsigned layer,
                 Real nearU, Real nearV, Real farU, Real farV) {
    quad[0].uv[layer * 2] = static_cast<float>(nearU);
    quad[0].uv[layer * 2 + 1] = static_cast<float>(nearV);
    quad[1].uv[layer * 2] = static_cast<float>(farU);
    quad[1].uv[layer * 2 + 1] = static_cast<float>(nearV);
    quad[2].uv[layer * 2] = static_cast<float>(farU);
    quad[2].uv[layer * 2 + 1] = static_cast<float>(farV);
    quad[3].uv[layer * 2] = static_cast<float>(nearU);
    quad[3].uv[layer * 2 + 1] = static_cast<float>(farV);
}
template<class Real, class Width, class Height>
void HalfPixelQuad(PostprocessVertex (&quad)[4], Width width, Height height) {
    volatile float stepU = static_cast<float>(Real(-0.5f) / Real(width));
    volatile float stepV = static_cast<float>(Real(-0.5f) / Real(height));
    for (unsigned layer = 0; layer < 4; ++layer)
        Coordinates(quad, layer, -Real(stepU), -Real(stepV),
                    Real(1) - Real(stepU), Real(1) - Real(stepV));
}
}
long RenderFullscreenPass(const PostprocessPassState& state, PostprocessPassSink& sink,
    void* target, void* texture, unsigned mode, unsigned blend, unsigned source,
    unsigned destination, unsigned pass) {
    PostprocessVertex quad[4];
    Corners(quad, 0xff7f7f7fu);
    math::WithPrecision([&]<class Real>() {
        HalfPixelQuad<Real>(quad, state.displayWidth, state.displayHeight);
    });
    sink.Begin({target, mode, pass, blend, source, destination, target != nullptr, true, false});
    sink.Texture(16, texture);
    if (mode == 0xd) {
        sink.Texture(45, state.gradeSquare);
        sink.Texture(67, state.gradeRamp);
        float vector[4];
        math::WithPrecision([&]<class Real>() {
            for (unsigned i = 0; i < 3; ++i)
                vector[i] = math::StoreCalculation32(math::RoundCalculation<Real>(
                    double(state.gradeColour[i]) * double(state.gradeScale)));
        });
        vector[3] = std::bit_cast<float>(state.gradeW);
        sink.Scalar(PostprocessParameter::GradeLevel, state.gradeLevel);
        sink.Scalar(PostprocessParameter::GradeFixed, 0x3ecccccdu);
        sink.Vectors(PostprocessParameter::GradeVector, vector, 1);
    } else if (mode == 0) sink.Identity();
    struct Vertex { float x, y, z; unsigned colour; float u, v; } packed[4];
    static_assert(sizeof(Vertex) == 24);
    for (unsigned i = 0; i < 4; ++i)
        packed[i] = {quad[i].x, quad[i].y, quad[i].z, quad[i].colour, quad[i].uv[0], quad[i].uv[1]};
    sink.Submit(packed, 4, sizeof(Vertex));
    return sink.End();
}
long RenderTapPass(const PostprocessPassState& state, PostprocessPassSink& sink,
    void* target, void* texture, int count, const FullscreenTap* taps, int mode) {
    const auto extent = sink.SurfaceSize(target);
    PostprocessVertex quad[4];
    Corners(quad, 0xffffffffu);
    math::WithPrecision([&]<class Real>() { HalfPixelQuad<Real>(quad, extent.width, extent.height); });
    sink.SampleCount(11, state.reducedSamples ? 8 : 15);
    const unsigned shader = mode == 1 ? 12 : 11;
    const unsigned pass = mode == 1 ? 0 : mode == 2 ? 4 : mode == 3 ? 5 : unsigned(count) - 1;
    sink.Begin({target, shader, pass, 0, 5, 6, true, false, true});
    const auto sourceSize = sink.TextureSize(texture);
    float weights[4][4];
    math::WithPrecision([&]<class Real>() {
        volatile float texelU = static_cast<float>(Real(1) / Real(sourceSize.width));
        volatile float texelV = static_cast<float>(Real(1) / Real(sourceSize.height));
        for (int tap = 0; tap < count; ++tap) {
            sink.Texture(31 + tap, texture);
            const double du = math::RoundCalculation<Real>(double(texelU) * double(taps[tap].offsetU));
            const double dv = math::RoundCalculation<Real>(double(texelV) * double(taps[tap].offsetV));
            for (unsigned c = 0; c < 4; ++c) weights[tap][c] = taps[tap].weight;
            for (auto& vertex : quad) {
                vertex.uv[tap * 2] = math::StoreCalculation32(math::RoundCalculation<Real>(
                    du + double(vertex.uv[tap * 2])));
                vertex.uv[tap * 2 + 1] = math::StoreCalculation32(math::RoundCalculation<Real>(
                    dv + double(vertex.uv[tap * 2 + 1])));
            }
        }
    });
    for (int tap = count; tap < 4; ++tap) {
        sink.Texture(31 + tap, nullptr);
        for (float& c : weights[tap]) c = 0;
    }
    sink.Vectors(PostprocessParameter::Weights, &weights[0][0], 4);
    if (shader == 12) {
        static constexpr float half[4] = {0.5f, 0.5f, 0.5f, 0.5f};
        sink.Vectors(PostprocessParameter::TapVector, half, 1);
        float level;
        math::WithPrecision([&]<class Real>() {
            const auto round = math::RoundCalculation<Real>;
            bool upper = true;
            if (state.fading) {
                const auto remaining = round(math::Calculation(1) - state.fade);
                const auto scale = round(round(math::Calculation(0.2f) * state.sourceLevel) + math::Calculation(0.3f));
                auto result = round(remaining * scale);
                // FMULP selects between two already quieted register NaNs.
                // Both payloads originated in binary32 owner fields.
                if (remaining != remaining && scale != scale) {
                    const auto a = std::bit_cast<unsigned>(static_cast<float>(remaining));
                    const auto b = std::bit_cast<unsigned>(static_cast<float>(scale));
                    const auto answer = std::bit_cast<unsigned>(static_cast<float>(result));
                    result = std::bit_cast<float>(math::SelectLoadedFloatNaN(a, b, answer));
                }
                level = math::StoreCalculation32(result);
                if (result < 0) { level = 0; upper = false; }
            } else {
                level = math::StoreCalculation32(round(
                    round(math::Calculation(0.5f) * state.sourceLevel) + math::Calculation(0.35f)));
            }
            if (upper && level > 1) level = 1;
        });
        sink.Scalar(PostprocessParameter::TapLevel, std::bit_cast<unsigned>(level));
    }
    sink.Submit(quad, 4, sizeof(PostprocessVertex));
    return sink.End();
}
long RenderFourTapPass(PostprocessPassSink& sink, void* target, void* texture,
    int count, const float* vector, const float* rectangle) {
    sink.SurfaceSize(target);
    PostprocessVertex quad[4];
    Corners(quad, 0xffffffffu);
    math::WithPrecision([&]<class Real>() {
        Coordinates(quad, 0, Real(rectangle[0]) * Real(0), Real(rectangle[1]) * Real(0),
                    Real(1) - Real(rectangle[2]) * Real(0), Real(1) - Real(rectangle[3]) * Real(0));
        Coordinates(quad, 1, -Real(rectangle[0]), -Real(rectangle[1]),
                    Real(1) - Real(rectangle[2]), Real(1) - Real(rectangle[3]));
        Coordinates(quad, 2, Real(rectangle[0]) * Real(-2), Real(rectangle[1]) * Real(-2),
                    Real(1) - (Real(rectangle[2]) + Real(rectangle[2])),
                    Real(1) - (Real(rectangle[3]) + Real(rectangle[3])));
        Coordinates(quad, 3, Real(rectangle[0]) * Real(-3), Real(rectangle[1]) * Real(-3),
                    Real(1) - Real(rectangle[2]) * Real(3), Real(1) - Real(rectangle[3]) * Real(3));
    });
    sink.Begin({target, 11, unsigned(count) - 1, 0, 5, 6, true, true, true});
    sink.SampleCount(11, 15);
    float weights[4][4];
    for (int tap = 0; tap < count; ++tap) {
        sink.Texture(31 + tap, texture);
        for (unsigned c = 0; c < 4; ++c) weights[tap][c] = vector[c];
    }
    for (int tap = count; tap < 4; ++tap) {
        sink.Texture(31 + tap, nullptr);
        for (float& c : weights[tap]) c = 0;
    }
    sink.Vectors(PostprocessParameter::Weights, &weights[0][0], 4);
    sink.Submit(quad, 4, sizeof(PostprocessVertex));
    return sink.End();
}
long RenderPanelPass(const PostprocessPassState& state, PostprocessPassSink& sink,
    void* target, int mode, void* const* textures, const unsigned* tints,
    unsigned blend, unsigned source, unsigned destination, unsigned vertexWord) {
    const auto extent = sink.SurfaceSize(target);
    PostprocessVertex quad[4];
    Corners(quad, vertexWord);
    math::WithPrecision([&]<class Real>() { HalfPixelQuad<Real>(quad, extent.width, extent.height); });
    const bool special = mode == 5;
    const int count = special ? 2 : mode;
    sink.Begin({target, special ? 5u : 11u, special ? 0u : unsigned(mode) - 1,
                blend, source, destination, state.panelClearsDepth, true, true});
    sink.SampleCount(11, 15);
    float weights[4][4];
    math::WithPrecision([&]<class Real>() {
        constexpr float scale = std::bit_cast<float>(0x3b808081u);
        for (int tap = 0; tap < count; ++tap) {
            sink.Texture(31 + tap, textures[tap]);
            for (unsigned c = 0; c < 4; ++c)
                weights[tap][c] = static_cast<float>(Real((tints[tap] >> (c * 8)) & 255) * Real(scale));
        }
    });
    if (!special) {
        for (int tap = count; tap < 4; ++tap) {
            sink.Texture(31 + tap, nullptr);
            for (float& c : weights[tap]) c = 0;
        }
        sink.Vectors(PostprocessParameter::Weights, &weights[0][0], 4);
    }
    sink.Submit(quad, 4, sizeof(PostprocessVertex));
    return sink.End();
}
} // namespace nfs::render
#endif
