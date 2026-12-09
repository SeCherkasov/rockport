#pragma once

#include <cstddef>

namespace nfs::frontend {

// Infractions, from the start of the object. The constructor at 0x005A1380
// plants the table 0x008A268C at +0x00 and 0x008A2684 at +0x30. The body at
// 0x00569AC0 stands only in the second table (slot 1) and is entered with
// `this` at +0x30. The size is not known (no allocation site read).
// The words at +0x00..+0x34 are the ones the constructor 0x005A1380 writes
// (the base part behind the table 0x008A1E80 it plants first).
struct Infractions {
    unsigned field_0;
    unsigned char pad_4[0xc];
    const char* field_10;
    unsigned char pad_14[0x4];
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned char field_28;
    unsigned char pad_29[0x7];
    unsigned field_30;
    void* field_34;
    void* field_38;
    unsigned char pad_3c[0x10];
    void* field_4c;
};
static_assert(offsetof(Infractions, field_0) == 0x0);
static_assert(offsetof(Infractions, field_10) == 0x10);
static_assert(offsetof(Infractions, field_18) == 0x18);
static_assert(offsetof(Infractions, field_1c) == 0x1c);
static_assert(offsetof(Infractions, field_20) == 0x20);
static_assert(offsetof(Infractions, field_24) == 0x24);
static_assert(offsetof(Infractions, field_28) == 0x28);
static_assert(offsetof(Infractions, field_30) == 0x30);
static_assert(offsetof(Infractions, field_34) == 0x34);
static_assert(offsetof(Infractions, field_38) == 0x38);
static_assert(offsetof(Infractions, field_4c) == 0x4c);

}  // namespace nfs::frontend
