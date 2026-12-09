#pragma once

#include <cstddef>

namespace nfs::frontend {

// GenericMessage, as its methods read it. The constructor at 0x0059DEE0
// plants the table 0x008A209C at +0x00 and 0x008A2088 at +0x30; a method
// reached through the second table is entered with `this` at +0x30.
// Offsets are from the bodies at 0x00567F80 and 0x00568030; offsets read
// with two types (+0x10, +0x44, +0x8C) stay At<> in the bodies and are not
// fields here. The size is not known (no allocation site read).
// Fields at 0x0, 0x10, 0x14, 0x18, 0x1C, 0x20, 0x24, 0x28, 0x30, 0x34, 0x44,
// 0x5C, 0x8C are from the bodies at 0x00568030, 0x0059DEE0.
struct GenericMessage {
    unsigned field_0;
    unsigned char pad_4[0xc];
    const char* field_10;
    int field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned char field_28;
    unsigned char pad_29[0x7];
    unsigned field_30;
    void* field_34;
    void* field_38;
    unsigned char pad_3c[0x4];
    void* field_40;
    unsigned field_44;
    unsigned field_48;
    unsigned char pad_4c[0x10];
    unsigned field_5c;
    unsigned char pad_60[0x2c];
    unsigned field_8c;
    unsigned char field_90;
};

static_assert(offsetof(GenericMessage, field_0) == 0x0);
static_assert(offsetof(GenericMessage, field_10) == 0x10);
static_assert(offsetof(GenericMessage, field_14) == 0x14);
static_assert(offsetof(GenericMessage, field_18) == 0x18);
static_assert(offsetof(GenericMessage, field_1c) == 0x1c);
static_assert(offsetof(GenericMessage, field_20) == 0x20);
static_assert(offsetof(GenericMessage, field_24) == 0x24);
static_assert(offsetof(GenericMessage, field_28) == 0x28);
static_assert(offsetof(GenericMessage, field_30) == 0x30);
static_assert(offsetof(GenericMessage, field_34) == 0x34);
static_assert(offsetof(GenericMessage, field_38) == 0x38);
static_assert(offsetof(GenericMessage, field_40) == 0x40);
static_assert(offsetof(GenericMessage, field_44) == 0x44);
static_assert(offsetof(GenericMessage, field_48) == 0x48);
static_assert(offsetof(GenericMessage, field_5c) == 0x5c);
static_assert(offsetof(GenericMessage, field_8c) == 0x8c);
static_assert(offsetof(GenericMessage, field_90) == 0x90);

}  // namespace nfs::frontend
