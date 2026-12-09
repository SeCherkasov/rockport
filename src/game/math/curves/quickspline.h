#pragma once

#include <cstddef>

namespace nfs::math {

// QuickSpline, as its methods read it. Offsets are from the bodies at
// 0x00649380, 0x00658480; the size is not known (no constructor read).
struct QuickSpline {
    unsigned char pad_0[0x4];
    int field_4;
    unsigned char pad_8[0xc];
    float field_14;
    unsigned char field_18;
    unsigned char pad_19[0x5];
    unsigned short field_1e;
    const float* field_20;
    float* field_24;
    const float* field_28;
};
#if !defined(__x86_64__)
static_assert(offsetof(QuickSpline, field_4) == 0x4);
static_assert(offsetof(QuickSpline, field_14) == 0x14);
static_assert(offsetof(QuickSpline, field_18) == 0x18);
static_assert(offsetof(QuickSpline, field_1e) == 0x1e);
static_assert(offsetof(QuickSpline, field_20) == 0x20);
static_assert(offsetof(QuickSpline, field_24) == 0x24);
#else
static_assert(offsetof(QuickSpline, field_20) == 0x20);
static_assert(offsetof(QuickSpline, field_24) == 0x28);
static_assert(offsetof(QuickSpline, field_28) == 0x30);
#endif

}  // namespace nfs::math
