#include "game/math/scalar/integer_conversion.h"
#include "game/runtime/frame_clock.h"
#include "game/time/clock.h"
#include "core/x87.h"

namespace nfs::game {
namespace {

constexpr float kMinimumFrameMilliseconds = 0.25f;
constexpr float kMaximumFrameMilliseconds = 32000.0f;
constexpr float kFixedTicksPerMillisecond = 65536.0f;

}  // namespace

void FrameClock::Reset() {
    previousTick_ = time::ReadTicker();
}

std::optional<int> FrameClock::Poll() {
    const unsigned now = time::ReadTicker();
    long double elapsed = time::TickerDifference_45ce70(previousTick_, now);
    if (now != previousTick_ && elapsed <= 0.0f) {
        previousTick_ = now;
        return std::nullopt;
    }
    if (elapsed <= kMinimumFrameMilliseconds) {
        return std::nullopt;
    }
    previousTick_ = now;
    if (elapsed > kMaximumFrameMilliseconds) {
        elapsed = kMaximumFrameMilliseconds;
    }
    // Narrowing the product before truncation changes boundary ticks.
    return ::nfs::math::IntegerConversion::ToInt32(elapsed * kFixedTicksPerMillisecond);
}

}  // namespace nfs::game
