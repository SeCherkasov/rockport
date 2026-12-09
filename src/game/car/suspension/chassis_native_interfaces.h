#pragma once

#include "game/math/calculation.h"

namespace nfs::world {
struct WorldQueryScene;
}
namespace nfs::car {
// Native interface tables use process pointers and ordinary C++ callbacks.
// Objects passed through Chassis bindings carry the corresponding table first.
struct ChassisNativeOwnerTable {
    void* (*body)(void*);
};
struct ChassisNativeBodyTable {
    math::Calculation (*amount)(void*);
    const unsigned* (*position)(void*);
    const unsigned* (*firstAxis)(void*);
    const unsigned* (*secondAxis)(void*);
    void (*fill)(void*, void*);
    const unsigned* (*vector)(void*, void*);
    const world::WorldQueryScene* (*world)(void*);
    void (*turn)(void*, void*, int);
    void (*applyPair)(void*, const float*, const float*);
    void (*applyAxisX)(void*, const float*);
    void (*applyAxisY)(void*, const float*);
    void (*applyForce)(void*, const float*, const float*);
    math::Calculation (*speed)(void*);
};
struct ChassisNativeActuatorTable {
    const unsigned* (*driveVector)(void*);
    const unsigned* (*stateVector)(void*);
    void (*amount)(void*, float);
    bool (*blocksRest)(void*);
    const unsigned* (*firstVector)(void*);
    const unsigned* (*secondVector)(void*);
    void (*place)(void*, const float*);
};
struct ChassisNativeControlsTable {
    void* (*input)(void*);
};
struct ChassisNativeVehicleTable {
    bool (*controlFlag)(void*);
    unsigned short (*code)(void*);
    unsigned short (*mode)(void*);
    bool (*stopped)(void*);
    math::Calculation (*balanceEnabled)(void*);
};
struct ChassisNativeWheelTable {
    unsigned (*count)(void*);
    int (*selected)(void*);
    void (*hold)(void*, unsigned, int);
    math::Calculation (*steering)(void*, int);
    math::Calculation (*slip)(void*, int);
    math::Calculation (*heatSample)(void*, unsigned);
};
struct ChassisNativeOptionalAmountTable {
    math::Calculation (*amount)(void*);
};
struct ChassisNativeOptionalCodeTable {
    unsigned short (*code)(void*);
};
struct ChassisNativeOptionalScaleTable {
    math::Calculation (*scale)(void*);
};
struct ChassisNativeOptionalStopTable {
    bool (*stopped)(void*);
};
struct ChassisNativeContactTable {
    int (*state)(void*, unsigned);
};

struct ChassisAerodynamicGlobals {
    volatile float facingPower;
    volatile float minimumFacing;
    volatile float offThrottleDrag;
    volatile float offThrottleHeight;
};
struct ChassisAerodynamicAttributes {
    unsigned char unknown_00[0x5c];
    volatile float applicationZPercent;
    unsigned char unknown_60[8];
    volatile float downforce;
    unsigned char unknown_6c[4];
    volatile float drag;
};
} // namespace nfs::car
