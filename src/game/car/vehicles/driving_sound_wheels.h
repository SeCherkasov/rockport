#pragma once
#include <array>
namespace nfs::car {
// Actual SoundCar ISuspension publications, in its audio lane order. These
// are process values, separate from the serialized/profile and DrivingState ABI.
struct DrivingSoundWheel {
    float slip=0,toleratedSlip=0,skid=0,magnitude=0,reading=0;
    unsigned surfaceKey=0,surfaceSound=0;
    unsigned char tireState=0;
    bool grounded=false;
};
struct DrivingSoundWheels {
    std::array<DrivingSoundWheel,4> wheels{};
    float understeer=0,oversteer=0;
    unsigned blockedSurfaceSound=0,sharedSurfaceKey=0,sharedSurfaceSound=0;
};
}
