#include "game/race/parameters/race_parameters.h"
#include "game/sim/clock.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/race/status/race_status.h"
#include "game/race/status/race_gameplay.h"
#include "core/original_data/shared/objects.h"

// RemainingTime, zGameplay.obj.



namespace nfs::race {
namespace {

inline long double Wide(float value) { return value; }

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x005FE090. What is left of a countdown, and nought when there is nothing
// to count. Eleven callers.
//
// The subject hangs off +0x1968; with no subject the answer is the zero at
// 0x00890968 and nothing else happens. Otherwise the deadline is the subject's
// own duration plus the offset at +0x1980, and a deadline at or below zero is
// the same answer -- the guard is MSVC's `test ah,0x41` after `fcomp`, which
// is a test for nought over the pair {below, equal, unordered}, so a deadline
// that is not a number leaves here too.
//
// Where the clock is read from depends on the byte at +0x1978: set, and it is
// the running global clock corrected by the pair at +0x1970 and +0x1974; clear,
// and it is +0x1974 alone. The difference then goes back out at the
// coprocessor's own width -- that is the whole point of the second guard,
// `test ah,0x5` with `jp`, which is a plain `< 0` and lets a difference that
// is not a number through as the answer.
//
// The deadline is stored to the frame before it is compared and read back
// afterwards, so the comparison sees the wide sum and the subtraction sees the
// rounded one. One name cannot be both.
long double RaceStatus::RemainingTime() {
    const auto* const subject = static_cast<const RaceParameters*>(parameters);
    if (subject == nullptr) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }

    class Clock final : public RacerClock {
    public:
        float Now() override { return sim::SimulationClock::ElapsedSeconds(); }
    } clock;
    const float limit = subject->TimeLimit();
    const float bonus = bonusTime;
    return RemainingRaceTime(limit, bonus, masterTimer, clock);
}

}  // namespace nfs::race

