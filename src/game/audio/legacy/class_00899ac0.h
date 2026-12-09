#pragma once

#include <cstddef>
#include "game/world/collision/world_connection_reference.h"

namespace nfs::audio {

// The class whose vtable is at 0x00899AC0, as its methods read it. Offsets
// are from the bodies at 0x004E0F20, 0x004E8420; the size is not known (no
// constructor read).
// Fields at 0x0, 0x4, 0x8, 0xC, 0x10, 0x14, 0x18, 0x1C, 0x24, 0x28, 0x2C,
// 0x40, 0x44, 0x48, 0x50, 0x54, 0x58 are from the bodies at 0x004F7600.
struct Class_00899AC0 {
    unsigned field_0;
    unsigned field_4;
    unsigned char field_8;
    unsigned char pad_9[0x3];
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned short field_1c;
    unsigned char pad_1e[0x6];
    unsigned field_24;
    unsigned field_28;
    float field_2c;
    void* field_30;
    unsigned char pad_34[0xc];
    unsigned field_40;
    unsigned field_44;
    unsigned field_48;
    unsigned char pad_4c[0x4];
    unsigned field_50;
    unsigned field_54;
    unsigned field_58;
    unsigned char pad_5c[4];
    world::WorldConnectionReference connection;

    void Destroy();
};
static_assert(offsetof(Class_00899AC0, field_0) == 0x0);
static_assert(offsetof(Class_00899AC0, field_4) == 0x4);
static_assert(offsetof(Class_00899AC0, field_8) == 0x8);
static_assert(offsetof(Class_00899AC0, field_c) == 0xc);
static_assert(offsetof(Class_00899AC0, field_10) == 0x10);
static_assert(offsetof(Class_00899AC0, field_14) == 0x14);
static_assert(offsetof(Class_00899AC0, field_18) == 0x18);
static_assert(offsetof(Class_00899AC0, field_1c) == 0x1c);
static_assert(offsetof(Class_00899AC0, field_24) == 0x24);
static_assert(offsetof(Class_00899AC0, field_28) == 0x28);
static_assert(offsetof(Class_00899AC0, field_2c) == 0x2c);
static_assert(offsetof(Class_00899AC0, field_30) == 0x30);
static_assert(offsetof(Class_00899AC0, field_40) == 0x40);
static_assert(offsetof(Class_00899AC0, field_44) == 0x44);
static_assert(offsetof(Class_00899AC0, field_48) == 0x48);
static_assert(offsetof(Class_00899AC0, field_50) == 0x50);
static_assert(offsetof(Class_00899AC0, field_54) == 0x54);
static_assert(offsetof(Class_00899AC0, field_58) == 0x58);
static_assert(offsetof(Class_00899AC0, connection) == 0x60);
static_assert(offsetof(Class_00899AC0, connection) +
              offsetof(world::WorldConnectionReference, record) == 0x64);

}  // namespace nfs::audio
