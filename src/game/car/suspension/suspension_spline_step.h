#pragma once

#include "game/car/suspension/suspensionspline.h"
#include "game/car/suspension/chassis_state.h"

namespace nfs::car {
// Native6B34A0 rereads the original incoming step after callbacks.
union __attribute__((may_alias)) SuspensionStepArgument {
    volatile unsigned bits;
    volatile float value;
};
static_assert(sizeof(SuspensionStepArgument) == 4);
}  // namespace nfs::car
