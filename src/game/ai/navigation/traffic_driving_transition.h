#pragma once

#include "core/original.h"

namespace nfs::ai {
struct AIVehicleTraffic;

// A transition on the existing traffic vehicle, not a new vehicle lifetime.
// The port at +0x4C supplies callbacks; the native entry arrives at +0x73C.
class TrafficDrivingTransition {
public:
    TrafficDrivingTransition(AIVehicleTraffic& vehicle, const volatile unsigned& incoming)
        : vehicle_(vehicle), incoming_(incoming) {}
    unsigned Start();

private:
    void ResetGoalAttachment();
    void BeginTrafficGoal();
    void ResetComponents();
    void* FindComponent(unsigned key);
    void HandOffDrivingArgument();
    const float* ChooseDirection(float (&fallback)[3]);
    unsigned PublishDirection(const float* direction);
    void* DriverPort();

    AIVehicleTraffic& vehicle_;
    const volatile unsigned& incoming_;
};

// 0x423190: ECX is ITrafficAI at vehicle+0x73C; one original pointer word,
// RET4. Preserve the final SetMode callback's raw EAX.
unsigned NFS_THISCALL StartTrafficDriving(void* trafficInterface, void* argument);
} // namespace nfs::ai
