#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A2C78, as its methods read it. Offsets are
// from the bodies at 0x005B0570 (stores the table at +0x00), 0x005B0630
// (stores the table at +0x00); the size is not known (no allocation site
// read).
struct Class_008A2C78 {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned char pad_c[0x4];
    unsigned field_10;
    unsigned char pad_14[0xc];
    void* field_20;
};

static_assert(offsetof(Class_008A2C78, field_0) == 0x0);
static_assert(offsetof(Class_008A2C78, field_4) == 0x4);
static_assert(offsetof(Class_008A2C78, field_8) == 0x8);
static_assert(offsetof(Class_008A2C78, field_10) == 0x10);
static_assert(offsetof(Class_008A2C78, field_20) == 0x20);

}  // namespace nfs::frontend
