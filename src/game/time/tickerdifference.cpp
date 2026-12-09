#include "game/time/ticker_span.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/time/counter_calibration.h"
#include "game/time/clock.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

// TickerDifference, zBWare.obj.

namespace nfs::time {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}  // namespace

// 0x0045CE70, 77 bytes. bGetTickerDifference: while the tick scale at
// 0x0090DD40 equals 0.0 (fucompp, test ah,0x44, jp at 0x0045CE84: NaN goes
// the long way) initialises the ticker (0x0045CDD0, cdecl, 60000.0f) and
// answers 0.0; otherwise the signed difference end - start, plus 2^32
// (0x00891214) when negative, times the scale. The answer is the wide
// value fmul leaves in st(0). cdecl, ret.
long double TickerDifference_45ce70(unsigned start, unsigned end) {
    if (::nfs::time::TickerMillisecondsPerTick() == NFS_OBJ(sharedFloatZero)) {
        bInitTicker(60000.0f);
        return NFS_OBJ(sharedFloatZero);
    }
    return ScaledTickerSpan<long double>(start, end, TickerMillisecondsPerTick());
}

}  // namespace nfs::time

NFS_BIND_CODE(0x0045ce70, nfs::time::TickerDifference_45ce70);
NFS_DIAGNOSTIC_CODE(0x0045ce70, nfs::time::TickerDifference_45ce70);
