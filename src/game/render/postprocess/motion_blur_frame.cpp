#include "game/render/postprocess/motion_blur_frame.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/render/math.h"
#include <cmath>

namespace nfs::render {
void RenderMotionBlur(MotionBlurFrame& frame, MotionBlurPasses& passes) {
    math::WithPrecision([&]<class Real>() {
        auto round = [](double value) { return math::RoundCalculation<Real>(value); };
        const auto store = math::StoreCalculation32;
        constexpr float byteStep = 0.003921569f;
        const double target = frame.pendingFlush || !frame.permitted
            ? 0 : round(double(frame.speedInput) * 0.2f);
        if (std::fabs(round(double(frame.strength) - target)) > byteStep)
            frame.strength = frame.strength < target ? store(double(frame.increase) + frame.strength)
                                                    : store(double(frame.strength) - frame.decrease);
        const double x = frame.velocity[0], y = frame.velocity[1], z = frame.velocity[2];
        const float length = store(round(std::sqrt(round(round(round(x*x) + round(y*y)) + round(z*z)))));
        float direction[] = {frame.velocity[0],frame.velocity[1],frame.velocity[2],0};
        platform::render::Vec4Transform(direction, direction, frame.viewMatrix);
        float corners[4]{};
        if (length > 0.00001f) {
            float unit[4];
            math::NormaliseFourIntoThree(unit, direction);
            corners[0] = store(double(unit[2]) + unit[0]); corners[1] = store(double(unit[1]) + unit[2]);
            corners[2] = store(double(unit[0]) - unit[2]); corners[3] = store(double(unit[1]) - unit[2]);
        }
        if (length <= frame.minimum) return;
        const double ratio = length >= frame.full ? 1
            : round(round(double(length) - frame.minimum) / round(double(frame.full) - frame.minimum));
        const double raised = round(ratio + round(double(frame.strength) * 1.1));
        float level = raised > frame.maximumLevel ? frame.maximumLevel : store(raised);
        if (level < byteStep) return;
        const double scale = round(round(round(round(double(frame.strength) * 0.5) + 1) * level) * frame.scale);
        for (float& c : corners) c = store(round(round(double(c) * scale) * 1.1f));
        passes.CopyScene();
        float weights[] = {0.25f,0.25f,0.25f,0.25f};
        passes.FourTaps(0, weights, corners);
        for (float& c : corners) c = store(double(c) * 4);
        passes.FourTaps(1, weights, corners);
        if (level > 1) level = 1;
        const unsigned channel = math::IntegerConversion::ToInt32(round(double(level) * 255));
        const unsigned pair = (channel << 8) | channel;
        passes.Compose((pair << 16) | pair, frame.alternate ? 8 : 14, frame.alternate ? 7 : 15);
    });
}
}
