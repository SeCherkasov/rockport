#include "game/frontend/viewport_metrics.h"
#include "game/math/calculation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/geometry/legacy_geometry.h"
#include <bit>
#include <cstring>

namespace nfs::frontend {
unsigned ViewportMetrics::Width() const { const unsigned value = width; return value ? value : 640u; }
unsigned ViewportMetrics::Height() const { const unsigned value = height; return value ? value : 480u; }
namespace {
template<class F> struct Scale {
    using W = math::Calculation;
    static W R(W value) { return math::RoundCalculation<F>(value); }
    static W Aspect(const ViewportMetrics& view) { return math::StoreCalculation32(R(W(math::StoreCalculation32(W(view.Width()))) / W(math::StoreCalculation32(W(view.Height()))))); }
    static W Hud(const ViewportMetrics& view) {
        const W inverse = R(W(1) / W(math::StoreCalculation32(W(view.Width()))));
        const W height = R(W(math::StoreCalculation32(W(view.Height()))) / W(480));
        return math::StoreCalculation32(R(R(inverse * height) * W(2)));
    }
    static W Half(const ViewportMetrics& view) { return math::StoreCalculation32(R(W(640) / R(W(640) * Hud(view)))); }
};
template<class Operation> float Metric(Operation operation) {
    return math::WithPrecision([&]<class F> { return math::StoreCalculation32(operation.template operator()<Scale<F>>()); });
}
template<class F> math::Calculation Across(const FrontendCursorValues& view) {
    const float bias = view.viewport.HudHalfWidth();
    return math::RoundCalculation<F>(math::Calculation(view.cursor.x) - bias);
}
template<class F> math::Calculation Down(const FrontendCursorValues& view) {
    return math::RoundCalculation<F>(math::Calculation(view.cursor.y) - view.halfHeight);
}
void Store(float* output, float value) { std::memcpy(output, &value, 4); }
}
float ViewportMetrics::Aspect() const { return Metric([&]<class S> { return S::Aspect(*this); }); }
float ViewportMetrics::AutosculptWidth() const { return Metric([&]<class S> { return S::R(480 * S::Aspect(*this)); }); }
float ViewportMetrics::ArrestBlurScaleX() const {
    return Metric([&]<class S> { return S::R(S::R(math::Calculation(1) / 640) * S::R(S::R(math::Calculation(4) / 3) / S::Aspect(*this))); });
}
float ViewportMetrics::HudScaleX() const { return Metric([&]<class S> { return S::Hud(*this); }); }
float ViewportMetrics::HudHalfWidth() const { return Metric([&]<class S> { return S::Half(*this); }); }
float ViewportMetrics::HudOffset() const { return Metric([&]<class S> { return S::R(S::Half(*this) - 320); }); }
float ViewportMetrics::FrontEndScale() const {
    return Metric([&]<class S> { auto value = S::R(S::Aspect(*this) / S::R(math::Calculation(4) / 3)); return value < 1 ? value : 1; });
}
float ViewportMetrics::MovieScale() const {
    return Metric([&]<class S> { auto value = S::R(S::Aspect(*this) / S::R(math::Calculation(16) / 9)); return value < 1 ? value : 1; });
}
float ViewportMetrics::HorizontalProjectionScale() const {
    // The i686 compiler retains this decimal literal in the expression's
    // excess precision; narrowing it to float first changes PC24 output.
    return Metric([&]<class S> { return S::R(S::R(math::Calculation(1) / S::R(S::Aspect(*this) / S::R(math::Calculation(4) / 3))) / math::Calculation(1.047485948)); });
}
void FrontendCursorValues::ReadPosition(float* across, float* down) const {
    math::WithPrecision([&]<class F> {
        Store(across, math::StoreCalculation32(Across<F>(*this)));
        Store(down, math::StoreCalculation32(Down<F>(*this)));
    });
}
float* FrontendCursorValues::ReadWheel(float* destination) const {
    Store(destination, math::StoreCalculation32(math::Calculation(cursor.wheel)));
    return destination;
}
bool FrontendCursorValues::IsInside(unsigned sample, const float* corner, const float* span) const {
    if (sample >= 6) return false;
    const auto& button = cursor.buttons[sample / 3];
    const unsigned char flag = sample % 3 == 0 ? button.held : sample % 3 == 1 ? button.pressed : button.released;
    if (!flag) return false;
    return math::WithPrecision([&]<class F> {
        const float down = math::StoreCalculation32(Down<F>(*this));
        const float across = math::StoreCalculation32(Across<F>(*this));
        return math::PointInsideSpannedBox(across, down, corner, span);
    });
}
void FrontendCursorValues::WriteSnapshot(volatile short* destination) const {
    math::WithPrecision([&]<class F> {
        destination[0] = static_cast<short>(math::IntegerConversion::ToInt32(Across<F>(*this)));
        destination[1] = static_cast<short>(math::IntegerConversion::ToInt32(Down<F>(*this)));
        const unsigned second = cursor.buttons[1].held, first = cursor.buttons[0].held;
        destination[3] = static_cast<short>((second << 1) | first);
    });
}
} // namespace nfs::frontend
namespace nfs::render {
void BuildFrontendQuad(const FrontendQuadShape& shape, const frontend::ViewportMetrics& viewport,
                       float scaleY, FrontendQuadVertex (&output)[4]) {
    BuildFrontendQuad(shape, viewport.HudScaleX(), scaleY, output);
}
}
