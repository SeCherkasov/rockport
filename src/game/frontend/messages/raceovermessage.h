#pragma once

#include <cstddef>

namespace nfs::frontend {

// RaceOverMessage, from the start of the object. The constructor at
// 0x0059E0F0 plants the table 0x008A20A4 at +0x00, a list head at +0x08
// (both links point at itself) and the table 0x008A20AC at +0x30. The body at
// 0x0057A4B0 stands in the first table and is entered with the object; the
// bodies at 0x0058BD10 and 0x00568320 stand only in the second table
// (slots 1 and 2) and are entered with `this` at +0x30. The size is not known.
// The words at +0x00..+0x34 are the ones the constructor 0x0059E0F0 writes
// (the base part behind the table 0x008A1E80 it plants first).
struct RaceOverMessage {
    unsigned field_0;
    unsigned char pad_4[0x4];
    void* field_8;
    void* field_c;
    void* field_10;
    unsigned char pad_14[0x4];
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned char field_28;
    unsigned char pad_29[0x7];
    unsigned field_30;
    void* field_34;
    unsigned char field_38;
    unsigned char field_39;
};
static_assert(offsetof(RaceOverMessage, field_0) == 0x0);
static_assert(offsetof(RaceOverMessage, field_8) == 0x8);
static_assert(offsetof(RaceOverMessage, field_c) == 0xc);
static_assert(offsetof(RaceOverMessage, field_10) == 0x10);
static_assert(offsetof(RaceOverMessage, field_18) == 0x18);
static_assert(offsetof(RaceOverMessage, field_1c) == 0x1c);
static_assert(offsetof(RaceOverMessage, field_20) == 0x20);
static_assert(offsetof(RaceOverMessage, field_24) == 0x24);
static_assert(offsetof(RaceOverMessage, field_28) == 0x28);
static_assert(offsetof(RaceOverMessage, field_30) == 0x30);
static_assert(offsetof(RaceOverMessage, field_34) == 0x34);
static_assert(offsetof(RaceOverMessage, field_38) == 0x38);
static_assert(offsetof(RaceOverMessage, field_39) == 0x39);

}  // namespace nfs::frontend
