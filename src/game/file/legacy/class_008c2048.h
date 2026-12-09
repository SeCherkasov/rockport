#pragma once

#include <cstddef>

namespace nfs::file {

// The class whose vtable is at 0x008C2048, as its methods read it. Offsets are
// from the bodies at 0x007EED10 (a slot of the table), 0x007EE815 (stores the
// table at +0x00), 0x007EE851 (a slot of the table); the size is not known (no
// allocation site read).
struct Class_008C2048 {
    unsigned field_0;
    unsigned char pad_4[0xc];
    unsigned char field_10;
    unsigned char field_11;
    unsigned char pad_12[0xe];
    unsigned field_20;
    unsigned field_24;
};

static_assert(offsetof(Class_008C2048, field_0) == 0x0);
static_assert(offsetof(Class_008C2048, field_10) == 0x10);
static_assert(offsetof(Class_008C2048, field_11) == 0x11);
static_assert(offsetof(Class_008C2048, field_20) == 0x20);
static_assert(offsetof(Class_008C2048, field_24) == 0x24);

}  // namespace nfs::file
