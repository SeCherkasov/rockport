#pragma once

#include <cstddef>

namespace nfs::frontend {

// GenericResult, from the start of the object. The constructor at
// 0x005953C0 plants the table 0x008A1A88 at +0x00 over the base's 0x008A1A18
// (0x005951E0); no other table is planted. The body at 0x005953F0 stands in
// slot 3 of 0x008A1A88 and is entered with the object. The database lists it
// as slot 73 of 0x008A1970, a run of adjacent tables. The size is not known
// (no allocation site read).
// The fields +0x0, +0xC, +0x10, +0x14, +0x18, +0x1C, +0x20, +0x24, +0x28,
// +0x29, +0x2A, +0x34, +0x38, +0x3C, +0x40, +0x44, +0x48 are read by the
// bodies at 0x005951E0, 0x005953C0 (this-flow attribution).
struct GenericResult {
    unsigned field_0;
    unsigned char pad_4[0x8];
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned char field_28;
    unsigned char field_29;
    unsigned char field_2a;
    unsigned char pad_2b[0x1];
    void* field_2c;
    void* field_30;
    unsigned field_34;
    unsigned field_38;
    unsigned field_3c;
    unsigned field_40;
    unsigned field_44;
    unsigned field_48;
    void* field_4c;
    void* field_50;
};

static_assert(offsetof(GenericResult, field_0) == 0x0);
static_assert(offsetof(GenericResult, field_c) == 0xc);
static_assert(offsetof(GenericResult, field_10) == 0x10);
static_assert(offsetof(GenericResult, field_14) == 0x14);
static_assert(offsetof(GenericResult, field_18) == 0x18);
static_assert(offsetof(GenericResult, field_1c) == 0x1c);
static_assert(offsetof(GenericResult, field_20) == 0x20);
static_assert(offsetof(GenericResult, field_24) == 0x24);
static_assert(offsetof(GenericResult, field_28) == 0x28);
static_assert(offsetof(GenericResult, field_29) == 0x29);
static_assert(offsetof(GenericResult, field_2a) == 0x2a);
static_assert(offsetof(GenericResult, field_2c) == 0x2c);
static_assert(offsetof(GenericResult, field_30) == 0x30);
static_assert(offsetof(GenericResult, field_34) == 0x34);
static_assert(offsetof(GenericResult, field_38) == 0x38);
static_assert(offsetof(GenericResult, field_3c) == 0x3c);
static_assert(offsetof(GenericResult, field_40) == 0x40);
static_assert(offsetof(GenericResult, field_44) == 0x44);
static_assert(offsetof(GenericResult, field_48) == 0x48);
static_assert(offsetof(GenericResult, field_4c) == 0x4c);
static_assert(offsetof(GenericResult, field_50) == 0x50);

}  // namespace nfs::frontend
