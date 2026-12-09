#include "game/math/calculation.h"
#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::math {
// Uniformly spaced binary32 samples. Interpolation keeps the original x87
// width, caller control word and signed low word of the int64 index.
struct __attribute__((may_alias)) SampleTable {
    int count;
    float start;
    float span;
    float step;
    const float* values;

    ::nfs::math::Calculation NFS_THISCALL Sample(float key) const;
};
#if !defined(__x86_64__)
static_assert(sizeof(SampleTable) == 0x14);
static_assert(offsetof(SampleTable, start) == 4);
static_assert(offsetof(SampleTable, span) == 8);
static_assert(offsetof(SampleTable, step) == 0xc);
static_assert(offsetof(SampleTable, values) == 0x10);
#else
static_assert(sizeof(SampleTable) == 0x18);
static_assert(offsetof(SampleTable, values) == 0x10);
#endif
}  // namespace nfs::math
