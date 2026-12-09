#pragma once

#include <cstddef>

namespace nfs::anim {

// The class whose vtable is at 0x008957C8 (0x00495050 and 0x004A3110
// store it in [this]), as its methods read it. Offsets are from the body
// at 0x004A3190; words read under two types by it, 0x00495110, 0x00495980
// and 0x00495080 stay At<> there and are not fields here. The size is not
// known (no allocation site read).
// Fields at +0xC, +0x10, +0x1C, +0x28, +0x2C are from the bodies at
// 0x00495110 (their `this` traced to this class in the original:
// constructor, table slot or caller).
struct Class_008957C8 {
    unsigned char pad_0[0xc];
    void* field_c;
    int field_10;
    unsigned char pad_14[0x4];
    void* field_18;
    int field_1c;
    unsigned char pad_20[0x4];
    void* field_24;
    const unsigned* field_28;
    unsigned char* field_2c;
};

static_assert(offsetof(Class_008957C8, field_c) == 0xc);
static_assert(offsetof(Class_008957C8, field_10) == 0x10);
static_assert(offsetof(Class_008957C8, field_18) == 0x18);
static_assert(offsetof(Class_008957C8, field_1c) == 0x1c);
static_assert(offsetof(Class_008957C8, field_24) == 0x24);
static_assert(offsetof(Class_008957C8, field_28) == 0x28);
static_assert(offsetof(Class_008957C8, field_2c) == 0x2c);

}  // namespace nfs::anim
