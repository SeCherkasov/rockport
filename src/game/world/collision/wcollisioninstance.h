#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::world {

// WCollisionInstance, as its methods read it. Offsets
// written with two types stay At<> in the bodies and are not fields here.
// The size is not known here.
struct WCollisionInstance {
    unsigned char pad_0[0x12];
    unsigned char field_12;

    // 763110: thiscall1, borrowed original S+4 output pointer, RET4.
    // Publishes the inverse row-projected translation as X, Z, then Y.
    static void NFS_THISCALL CalculatePosition(void* instance, float* output);

private:
    struct PositionOperation;
};

static_assert(offsetof(WCollisionInstance, field_12) == 0x12);

}  // namespace nfs::world
