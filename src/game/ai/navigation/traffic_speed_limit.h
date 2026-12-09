#pragma once

#include "core/original.h"

namespace nfs::ai {
struct AIActionTraffic;

// One desired-speed calculation on borrowed action/navigation components.
class TrafficSpeedLimit {
public:
    TrafficSpeedLimit(AIActionTraffic& action, const volatile float& ceiling,
                       const volatile float& bonus)
        : action_(action), ceiling_(ceiling), bonus_(bonus) {}
    float Compute();

private:
    struct Limit;
    bool ReadRoadLimit(Limit& limit);
    void LimitForCurvature(Limit& limit);
    void LimitForFollowing(Limit& limit);
    void ApplyAccelerationBound(Limit& limit);

    AIActionTraffic& action_;
    const volatile float& ceiling_;
    const volatile float& bonus_;
};

// Existing exact named ABI used by the frozen Update owner: ECX action,
// two actual F32 cells, RET8, F32 answer in ST0.
float NFS_THISCALL AIActionTraffic_ComputeSpeed(void* action, float ceiling, float bonus);
} // namespace nfs::ai
