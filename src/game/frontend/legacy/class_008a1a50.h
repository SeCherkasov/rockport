#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A1A50. Offsets are from the bodies at
// 0x005952B0; the size is not known (no allocation site read).
struct Class_008A1A50 {
    unsigned char pad_0[0x2c];
    void* field_2c;
    void* field_30;
    unsigned char pad_34[0x18];
    void* field_4c;
    void* field_50;
    unsigned field_54;
    float field_58;
    int field_5c;
};
static_assert(offsetof(Class_008A1A50, field_2c) == 0x2c);
static_assert(offsetof(Class_008A1A50, field_30) == 0x30);
static_assert(offsetof(Class_008A1A50, field_4c) == 0x4c);
static_assert(offsetof(Class_008A1A50, field_50) == 0x50);
static_assert(offsetof(Class_008A1A50, field_54) == 0x54);
static_assert(offsetof(Class_008A1A50, field_58) == 0x58);
static_assert(offsetof(Class_008A1A50, field_5c) == 0x5c);

}  // namespace nfs::frontend
