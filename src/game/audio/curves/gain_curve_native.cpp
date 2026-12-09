#if defined(__x86_64__)
#include "game/audio/curves/gain_curve.h"
#include "game/audio/curves/gain_curve_tables.h"
#include <bit>
namespace nfs::audio {
namespace { GainCurveScratch scratch; }
GainCurveScratch& NativeGainCurveScratch() { return scratch; }
int Lookup_4e4120(int value) {
    if (value == 0) return 32767;
    const int whole = value / 602;
    const int part = value % 602;
    scratch.negativeWhole = -whole;
    scratch.negativeRemainder = -part;
    int found;
    const auto& tables = gainCurveStorage.tables;
    if (part <= 0) found = tables.forwardGain[602 + part];
    else if (part <= 512) found = tables.inverseGain[part - 1];
    else found = tables.shape[part - 513];
    found >>= static_cast<unsigned>(-whole) & 31u;
    scratch.last = found;
    if (found < 50) scratch.last = found = 0;
    return found;
}
}
#endif
