#pragma once
#include "game/math/calculation.h"
namespace nfs::world {
math::Calculation RoadChoiceDeviation(const float* wanted, const float* along, float target);
math::Calculation RoadChoiceDot(const float* first, const float* second);
math::Calculation RoadChoiceSquare(const float* vector);
float RoadChoiceBudget(float budget, unsigned short length, float scale);
#if defined(__x86_64__)
struct WRoadNav;
// The native attribute owner supplies values; admission, memoization and random
// draws remain in the road policy, rather than an interchangeable chooser.
struct RoadShortcutQueries {
    void* context;
    bool (*hasRace)(void*);
    float (*vehicleWeight)(void*, const WRoadNav&);
    float (*low)(void*, int);
    float (*high)(void*, int);
};
struct RoadContinuationBindings {
    unsigned (*laneRunMask)(void*, unsigned laneType);
    bool (*randomHeading)(void*);
    const RoadShortcutQueries* shortcuts;
    // Uses the sampling record context, independently of a path-search owner.
    const unsigned char* (*roads)(void*);
};
unsigned ChooseRoadNeighbour(WRoadNav&, const float*, float*, signed char*, signed char*);
unsigned ChooseRoadTraffic(WRoadNav&, const float*, float*, signed char*, signed char*);
math::Calculation SnapRoadOffset(WRoadNav&, float offset, int segment, int end);
int RightMostRoadTrafficEntrance(WRoadNav&, unsigned node, unsigned arrival);
}
#else
}
#endif
