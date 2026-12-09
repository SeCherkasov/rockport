#pragma once

#include <cstddef>

namespace nfs::math {

// The class whose vtable is at 0x008AB7AC (0x006931E0 is a slot of it).
// Offsets are from the body at 0x006931E0; the size is not known (no
// allocation site read).
struct Class_008AB7AC {
    unsigned char pad_0[0x14];
    unsigned field_14;
    unsigned char pad_18[0x50];
    float field_68;
    unsigned char pad_6c[0x14];
    const void* field_80;
    unsigned char pad_84[0x58];
    float field_dc;
    unsigned char field_e0;
    unsigned char pad_e1[0x3];
    unsigned field_e4;
    unsigned field_e8;
    unsigned char field_ec;
};

static_assert(offsetof(Class_008AB7AC, field_14) == 0x14);
static_assert(offsetof(Class_008AB7AC, field_68) == 0x68);
static_assert(offsetof(Class_008AB7AC, field_80) == 0x80);
static_assert(offsetof(Class_008AB7AC, field_dc) == 0xdc);
static_assert(offsetof(Class_008AB7AC, field_e0) == 0xe0);
static_assert(offsetof(Class_008AB7AC, field_e4) == 0xe4);
static_assert(offsetof(Class_008AB7AC, field_e8) == 0xe8);
static_assert(offsetof(Class_008AB7AC, field_ec) == 0xec);

}  // namespace nfs::math
