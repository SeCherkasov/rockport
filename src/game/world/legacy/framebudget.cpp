#include "game/runtime/frame_timing_numeric.h"
#include "game/time/counter_calibration.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/time/clock.h"
#include "core/field.h"
#include "game/runtime/frame.h"
#include "game/runtime/frame_time.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::time {
}  // namespace nfs::time



// FrameBudget, zMisc.obj.

namespace nfs::world {
namespace {
template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

inline float Constant(unsigned address) {
    return *::nfs::OpaqueAt<const float>(address);
}

}  // namespace

// 0x0065C770. The budget for the current frame: a whole number of frames at
// 0x00925954 times one frame's length, plus whatever the timer at 0x00925958
// has counted since it was started -- but no more than one frame's length.
//
// One frame's length is a fiftieth or a sixtieth depending on the flag at
// 0x008F82F0, and the original reads that flag twice rather than keeping it,
// so this does too. The clamp only fires on a strictly greater part: equality
// and anything unordered leave the part alone, which is what `part > step`
// says and what the original's `test ah,0x41` branch does.
//
// The answer is wide. Both exits end on `fadd DWORD PTR [esp+0x4]` --
// 0x0065C7EF and 0x0065C800 -- with nothing between that and the `ret`, so
// what the caller gets is the sum at the register's full width. Three of the
// seventeen call sites depend on it: 0x0065D5B0 and 0x00660B43 subtract from
// it before storing, and 0x007573D6 subtracts and then compares. Declared
// `float`, this hands them a number the original never produced.
long double FrameBudget_65c770() {
    struct Clock final : game::FrameBudgetClock {
        float Step() override {
            return game::ReadVideoTimingMode() != 0
                ? game::SimulationFrameTime(Constant(NFS_AT_INT(sharedFloatOneSixtieth)))
                : Constant(NFS_AT_INT(sharedFloat0p02));
        }
        unsigned Now() override { return time::ReadTicker(); }
        float Scale() override { return time::TickerMillisecondsPerTick(); }
        void Initialize() override { time::bInitTicker(60000); }
    } clock;
    return game::ReadFrameBudget(Global<int>(NFS_AT(bss_00925954)),
                                 Global<unsigned>(NFS_AT(bss_00925958)), clock);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0065c770, nfs::world::FrameBudget_65c770);
NFS_DIAGNOSTIC_CODE(0x0065c770, nfs::world::FrameBudget_65c770);
