#include "game/math/native_exponent.h"
#include "game/time/gtimer.h"
#include "game/sim/clock.h"

#if defined(__x86_64__)
#include <bit>
#include <cmath>
#include <cstdint>
#include <type_traits>
#endif

namespace nfs::time {
#if defined(__x86_64__)
namespace {
double SelectNaN(double loaded, float memory, double result) {
    const std::uint64_t first = std::bit_cast<std::uint64_t>(loaded);
    const unsigned second = std::bit_cast<unsigned>(memory);
    if ((first & 0x7fffffffffffffffull) <= 0x7ff0000000000000ull ||
        (second & 0x7fffffffu) <= 0x7f800000u) return result;
    // FLD quiets the first value before the memory operand is inspected.
    if ((second & 0x00400000u) == 0) return loaded;
    const std::uint64_t quiet = std::bit_cast<std::uint64_t>(static_cast<double>(memory));
    const auto firstPayload = first & 0x7fffffffffffffffull;
    const auto secondPayload = quiet & 0x7fffffffffffffffull;
    return std::bit_cast<double>(firstPayload > secondPayload ? first :
                                 firstPayload < secondPayload ? quiet : (first & quiet));
}

double RoundSingleSignificand(double value) {
    if (!std::isfinite(value) || value == 0.0) return value;
    int exponent;
    const double fraction = ::nfs::math::NativeFrexp(value, &exponent);
    const float rounded = static_cast<float>(fraction);
    return ::nfs::math::NativeLdexp(static_cast<double>(rounded), exponent);
}

double Accumulate(const Timer& timer) {
    return math::WithPrecision([&]<class Real>() -> double {
        const double now = sim::SimulationClock::ElapsedSeconds();
        const float start = timer.startedAt;
        double since = SelectNaN(now, start, now - start);
        if constexpr (std::is_same_v<Real, float>) since = RoundSingleSignificand(since);
        const float accumulated = timer.accumulated;
        double total = SelectNaN(since, accumulated, since + accumulated);
        if constexpr (std::is_same_v<Real, float>) total = RoundSingleSignificand(total);
        return total;
    });
}
} // namespace
#endif

math::Calculation Timer::Elapsed() const {
    if (running != 0) {
#if defined(__x86_64__)
        return Accumulate(*this);
#else
        // Widen before subtraction: the original returns the unrounded x87 value.
        return static_cast<long double>(sim::SimulationClock::ElapsedSeconds()) -
               startedAt + accumulated;
#endif
    }
    return accumulated;
}

void Timer::Stop() {
    if (running != 0) {
#if defined(__x86_64__)
        accumulated = static_cast<float>(Accumulate(*this));
#else
        accumulated = sim::SimulationClock::ElapsedSeconds() - startedAt + accumulated;
#endif
    }
    running = 0;
}
}  // namespace nfs::time
