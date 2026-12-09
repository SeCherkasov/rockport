#pragma once
#include "game/math/calculation.h"

namespace nfs::car {
struct __attribute__((may_alias)) CenterOfGravityArguments {
    union {
        volatile float shift;
        volatile unsigned shiftBits;
    };
    volatile float heightInches;
};

// The wheel-list interface is embedded. The other interfaces may be replaced
// by a provider callback and must be read at their original use sites.
struct ChassisBalanceView {
    void* wheels;
    void* volatile& owner;
    void* volatile& neighbor;
    void* volatile& sink;
    void* volatile& attributes;
};
math::Calculation CalculateUndersteerFactor(const ChassisBalanceView& chassis);
math::Calculation CalculateOversteerFactor(const ChassisBalanceView& chassis);
void PlaceCenterOfGravity(const ChassisBalanceView& chassis, CenterOfGravityArguments& arguments);
} // namespace nfs::car
