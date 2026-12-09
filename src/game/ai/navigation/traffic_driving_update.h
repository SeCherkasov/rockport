#pragma once

#include "core/original.h"

namespace nfs::ai {
struct AIActionTraffic;

// Drives an existing traffic action. No components or navigator storage are owned.
class TrafficDrivingUpdate {
public:
    TrafficDrivingUpdate(AIActionTraffic& action, volatile float& elapsed)
        : action_(action), elapsed_(elapsed) {}
    void Update();

private:
    struct Motion;
    void MeasureMotion(Motion& motion);
    void RecoverDirection(Motion& motion);
    void PublishMovement(Motion& motion);
    void UpdateAccidentControls();

    AIActionTraffic& action_;
    // The caller's word becomes the computed speed after the navigation callbacks.
    volatile float& elapsed_;
};

// 411CF0: ECX action, one actual elapsed/speed word, RET4, no reply.
void NFS_THISCALL UpdateTrafficDriving(AIActionTraffic* action, float elapsed);
} // namespace nfs::ai
