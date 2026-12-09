#pragma once

#include "core/original.h"
#include "game/world/parameters/parameteraccessorblend.h"

#include <cstddef>

namespace nfs::world {

// Native 0x0075E8E0 builds the blend prefix then the distance fields.
// Both screen-tint arrays use a 0x30-byte stride at teardown.
struct ParameterAccessorBlendByDistance {
    ParameterAccessorBlend blend;
    float field_24;
    float field_28;
    unsigned field_2c;

    static ParameterAccessorBlendByDistance* NFS_THISCALL ConstructNamedEntry(
        ParameterAccessorBlendByDistance*, const char* name);
    static void NFS_THISCALL DestroyEntry(void* storage);
};
static_assert(offsetof(ParameterAccessorBlendByDistance, blend) == 0);
static_assert(sizeof(ParameterAccessorBlendByDistance) == 0x30);
static_assert(offsetof(ParameterAccessorBlendByDistance, field_24) == 0x24);
static_assert(offsetof(ParameterAccessorBlendByDistance, field_28) == 0x28);
static_assert(offsetof(ParameterAccessorBlendByDistance, field_2c) == 0x2c);

}  // namespace nfs::world
