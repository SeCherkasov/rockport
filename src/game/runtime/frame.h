#pragma once

namespace nfs::game {

// Published at frame boundaries from the FPS limit; Auto/Unlimited use the monitor.
unsigned SimulationRefreshRate();
float SimulationFrameTime(float original);

// Retail fractional tasks count ticks of the native 60 Hz scheduler, rather
// than seconds. Keep their real cadence when physics follows the monitor.
// Full-rate tasks include physics and must continue to run on every tick.
constexpr float SimulationTaskFraction(float nativeFraction, unsigned refreshRate) {
    if (!(nativeFraction > 0.0f && nativeFraction < 1.0f)) return nativeFraction;
    const float fraction = nativeFraction * (60.0f / static_cast<float>(refreshRate));
    return fraction < 1.0f ? fraction : 1.0f;
}

// Frame-gated tasks receive elapsed time only once per rendered frame. Their
// fractional cadence must follow that time, not the monitor or render count.
constexpr float SimulationTaskFrameProgress(float nativeFraction, float elapsed) {
    return nativeFraction < 1.0f ? elapsed * 60.0f * nativeFraction : nativeFraction;
}

// Count unscaled physics ticks between render gates. The callback's separate
// elapsed-time payload remains scaled (e.g. Speedbreaker); its cadence does not.
struct SimulationTaskFrameClock {
    unsigned pendingTicks = 0;
    double pendingSeconds = 0.0;
    float elapsed = 0.0f;

    void Advance(bool newFrame, float unscaledStep) {
        // Pending ticks may span a live rate change. Retain their actual time.
        elapsed = newFrame ? static_cast<float>(pendingSeconds) : 0.0f;
        pendingSeconds = (newFrame ? 0.0 : pendingSeconds) + unscaledStep;
        pendingTicks = newFrame ? 1u : pendingTicks + 1u;
    }
};

// A higher tick rate must not shrink the amount of real time a frame can consume.
constexpr float SimulationBudgetStep(float stockStep, float selectedStep) {
    return selectedStep > stockStep ? selectedStep : stockStep;
}

// Preserve the stock catch-up duration, using the scheduler's current step.
constexpr unsigned SimulationCatchUpLimit(float step, unsigned stockLimit) {
    if (!(step > 0.0f && step < 1.0f / 60.0f)) return stockLimit;
    const unsigned rate = static_cast<unsigned>(1.0 / step + 0.5);
    return (stockLimit * rate + 59u) / 60u;
}

// Advance game services and presentation by the elapsed tick count.
void UpdateFrame(int ticks);

// Pump loading, input and presentation while simulation is suspended.
void UpdateLoadingFrame();

}  // namespace nfs::game
