#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/timer.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::straight {
void NFS_THISCALL SplitTicks_654710(void* self, int* hours, int* minutes, int* seconds, int* milliseconds);
}  // namespace nfs::straight



// Timer, zMisc.obj.

namespace nfs::frontend {
namespace {

// 0x00654710: thiscall over four words, `ret 0x10`. Ours, as
// SplitTicks_654710 in animation/elapsed_time.cpp -- it splits the tick count at
// the head of the object into hours, minutes, seconds and milliseconds.
using SplitFn = void NFS_THISCALL(void* self, int* hours, int* minutes,
                                  int* seconds, int* milliseconds);

// 0x006541B0 PrintToString: cdecl over six words, plain `ret`, `add esp,0x18`
// at both call sites. Ours, as nfs::str::PrintToString_6541b0. The original
// leaves nothing of its own in eax -- neither epilogue writes it -- so the
// answer named here is the remnant this body hands on, the same thing the
// original hands on, and not a value either side computes.
using PrintFn = void*(void* sink, unsigned flags, int hours, int minutes,
                      int seconds, int hundredths);

}  // namespace

// 0x006547A0. Format the tick count at the head of this object. Thiscall over
// two words -- `ret 0x8` at both exits -- and what comes out is whatever
// 0x006541B0 answers; it is carried through rather than dropped, though none
// of the thirty-seven call sites reads it.
//
// Two counts mean "no time": zero and 0x7FFFFFFF. Both leave through the short
// path, which prints four zeroes and does not touch the object at all.
//
// Otherwise the split runs, and a negative count is handled around it rather
// than inside it: the count is negated into the object, split, and negated
// back, so 0x00654710 only ever sees a positive number. The sign is then asked
// of the object a second time -- after the value has been put back -- and
// raises bit 0 of the caller's flags word. That word is the second argument
// and the original modifies it where it lies on the stack; ours is a copy, and
// the call below is the only thing that reads it, so the caller sees the same.
//
// The four outputs go to four words of the frame, and the order they come back
// in is not the order they go out in: the first argument of 0x00654710 is the
// highest of the four slots and the last is the lowest, while 0x006541B0 takes
// them highest first. Written as four named locals that comes out as hours,
// minutes, seconds, milliseconds in both -- which is what the split's own
// name says they are.
//
// The last of the four is divided by ten on the way out, spelled in the
// original as the signed reciprocal 0x66666667 with a shift of two. Ten
// milliseconds is a hundredth of a second, so what is printed is hundredths.
void* NFS_THISCALL FormatElapsedTime_6547a0(void* self, void* sink,
                                            unsigned flags) {
    auto* const timer = static_cast<::nfs::frontend::Timer*>(self);
    const int ticks = timer->field_0;
    if (ticks == 0 || ticks == 0x7fffffff) {
        return ::nfs::CodeAt<PrintFn>(0x006541b0u)(sink, flags, 0, 0, 0, 0);
    }

    int hours = 0;
    int minutes = 0;
    int seconds = 0;
    int milliseconds = 0;

    if (ticks < 0) {
        timer->field_0 = -ticks;
        ::nfs::Named<SplitFn>(&::nfs::straight::SplitTicks_654710)(self, &hours, &minutes, &seconds,
                                            &milliseconds);
        timer->field_0 = ticks;
    } else {
        ::nfs::Named<SplitFn>(&::nfs::straight::SplitTicks_654710)(self, &hours, &minutes, &seconds,
                                            &milliseconds);
    }

    if (timer->field_0 < 0) {
        flags |= 1u;
    }

    return ::nfs::CodeAt<PrintFn>(0x006541b0u)(sink, flags, hours, minutes,
                                                   seconds,
                                                   milliseconds / 10);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x006547a0, nfs::frontend::FormatElapsedTime_6547a0);
NFS_DIAGNOSTIC_CODE(0x006547a0, nfs::frontend::FormatElapsedTime_6547a0);
