#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A19A8. Offsets are from the bodies at
// 0x00595040; the size is not known (no allocation site read).
struct Class_008A19A8 {
    unsigned char pad_0[0x2c];
    void* field_2c;
    void* field_30;
    unsigned char pad_34[0x18];
    float field_4c;
    unsigned field_50;
    unsigned field_54;
    const char* field_58;
};
static_assert(offsetof(Class_008A19A8, field_2c) == 0x2c);
static_assert(offsetof(Class_008A19A8, field_30) == 0x30);
static_assert(offsetof(Class_008A19A8, field_4c) == 0x4c);
static_assert(offsetof(Class_008A19A8, field_50) == 0x50);
static_assert(offsetof(Class_008A19A8, field_54) == 0x54);
static_assert(offsetof(Class_008A19A8, field_58) == 0x58);

}  // namespace nfs::frontend
