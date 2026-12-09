#pragma once

#include <cstddef>

namespace nfs::car {

// DrawVehicle, as its methods read it. Offsets are from the bodies at
// 0x006B4560, 0x006B9020, 0x006B9030, 0x006B9040, 0x006B9E70, 0x006BA010; the
// size is not known (no constructor read).
struct DrawVehicle {
    struct ModelInterface;
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    void* field_c;
    unsigned char pad_10[0x8];
    void* field_18;
    unsigned char pad_1c[0x4];
    void* field_20;
    unsigned field_24;
    unsigned char pad_28[0xc];
    union { void* field_34; void* volatile modelOwner; };
    unsigned char pad_38[0x14];
    unsigned field_4c;
    void* field_50;
    unsigned field_54;
    unsigned char pad_58[0x8];
    unsigned field_60;
    void* field_64;
    void* field_68;
    void* field_6c;
    unsigned char pad_70[0x4];
    void* field_74;
    unsigned field_78;
    unsigned field_7c;
    unsigned field_80;
};

static_assert(offsetof(DrawVehicle, field_0) == 0x0);
static_assert(offsetof(DrawVehicle, field_8) == 0x8);
static_assert(offsetof(DrawVehicle, field_c) == 0xc);
static_assert(offsetof(DrawVehicle, field_18) == 0x18);
static_assert(offsetof(DrawVehicle, field_20) == 0x20);
static_assert(offsetof(DrawVehicle, field_24) == 0x24);
static_assert(offsetof(DrawVehicle, field_34) == 0x34);
static_assert(offsetof(DrawVehicle, modelOwner) == 0x34);
static_assert(offsetof(DrawVehicle, field_4c) == 0x4c);
static_assert(offsetof(DrawVehicle, field_50) == 0x50);
static_assert(offsetof(DrawVehicle, field_54) == 0x54);
static_assert(offsetof(DrawVehicle, field_60) == 0x60);
static_assert(offsetof(DrawVehicle, field_64) == 0x64);
static_assert(offsetof(DrawVehicle, field_68) == 0x68);
static_assert(offsetof(DrawVehicle, field_6c) == 0x6c);
static_assert(offsetof(DrawVehicle, field_74) == 0x74);
static_assert(offsetof(DrawVehicle, field_78) == 0x78);
static_assert(offsetof(DrawVehicle, field_7c) == 0x7c);
static_assert(offsetof(DrawVehicle, field_80) == 0x80);

}  // namespace nfs::car
