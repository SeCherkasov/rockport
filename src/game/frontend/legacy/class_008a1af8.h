#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A1AF8. Offsets are from the bodies at
// 0x005956F0; the size is not known (no allocation site read).
struct Class_008A1AF8 {
    unsigned char pad_0[0x2c];
    void* field_2c;
    void* field_30;
    unsigned char pad_34[0x18];
    void* field_4c;
    unsigned char pad_50[0x4];
    int field_54;
    int field_58;
    int field_5c;
};
static_assert(offsetof(Class_008A1AF8, field_2c) == 0x2c);
static_assert(offsetof(Class_008A1AF8, field_30) == 0x30);
static_assert(offsetof(Class_008A1AF8, field_4c) == 0x4c);
static_assert(offsetof(Class_008A1AF8, field_54) == 0x54);
static_assert(offsetof(Class_008A1AF8, field_58) == 0x58);
static_assert(offsetof(Class_008A1AF8, field_5c) == 0x5c);

}  // namespace nfs::frontend
