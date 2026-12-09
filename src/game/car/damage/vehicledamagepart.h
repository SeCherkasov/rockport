#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {

// VehicleDamagePart, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
struct __attribute__((may_alias)) VehicleDamagePart {
    unsigned short field_0;
    unsigned char pad_2[0x2];
    unsigned field_4;
    void* field_8;
    void* field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned char pad_1c[0x4];
    unsigned field_20;
    unsigned field_24;
    unsigned field_28;
    unsigned field_2c;
    unsigned field_30;
    unsigned field_34;
    unsigned field_38;
    unsigned field_3c;
    unsigned field_40;
    unsigned field_44;
    unsigned field_48;
    unsigned field_4c;
    unsigned field_50;
    unsigned field_54;
    unsigned field_58;
    unsigned field_5c;
    unsigned char field_60;
    unsigned char field_61;

    static VehicleDamagePart* NFS_THISCALL ConstructEntry(VehicleDamagePart*, void*, unsigned)
        __attribute__((naked, noipa));
private:
    static VehicleDamagePart* ConstructIncoming(VehicleDamagePart*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(VehicleDamagePart, field_0) == 0x0);
static_assert(offsetof(VehicleDamagePart, field_4) == 0x4);
static_assert(offsetof(VehicleDamagePart, field_8) == 0x8);
static_assert(offsetof(VehicleDamagePart, field_c) == 0xc);
static_assert(offsetof(VehicleDamagePart, field_10) == 0x10);
static_assert(offsetof(VehicleDamagePart, field_14) == 0x14);
static_assert(offsetof(VehicleDamagePart, field_18) == 0x18);
static_assert(offsetof(VehicleDamagePart, field_20) == 0x20);
static_assert(offsetof(VehicleDamagePart, field_24) == 0x24);
static_assert(offsetof(VehicleDamagePart, field_28) == 0x28);
static_assert(offsetof(VehicleDamagePart, field_2c) == 0x2c);
static_assert(offsetof(VehicleDamagePart, field_30) == 0x30);
static_assert(offsetof(VehicleDamagePart, field_34) == 0x34);
static_assert(offsetof(VehicleDamagePart, field_38) == 0x38);
static_assert(offsetof(VehicleDamagePart, field_3c) == 0x3c);
static_assert(offsetof(VehicleDamagePart, field_40) == 0x40);
static_assert(offsetof(VehicleDamagePart, field_44) == 0x44);
static_assert(offsetof(VehicleDamagePart, field_48) == 0x48);
static_assert(offsetof(VehicleDamagePart, field_4c) == 0x4c);
static_assert(offsetof(VehicleDamagePart, field_50) == 0x50);
static_assert(offsetof(VehicleDamagePart, field_54) == 0x54);
static_assert(offsetof(VehicleDamagePart, field_58) == 0x58);
static_assert(offsetof(VehicleDamagePart, field_5c) == 0x5c);
static_assert(offsetof(VehicleDamagePart, field_60) == 0x60);
static_assert(offsetof(VehicleDamagePart, field_61) == 0x61);

}  // namespace nfs::car
