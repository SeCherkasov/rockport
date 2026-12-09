#pragma once
#include "game/car/suspension/racer_steering.h"
namespace nfs::car {

struct __attribute__((may_alias)) RacerSteeringArguments {
    union {
        ChassisState* volatile state;
        volatile unsigned word;
        volatile float value;
    };
    volatile unsigned* volatile second;
    volatile unsigned* volatile first;
};

union __attribute__((may_alias)) RacerSteeringInput {
    ChassisState* volatile state;
    volatile float value;
    volatile unsigned bits;
};

struct RacerHumanSteeringFrame {
    ChassisState* state;
    unsigned demandBits;
    unsigned sampleBits;
    ChassisStateScalar wrapped;
    ChassisStateScalar scale;
    ChassisStateScalar ceiling;
    int driverKind;
};

struct __attribute__((may_alias)) RacerSteeringRangeArguments {
    union {
        ChassisState* volatile state;
        volatile float range;
    };
    union {
        volatile int driverKind;
        volatile float scratch;
        volatile unsigned scratchBits;
    };
};

struct RacerSteeringRangeFrame {
    ChassisState* state;
    unsigned demandBits;
    math::Calculation answer;
};

} // namespace nfs::car
