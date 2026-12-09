#include "game/memory/formatting/game_format.h"
#include "game/time/native_counter.h"
#include "game/math/precision_arithmetic.h"
namespace nfs::memory {
int FormatGameString(char* destination, const char* format, GameFormatArguments& arguments,
                     const GameFormatEnvironment& environment, GameFormatTiming& timing) {
    const unsigned start = time::ReadPerformanceTicker(timing.counter);
    GameFormatSink sink{destination, destination == timing.packageText ? 0x400 : 0x7fffffff,
                        0, {}, 0};
    const int written = FormatGameText(sink, format, arguments, environment, &timing);
    const unsigned end = time::ReadPerformanceTicker(timing.counter);
    const auto elapsed = time::PerformanceTickerDifference(timing.counter, start, end);
    math::WithPrecision([&]<class Real>() {
        const auto total = math::RoundCalculation<Real>(elapsed + timing.statistics.elapsed);
        const unsigned calls = timing.statistics.calls + 1u;
        timing.statistics.elapsed = math::StoreCalculation32(total);
        timing.statistics.calls = calls;
    });
    return written;
}
} // namespace nfs::memory
