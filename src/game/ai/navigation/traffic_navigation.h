#pragma once

#include "core/original.h"

namespace nfs::world { struct WRoadNav; }
namespace nfs::ai {
struct AIActionTraffic;

// One navigation update on the existing action; storage and lifetime stay with it.
class TrafficNavigation {
public:
    TrafficNavigation(AIActionTraffic& action, const volatile float& wanted)
        : action_(action), wanted_(wanted) {}
    void Update();

private:
    struct Scratch;
    float MeasureProgress(world::WRoadNav& navigator, Scratch& scratch);
    void ChooseHeading(Scratch& scratch);
    void Advance(world::WRoadNav& navigator, Scratch& scratch, float projected);
    void PublishPose(world::WRoadNav& navigator, bool parked);

    AIActionTraffic& action_;
    const volatile float& wanted_;
};

// 411A70: ECX is the action, one actual distance word, RET4, no reply.
void NFS_THISCALL UpdateTrafficNavigation(AIActionTraffic* action, float wanted);
} // namespace nfs::ai
