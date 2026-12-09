#include "game/render/postprocess/colour_table_pixels.h"
#include "game/math/curves/colour_bezier.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>

namespace nfs::render {
namespace {
template<class Real> double Rounded(double value) { return math::RoundCalculation<Real>(value); }
template<class Real> unsigned Byte(double value) {
    return static_cast<unsigned>(math::IntegerConversion::ToInt32(Rounded<Real>(value * 255))) & 255;
}

template<class Real> double Ease(float value, float strength, float& pivot) {
    if (value <= 0) return 0;
    if (value > 1) return 1;
    if (pivot < 0.1f) pivot = 0.1f;
    const auto round = Rounded<Real>;
    const double factor = round(1 - round(round(1.0 / pivot) * value));
    const float bend = math::StoreCalculation32(round(factor * round(round(1.0 / strength) - 2)));
    if (value < pivot) return round(value / round(double(bend) + 1));
    return round(round(double(bend) - value) / round(double(bend) - 1));
}

template<class Real> unsigned StripChannel(float position, const float* curve) {
    double v = math::ColourBezierAt<Real>(position, curve);
    if (!(v < 1)) v = 1;
    else if (v <= 0) v = 0;
    return Byte<Real>(v);
}
}

unsigned BakeColourStrip(const float* parameters, void* const volatile& texture,
                         const volatile unsigned& count, ColourTableTarget& target, bool submitted) {
    auto* pixels = target.Map(texture);
    math::WithPrecision([&]<class Real>() {
        float position = 0;
        for (unsigned i = 0; i < count; ++i) {
            const auto red = StripChannel<Real>(position, parameters + 4);
            const auto green = StripChannel<Real>(position, parameters + 20);
            const auto blue = StripChannel<Real>(position, parameters + 44);
            pixels[i] = 0xff000000u | (red << 16) | (green << 8) | blue;
            position = math::StoreCalculation32(double(position) + 0.003921568859368563f);
        }
    });
    return target.Unmap(texture, submitted);
}

void BakeColourGrading(ColourTableSettings& state, ColourTableTarget& target) {
    auto* square = target.Map(state.square);
    math::WithPrecision([&]<class Real>() {
        for (int row = 0; row < state.squareSize; ++row) {
            for (int col = 0; col < state.squareSize; ++col) {
                const float span = math::StoreCalculation32(double(state.squareSize) - 1);
                const float x = math::StoreCalculation32(double(col) / span);
                const float y = math::StoreCalculation32(double(row) / span);
                auto response = [&](float v, unsigned channel) {
                    return Ease<Real>(v, std::bit_cast<float>(state.strength[channel]), state.pivot);
                };
                const unsigned r = Byte<Real>(math::StoreCalculation32(response(x, 0)));
                const unsigned g = Byte<Real>(math::StoreCalculation32(response(y, 1)));
                const unsigned b = Byte<Real>(math::StoreCalculation32(response(x, 2)));
                const unsigned a = Byte<Real>(response(y, 3));
                square[col * state.squareSize + row] = a << 24 | r << 16 | g << 8 | b;
            }
        }
    });
    target.Unmap(state.square, false);
    for (unsigned i = 0; i < 4; ++i) state.cachedStrength[i] = state.strength[i];
    auto* ramp = target.Map(state.ramp);
    math::WithPrecision([&]<class Real>() {
        const auto round = Rounded<Real>;
        for (int i = 0; i < state.rampCount; ++i) {
            const double sample = round(double(i) / round(double(state.rampCount) - 1));
            double shaped = sample;
            if (sample <= 0) shaped = 0;
            else if (sample >= 1) shaped = 1;
            else {
                const auto bend = round(round(1.0 / state.bend) - 2);
                shaped = round(sample / round(round(bend * round(1 - sample)) + 1));
            }
            ramp[i] = Byte<Real>(sample) * 0x01010100u | Byte<Real>(shaped);
        }
    });
    target.Unmap(state.ramp, false);
    state.cachedBend = std::bit_cast<unsigned>(state.bend);
}

void RenderColourGrade(ColourGradeFrame& frame, float blend, const volatile unsigned char& direct,
                       ColourGradePasses& passes) {
    frame.blend = blend;
    math::WithPrecision([&]<class Real>() {
        for (unsigned i = 0; i < 5; ++i) {
            const double diff = Rounded<Real>(double(frame.high[i]) - frame.low[i]);
            const float value = math::StoreCalculation32(Rounded<Real>(Rounded<Real>(diff * blend) + frame.low[i]));
            if (i < 4) frame.tables.strength[i] = std::bit_cast<unsigned>(value);
            else frame.scale = value;
        }
    });
    auto& tables = frame.tables;
    if (!frame.pivotInitialized) {
        frame.cachedPivot = std::bit_cast<unsigned>(tables.pivot);
        frame.pivotInitialized = true;
    }
    bool same = frame.tablesReady && std::bit_cast<float>(frame.cachedPivot) == tables.pivot
                                  && std::bit_cast<float>(tables.cachedBend) == tables.bend;
    for (unsigned i = 0; i < 4; ++i)
        same &= std::bit_cast<float>(tables.strength[i]) == std::bit_cast<float>(tables.cachedStrength[i]);
    if (!same) {
        frame.cachedPivot = std::bit_cast<unsigned>(tables.pivot);
        BakeColourGrading(tables, passes);
        frame.tablesReady = true;
    }
    passes.SetColourMask(15);
    const bool display = direct;
    const int previous = frame.current;
    const int next = std::bit_cast<int>(static_cast<unsigned>(previous) + 1) % 2;
    const bool split = passes.Split();
    passes.Draw(next, previous, 0);
    if (!split) {
        passes.Draw(frame.current, next, 1);
        if (display) passes.DrawToDisplay(frame.current, 2);
        else passes.Draw(next, frame.current, 2);
    } else if (display) passes.DrawToDisplay(next, 1);
    else passes.Draw(frame.current, next, 1);
    if (display) frame.current = -1;
    else if (!split) frame.current = next;
}
} // namespace nfs::render
