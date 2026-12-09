#include "game/time/native_counter.h"
#include "game/time/ticker_span.h"
#include "game/runtime/frame_timing_numeric.h"
#include "platform/clock.h"
#include <bit>

namespace nfs::time {
void CalibratePerformanceTicker(CounterCalibration& state, float span) {
    long long frequency = 0;
    if (!platform::QueryPerformanceFrequency(&frequency) || frequency <= 0) {
        state = {};
        return;
    }
    math::WithPrecision([&]<class Real>() {
        // QueryPerformanceFrequency returns the fixed hardware clock frequency.
        auto scale = math::RoundCalculation<Real>(1000.0 / static_cast<double>(frequency));
        auto probe = math::RoundCalculation<Real>(scale * 0x1p31);
        unsigned shift = 0;
        while (probe < span) {
            scale += scale;
            probe += probe;
            ++shift;
        }
        state = {shift, math::StoreCalculation32(scale)};
    });
}

unsigned ReadPerformanceTicker(const CounterCalibration& state) {
    long long value = 0;
    platform::QueryPerformanceCounter(&value);
    // The original signed shift consumes the low byte of the shift count.
    const unsigned shift = state.shift & 255u;
    if (shift >= 64) return value < 0 ? ~0u : 0;
    return static_cast<unsigned>(value >> shift);
}

math::Calculation ReadStreamingFrameBudget(CounterCalibration& calibration, const volatile int& frames,
                                          const volatile unsigned& started, const volatile unsigned& videoMode,
                                          const volatile float& simulationFrameTime) {
    struct Clock final : game::FrameBudgetClock {
        CounterCalibration& calibration;
        const volatile unsigned& mode;
        const volatile float& frameTime;
        Clock(CounterCalibration& c, const volatile unsigned& m, const volatile float& t)
            : calibration(c), mode(m), frameTime(t) {}
        float Step() override { return mode ? frameTime : 0.02f; }
        unsigned Now() override { return ReadPerformanceTicker(calibration); }
        float Scale() override { return calibration.millisecondsPerTick; }
        void Initialize() override { CalibratePerformanceTicker(calibration, 60000); }
    } clock(calibration, videoMode, simulationFrameTime);
    return game::ReadFrameBudget(frames, started, clock);
}

math::Calculation PerformanceTickerDifference(CounterCalibration& state, unsigned start, unsigned end) {
    if (state.millisecondsPerTick == 0) {
        CalibratePerformanceTicker(state, 60000);
        return 0;
    }
    return math::WithPrecision([&]<class Real>() {
        return ScaledTickerSpan<Real>(start, end, state.millisecondsPerTick);
    });
}
}
