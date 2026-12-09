#pragma once
#include <algorithm>
#include <cmath>
namespace nfs::ai {
// SimTask period .5/flags0 keeps its phase when the receiver's animation
// gate declines a callback. The callback receives this step / fraction.
inline float AdvanceNativeRaceActionClock(float& progress,float elapsed) {
    if(!(elapsed>0)||!std::isfinite(elapsed))return 0;
    const float fraction=std::min(elapsed*30.f,1.f);
    progress+=fraction;
    if(!(progress>=1.f))return 0;
    progress-=1.f;
    return elapsed/fraction;
}
}
