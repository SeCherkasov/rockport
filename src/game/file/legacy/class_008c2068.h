#pragma once

#include <cstddef>

namespace nfs::file {

// The class whose vtable is at 0x008C2068, as its methods read it: the body
// at 0x007EE912 stores it at +0x00 (at 0x007EE94A); its slots hold
// 0x007EE989. Offsets are from the bodies at 0x007EE912, 0x007EE989; the
// size is not known (no allocation site read).
struct Class_008C2068 {
    unsigned field_0;
    unsigned char pad_4[0xd];
    unsigned char field_11;
    unsigned char pad_12[0x2];
    void* field_14;
    unsigned char pad_18[0xc];
    unsigned field_24;
    unsigned char pad_28[0x4];
    unsigned field_2c;
    unsigned char pad_30[0xc];
    unsigned field_3c;
};

static_assert(offsetof(Class_008C2068, field_0) == 0x0);
static_assert(offsetof(Class_008C2068, field_11) == 0x11);
static_assert(offsetof(Class_008C2068, field_14) == 0x14);
static_assert(offsetof(Class_008C2068, field_24) == 0x24);
static_assert(offsetof(Class_008C2068, field_2c) == 0x2c);
static_assert(offsetof(Class_008C2068, field_3c) == 0x3c);

}  // namespace nfs::file
