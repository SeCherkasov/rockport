#pragma once
#include "game/math/calculation.h"
#include "game/ai/steering/capsule_avoidance_steering.h"

namespace nfs::ai {

// Steering over a borrowed neighbour ring. The compatibility entries retain
// the original argument cells: callbacks can change them, and the mean and
// angle operations reuse one of those cells for a rounded cosine/component.
// Native neighbours carry resolved interfaces supplied by their owner. No
// original registry address or unknown vehicle field is inferred here.
struct FlockMotionView {
    void* context;
    math::Calculation (*reach)(void*);
    const float* (*position)(void*);
    const float* (*ahead)(void*);
    void (*facing)(void*, float*);
};
struct FlockNeighbour {
    FlockNeighbour* volatile next;
    CapsuleVehicle* volatile separation;
    FlockMotionView* volatile motion;
    bool volatile separationEligible;
};
struct FlockRing { FlockNeighbour* volatile end; };
class FlockSteering {
public:
    static math::Calculation TurnsToward(const float* from, const float* heading,
                                  const float* target);
    static void AccumulateSeparation(float* steer, void* vehicle, void* ring,
                                     unsigned baseWord, unsigned weightWord);
    static void AccumulateAhead(float* steer, const float* centre, void* ring);
    static void AccumulateCohesion(float* steer, const float* centre, void* ring);
};

}  // namespace nfs::ai
