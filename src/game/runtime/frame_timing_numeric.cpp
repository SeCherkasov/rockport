#include "game/runtime/frame_timing_numeric.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/time/ticker_span.h"

namespace nfs::game {
unsigned CommitPresentedFrame(volatile unsigned& finished, volatile float& elapsed, unsigned stamp) {
    constexpr float step = std::bit_cast<float>(0x3c887a8du);
    const auto value = math::Calculation(step) + elapsed;
    finished = stamp;
    elapsed = math::StoreCalculation32(value);
    return stamp;
}

unsigned PresentGameFrame(PresentedFrame frame, FramePresentation& presentation) {
    const int holdoff = frame.holdoff;
    if (holdoff > 0) {
        frame.holdoff = holdoff - 1;
        return unsigned(holdoff - 1);
    }
    frame.previous = frame.current;
    frame.current = presentation.Ticker();
    frame.started = presentation.Ticker();
    presentation.Render();
    return CommitPresentedFrame(frame.finished, frame.elapsed, presentation.Ticker());
}

void PrepareFrameTicks(float step, unsigned frame, float& carry, int& ticks, float& seconds,
                       FrameTimeServices& services) {
    math::WithPrecision([&]<class Real>() {
        using Wide = math::Calculation;
        const auto round = math::RoundCalculation<Real>;
        int elapsed;
        if (services.Playing()) {
            elapsed = std::bit_cast<int>(services.ReadReplay(16, 3));
            services.ReadReplay(4, 5);
        } else {
            float value = math::StoreCalculation32(round(Wide(carry) + step));
            if (!services.Pending()) {
                const float scale = services.BudgetScale();
                const auto limit = round(Wide(services.Limit()) * scale);
                if (!(value < limit)) value = math::StoreCalculation32(limit);
            }
            elapsed = math::IntegerConversion::ToInt32(round(round(Wide(value) * 3600) + 0.5));
            const auto scaled = math::IntegerFloatProduct<Real>(elapsed, 1.1111112f);
            const int whole = math::IntegerConversion::ToInt32(round(scaled + 0.5));
            carry = math::StoreCalculation32(round(Wide(value) - math::IntegerFloatProduct<Real>(whole, 0.00025f)));
            services.Record(static_cast<unsigned>(elapsed), frame & 15);
        }
        ticks = elapsed;
        seconds = math::StoreCalculation32(math::IntegerFloatProduct<Real>(elapsed, std::bit_cast<float>(0x3991a2b4u)));
    });
}

math::Calculation ReadFrameBudget(const volatile int& frames, const volatile unsigned& started,
                                  FrameBudgetClock& clock) {
    return math::WithPrecision([&]<class Real>() {
        const int frameCount = frames;
        const float frameStep = clock.Step();
        const float whole = math::StoreCalculation32(math::IntegerFloatProduct<Real>(frameCount, frameStep));
        if (!started) return math::Calculation(whole);
        const unsigned now = clock.Now();
        const unsigned origin = started;
        const float scale = clock.Scale();
        math::Calculation elapsed = 0;
        if (scale == 0) clock.Initialize();
        else elapsed = time::ScaledTickerSpan<Real>(origin, now, scale);
        float part = math::StoreCalculation32(math::RoundCalculation<Real>(elapsed * 0.001f));
        const float limit = clock.Step();
        if (part > limit) part = limit;
        return math::RoundCalculation<Real>(math::Calculation(part) + whole);
    });
}
}
