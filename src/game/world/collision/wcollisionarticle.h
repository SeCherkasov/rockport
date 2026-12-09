#pragma once

#include <cstddef>

#include "core/original.h"

namespace nfs::world {

// WCollisionArticle, as its methods read it. Offsets
// written with two types stay At<> in the bodies and are not fields here.
// The size is not known here.
struct WCollisionArticle {
    unsigned char pad_0[0x2];
    unsigned short field_2;
    unsigned char pad_4[0x2];
    unsigned short field_6;
    unsigned char field_8;
    unsigned char field_9;

    // 763960: ECX article, no stack arguments, RET0 and no observed answer.
    // Replaces packed surface keys in place and publishes the resolved byte.
    static void NFS_THISCALL ResolveSurfaces(void* self);

private:
    struct SurfaceResolution;
};

static_assert(offsetof(WCollisionArticle, field_2) == 0x2);
static_assert(offsetof(WCollisionArticle, field_6) == 0x6);
static_assert(offsetof(WCollisionArticle, field_8) == 0x8);
static_assert(offsetof(WCollisionArticle, field_9) == 0x9);

}  // namespace nfs::world
