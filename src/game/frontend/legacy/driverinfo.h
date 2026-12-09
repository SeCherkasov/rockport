#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// DriverInfo, as its methods read it. Offsets are from the bodies at
// 0x00748170; the size is not known.
struct DriverInfo {
    static void* NFS_THISCALL Build(
        DriverInfo* self, int firstFlag, int value, const void* source,
        const char* name, int fourthFlag, int fifthFlag, int sixthFlag);

    unsigned char field_0;
    unsigned char field_1;
    unsigned char pad_2[0x1];
    unsigned char field_3;
    int field_4;
    unsigned char pad_8[0x310];
    unsigned char field_318;
    unsigned char field_319;
    unsigned char field_31a;
    unsigned char pad_31b[0x1];
    int field_31c;
    unsigned field_320;
    unsigned char pad_324[0x10];
    unsigned char field_334;
    unsigned char pad_335[0xb];
    int field_340;
    int field_344;
    int field_348;
    unsigned char pad_34c[0x4];
    unsigned short field_350;
};
static_assert(offsetof(DriverInfo, field_0) == 0x0);
static_assert(offsetof(DriverInfo, field_1) == 0x1);
static_assert(offsetof(DriverInfo, field_3) == 0x3);
static_assert(offsetof(DriverInfo, field_4) == 0x4);
static_assert(offsetof(DriverInfo, field_318) == 0x318);
static_assert(offsetof(DriverInfo, field_319) == 0x319);
static_assert(offsetof(DriverInfo, field_31a) == 0x31a);
static_assert(offsetof(DriverInfo, field_31c) == 0x31c);
static_assert(offsetof(DriverInfo, field_320) == 0x320);
static_assert(offsetof(DriverInfo, field_334) == 0x334);
static_assert(offsetof(DriverInfo, field_340) == 0x340);
static_assert(offsetof(DriverInfo, field_344) == 0x344);
static_assert(offsetof(DriverInfo, field_348) == 0x348);
static_assert(offsetof(DriverInfo, field_350) == 0x350);

}  // namespace nfs::frontend
