#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089F044, as its methods read it: the online
// rankings board. Its constructor 0x00562360 stores 0x0089F048 at +0x00 and
// 0x0089F044 at +0x2C; 0x0089F048 is the same table one slot on, and its
// handler 0x005625C0 takes the object from +0x00. Offsets are from the body
// at 0x005625C0 (slot 2). The size is 0x360: its one creator 0x00563C50 asks
// 0x00652AD0 for that many bytes.
// Further offsets are from the bodies at 0x00560220, 0x00562360.
struct Class_0089F044 {
    unsigned field_0;
    unsigned char pad_4[0xc];
    void* field_10;
    unsigned char pad_14[0x18];
    unsigned field_2c;
    int field_30;
    unsigned char pad_34[0x4];
    int field_38;
    int field_3c;
    int field_40;
    int field_44;
    unsigned char pad_48[0x228];
    unsigned char field_270;
    unsigned char pad_271[0x3];
    unsigned field_274;
    unsigned field_278;
    unsigned field_27c;
    unsigned field_280;
    unsigned char pad_284[0x58];
    int field_2dc;
    unsigned char pad_2e0[0x58];
    int field_338;
    int field_33c;
    int field_340;
    unsigned char field_344;
    unsigned char pad_345[0x3];
    int field_348;
    unsigned field_34c;
    int field_350;
    unsigned field_354;
    unsigned char pad_358[0x4];
    unsigned field_35c;
};
static_assert(offsetof(Class_0089F044, field_10) == 0x10);
static_assert(offsetof(Class_0089F044, field_30) == 0x30);
static_assert(offsetof(Class_0089F044, field_38) == 0x38);
static_assert(offsetof(Class_0089F044, field_3c) == 0x3c);
static_assert(offsetof(Class_0089F044, field_40) == 0x40);
static_assert(offsetof(Class_0089F044, field_270) == 0x270);
static_assert(offsetof(Class_0089F044, field_2dc) == 0x2dc);
static_assert(offsetof(Class_0089F044, field_338) == 0x338);
static_assert(offsetof(Class_0089F044, field_33c) == 0x33c);
static_assert(offsetof(Class_0089F044, field_340) == 0x340);
static_assert(offsetof(Class_0089F044, field_348) == 0x348);
static_assert(offsetof(Class_0089F044, field_34c) == 0x34c);
static_assert(offsetof(Class_0089F044, field_350) == 0x350);
static_assert(offsetof(Class_0089F044, field_354) == 0x354);
static_assert(offsetof(Class_0089F044, field_35c) == 0x35c);
static_assert(offsetof(Class_0089F044, field_0) == 0x0);
static_assert(offsetof(Class_0089F044, field_2c) == 0x2c);
static_assert(offsetof(Class_0089F044, field_44) == 0x44);
static_assert(offsetof(Class_0089F044, field_274) == 0x274);
static_assert(offsetof(Class_0089F044, field_278) == 0x278);
static_assert(offsetof(Class_0089F044, field_27c) == 0x27c);
static_assert(offsetof(Class_0089F044, field_280) == 0x280);
static_assert(offsetof(Class_0089F044, field_344) == 0x344);
static_assert(sizeof(Class_0089F044) == 0x360);

}  // namespace nfs::frontend
