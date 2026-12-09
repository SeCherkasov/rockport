#include "game/sim/quick_game_time_interpolation.h"
#include "game/math/scalar/scalar_selection.h"

namespace nfs::sim {
namespace {
float Read(const float& value) {
    return *static_cast<const volatile float*>(&value);
}
}

float InterpolateGameTime(const float& step, float& current,
                          float target, double rate) {
#if defined(__i386__)
    volatile bool increasing = Read(current) < target;
#else
    // Loading current raises denormal before the target comparison can trap.
    volatile bool increasing = math::OrderedFloatLess(Read(current), target);
#endif
    // Both rates in OnManageTime are powers of two: multiplying a finite F32
    // by either is exact in binary64, including F32 subnormal/overflow ranges.
    // The following addition/subtraction is the sole arithmetic rounding;
    // the original passes its F32 store as the selector's stack argument.
#if defined(__i386__)
    // Keep the accepted x87 arithmetic/return path for the comparison build.
    const long double amount = static_cast<long double>(rate) * Read(step);
#else
    const double amount = rate * Read(step);
#endif
    volatile float moved = static_cast<float>(increasing
        ? amount + Read(current) : Read(current) - amount);
    const float result = increasing ? math::Smaller(moved, target)
                                    : math::Larger(moved, target);
    *static_cast<volatile float*>(&current) = result;
    return Read(current);
}

}  // namespace nfs::sim
