#pragma once

#include "game/math/calculation.h"
#include "game/runtime/frame.h"
#include <cmath>

namespace nfs::ai {

// AIPerpVehicle43CFF0 registers period .5, flags0. This clock is separate
// from the population manager and the period1/8 police action clock.
struct NativePerpTaskClock {
    float progress = -0.0f;

    float Advance(float scaledStep, float unscaledStep) {
        const unsigned rate = static_cast<unsigned>(std::lround(1.0f / unscaledStep));
        const float fraction = game::SimulationTaskFraction(0.5f, rate);
        progress = float(math::Calculation(progress) + fraction);
        if (!(progress >= 1.0f)) {
            return 0;
        }
        const float elapsed = float(math::Calculation(scaledStep) / fraction);
        progress = float(math::Calculation(progress) - 1.0f);
        return elapsed;
    }
};

}
