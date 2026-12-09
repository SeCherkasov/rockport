#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A19E0. Offsets are from the bodies at
// 0x00595170; the size is not known (no allocation site read).
struct Class_008A19E0 {
    unsigned char pad_0[0x2c];
    void* field_2c;
    void* field_30;
    unsigned char pad_34[0x1c];
    unsigned field_50;
};
static_assert(offsetof(Class_008A19E0, field_2c) == 0x2c);
static_assert(offsetof(Class_008A19E0, field_30) == 0x30);
static_assert(offsetof(Class_008A19E0, field_50) == 0x50);

}  // namespace nfs::frontend
