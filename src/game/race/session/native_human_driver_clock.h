#pragma once
#include "game/runtime/frame.h"

namespace nfs::race::native {
// Human43EF70 -> Racecar43D330 -> Perp43CFF0 registers period1/2,
// flags0, initial phase0. This schedules Human42F140 navigation;
// OnDriving408690 is a separate full-rate controls publication.
// The Human task runs after dynamics and before the current wheel solve.
struct NativeHumanDriverClock {
    float progress=0;
    float Advance(float scaledStep,unsigned refreshRate) {
        const float fraction=game::SimulationTaskFraction(.5f,refreshRate);
        progress=float(progress+fraction);
        if(progress<1.f)return 0;
        progress=float(progress-1.f);
        return float(scaledStep/fraction);
    }
};
}
