#pragma once
#include "game/car/suspension/suspension_wheel.h"
namespace nfs::car {
struct WheelMotionRuntime;
namespace spline_forces {
struct Attributes;
struct Friction;
} // namespace spline_forces
struct SplineWheelForceState {
    spline_forces::Friction* volatile friction;
    spline_forces::Attributes* volatile attributes;
    volatile unsigned loadedWheels;
    SuspensionWheel* volatile wheels[4];
    WheelMotionRuntime* volatile runtime;
};
} // namespace nfs::car
