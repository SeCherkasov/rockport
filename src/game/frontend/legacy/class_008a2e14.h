#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A2E14, as its methods read it. Offsets are
// from the bodies at 0x005BCCA0 (stores the table at +0x00); the size is not
// known (no allocation site read).
struct Class_008A2E14 {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
};

static_assert(offsetof(Class_008A2E14, field_0) == 0x0);
static_assert(offsetof(Class_008A2E14, field_4) == 0x4);
static_assert(offsetof(Class_008A2E14, field_8) == 0x8);
static_assert(offsetof(Class_008A2E14, field_c) == 0xc);
static_assert(offsetof(Class_008A2E14, field_10) == 0x10);
static_assert(offsetof(Class_008A2E14, field_14) == 0x14);
static_assert(offsetof(Class_008A2E14, field_18) == 0x18);
static_assert(offsetof(Class_008A2E14, field_1c) == 0x1c);
static_assert(offsetof(Class_008A2E14, field_20) == 0x20);

}  // namespace nfs::frontend
