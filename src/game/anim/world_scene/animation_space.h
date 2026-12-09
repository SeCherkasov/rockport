#pragma once

#include "game/math/transforms/transform.h"
#include <cstddef>

namespace nfs::anim {

// The placement prefix shared by the space nodes used by animation entities.
struct __attribute__((may_alias)) AnimationSpace {
    unsigned char unknown00[0x60];
    math::Matrix4 localTransform;
    unsigned char unknowna0[0x10];
    unsigned volatile positionXWord;
    float volatile positionY;
    float volatile positionZ;
    unsigned char unknownbc[0x24];
    unsigned volatile flags;
    unsigned char unknowne4[0x10];
    unsigned volatile dirty;

    void SetTransform(const math::Matrix4& transform);
    void SetPosition(const float* position);
};

static_assert(offsetof(AnimationSpace, localTransform) == 0x60);
static_assert(offsetof(AnimationSpace, positionXWord) == 0xb0);
static_assert(offsetof(AnimationSpace, positionY) == 0xb4);
static_assert(offsetof(AnimationSpace, positionZ) == 0xb8);
static_assert(offsetof(AnimationSpace, dirty) == 0xf4);

}  // namespace nfs::anim
