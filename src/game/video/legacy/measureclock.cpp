#include "game/video/decoder/frame_parameters.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/clock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
void TimeStamp_7fdd78(unsigned* stamp);
}  // namespace nfs::video



// MeasureClock, EA library unit 15.

namespace nfs::video {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

// 0x007FDD95, 250 bytes. Estimates the processor clock in MHz. With a
// performance counter (QueryPerformanceFrequency, slot 0x00890180) the
// counter (slot 0x0089017C) and the time-stamp counter (0x007FDD78) are
// read around a 5 ms spin on GetTickCount (slot 0x008903E8, `jb` at
// 0x007FDDD9); ticks times frequency over counts, each low word taken
// unsigned (`fadd` 2^32 from 0x008C3870 on the negative ones), times
// 1e-6 (0x008938E0), is truncated by `_ftol`. Without one the estimate is
// zero. The answer is the nearer of the estimate rounded to a multiple of
// 50 and to a multiple of 200/3 (unsigned divides; the 50 wins only when
// strictly nearer, `jae` at 0x007FDE79), and 666 becomes 667. cdecl, ret.
using StampFn7fdd95 = void(unsigned* low);

unsigned MeasureClock_7fdd95() {
    alignas(4) unsigned frequency[2];
    alignas(4) unsigned before[2];
    alignas(4) unsigned after[2];
    unsigned start;
    unsigned stop;
    if (::nfs::platform::QueryPerformanceFrequency(frequency) != 0) {
        auto* const counter =
            ::nfs::platform::CapturePerformanceCounter();
        counter(before);
        ::nfs::Named<StampFn7fdd95>(&::nfs::video::TimeStamp_7fdd78)(&start);
        auto* const ticks = ::nfs::platform::CaptureMultimediaTicks();
        unsigned now = ticks();
        const unsigned until = now + 5;
        while (now < until) {
            now = ticks();
        }
        counter(after);
        ::nfs::Named<StampFn7fdd95>(&::nfs::video::TimeStamp_7fdd78)(&stop);
        const unsigned cycles = stop - start;
        const unsigned counts = after[0] - before[0];
        return EstimateDecoderClock(cycles, frequency[0], counts);
    }
    return 0;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fdd95, nfs::video::MeasureClock_7fdd95);
NFS_DIAGNOSTIC_CODE(0x007fdd95, nfs::video::MeasureClock_7fdd95);
