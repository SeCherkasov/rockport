#include "game/frontend/garage/selection_timing.h"

namespace nfs::frontend {
math::Calculation SelectionClock::Elapsed(unsigned then) const {
    const unsigned current = now;
    const float factor = secondsPerTick;
    return SelectionElapsed(current, then, factor);
}
} // namespace nfs::frontend
