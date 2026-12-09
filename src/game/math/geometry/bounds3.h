#pragma once

#include <cstddef>

namespace nfs::math {

struct __attribute__((may_alias)) Bounds3 {
    // Keep point storage visible before the caller rereads the range endpoints.
    __attribute__((noipa)) void ExpandToInclude(const float* point);
#if defined(__i386__)
    Bounds3* FitPointRange(void* points);
#endif
    Bounds3* FitPointRange(const float* first, const float* last);

    float minimum[3];
    float maximum[3];
};

static_assert(offsetof(Bounds3, minimum) == 0);
static_assert(offsetof(Bounds3, maximum) == 0xc);
static_assert(sizeof(Bounds3) == 0x18);

}  // namespace nfs::math
