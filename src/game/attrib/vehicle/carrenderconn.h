#pragma once

#include <cstddef>

namespace nfs::attrib {

// CarRenderConn, as its methods read it. Offsets are from the bodies at
// 0x00739070, 0x007390B0, 0x00739250, 0x007459F0, 0x00745BC0, 0x00745C70,
// 0x00745F20, 0x00746440, 0x00746750, 0x00747050, 0x00747510, 0x00750B20,
// 0x00750E20, 0x007561C0, 0x007564C0, 0x0075D320; the size is not known (no
// constructor read). A field is declared only where every body reads it as one
// type; the rest stay At<>.
// The fields +0x30 are read by the bodies at 0x00744BB0, 0x00744C00
// (this-flow attribution).
struct CarRenderConn {
    unsigned field_0;
    unsigned char pad_4[0x18];
    unsigned char* field_1c;
    unsigned char pad_20[0x8];
    int field_28;
    unsigned char pad_2c[0x4];
    unsigned field_30;
    void* field_34;
    void* field_38;
    const float* field_3c;
    unsigned char pad_40[0x4];
    void* field_44;
    unsigned char pad_48[0x8];
    float field_50;
    float field_54;
    float field_58;
    float field_5c;
    unsigned char field_60;
    unsigned char pad_61[0x3];
    void* field_64;
    unsigned char pad_68[0x8];
    unsigned field_70;
    const void* field_74;
    const void* field_78;
    const void* field_7c;
    const void* field_80;
    unsigned char pad_84[0xc];
    float field_90;
    float field_94;
    unsigned char pad_98[0xc];
    float field_a4;
    unsigned char pad_a8[0x18];
    float field_c0;
    unsigned char pad_c4[0xc];
    float field_d0;
    float field_d4;
    float field_d8;
    float field_dc;
    unsigned char pad_e0[0x88];
    float field_168;
    unsigned char pad_16c[0x3c];
    float field_1a8;
    unsigned char pad_1ac[0x3c];
    float field_1e8;
    unsigned char pad_1ec[0x3c];
    float field_228;
    unsigned char pad_22c[0x4];
    unsigned char field_230;
    unsigned char pad_231[0xff];
    float field_330;
    float field_334;
    float field_338;
    unsigned char pad_33c[0x4];
    float field_340;
    float field_344;
    float field_348;
    unsigned char pad_34c[0x4];
    float field_350;
    float field_354;
    float field_358;
    unsigned char pad_35c[0x4];
    float field_360;
    float field_364;
    float field_368;
    float field_36c;
    unsigned char pad_370[0x8];
    float field_378;
    float field_37c;
    float field_380;
    float field_384;
    float field_388;
    float field_38c;
    float field_390;
    float field_394;
    float field_398;
    float field_39c;
    unsigned char pad_3a0[0x4];
    float field_3a4;
    float field_3a8;
    float field_3ac;
    unsigned char pad_3b0[0x8];
    float field_3b8;
    unsigned field_3bc;
    unsigned char pad_3c0[0x8];
    unsigned field_3c8;
    unsigned field_3cc;
    float field_3d0;
    unsigned char pad_3d4[0x10];
    void* field_3e4;
    void* field_3e8;
    void* field_3ec;
    void* field_3f0;
    unsigned field_3f4;
};
static_assert(offsetof(CarRenderConn, field_0) == 0x0);
static_assert(offsetof(CarRenderConn, field_1c) == 0x1c);
static_assert(offsetof(CarRenderConn, field_28) == 0x28);
static_assert(offsetof(CarRenderConn, field_30) == 0x30);
static_assert(offsetof(CarRenderConn, field_34) == 0x34);
static_assert(offsetof(CarRenderConn, field_38) == 0x38);
static_assert(offsetof(CarRenderConn, field_3c) == 0x3c);
static_assert(offsetof(CarRenderConn, field_44) == 0x44);
static_assert(offsetof(CarRenderConn, field_50) == 0x50);
static_assert(offsetof(CarRenderConn, field_54) == 0x54);
static_assert(offsetof(CarRenderConn, field_58) == 0x58);
static_assert(offsetof(CarRenderConn, field_5c) == 0x5c);
static_assert(offsetof(CarRenderConn, field_60) == 0x60);
static_assert(offsetof(CarRenderConn, field_64) == 0x64);
static_assert(offsetof(CarRenderConn, field_70) == 0x70);
static_assert(offsetof(CarRenderConn, field_74) == 0x74);
static_assert(offsetof(CarRenderConn, field_78) == 0x78);
static_assert(offsetof(CarRenderConn, field_7c) == 0x7c);
static_assert(offsetof(CarRenderConn, field_80) == 0x80);
static_assert(offsetof(CarRenderConn, field_90) == 0x90);
static_assert(offsetof(CarRenderConn, field_94) == 0x94);
static_assert(offsetof(CarRenderConn, field_a4) == 0xa4);
static_assert(offsetof(CarRenderConn, field_c0) == 0xc0);
static_assert(offsetof(CarRenderConn, field_d0) == 0xd0);
static_assert(offsetof(CarRenderConn, field_d4) == 0xd4);
static_assert(offsetof(CarRenderConn, field_d8) == 0xd8);
static_assert(offsetof(CarRenderConn, field_dc) == 0xdc);
static_assert(offsetof(CarRenderConn, field_168) == 0x168);
static_assert(offsetof(CarRenderConn, field_1a8) == 0x1a8);
static_assert(offsetof(CarRenderConn, field_1e8) == 0x1e8);
static_assert(offsetof(CarRenderConn, field_228) == 0x228);
static_assert(offsetof(CarRenderConn, field_230) == 0x230);
static_assert(offsetof(CarRenderConn, field_330) == 0x330);
static_assert(offsetof(CarRenderConn, field_334) == 0x334);
static_assert(offsetof(CarRenderConn, field_338) == 0x338);
static_assert(offsetof(CarRenderConn, field_340) == 0x340);
static_assert(offsetof(CarRenderConn, field_344) == 0x344);
static_assert(offsetof(CarRenderConn, field_348) == 0x348);
static_assert(offsetof(CarRenderConn, field_350) == 0x350);
static_assert(offsetof(CarRenderConn, field_354) == 0x354);
static_assert(offsetof(CarRenderConn, field_358) == 0x358);
static_assert(offsetof(CarRenderConn, field_360) == 0x360);
static_assert(offsetof(CarRenderConn, field_364) == 0x364);
static_assert(offsetof(CarRenderConn, field_368) == 0x368);
static_assert(offsetof(CarRenderConn, field_36c) == 0x36c);
static_assert(offsetof(CarRenderConn, field_378) == 0x378);
static_assert(offsetof(CarRenderConn, field_37c) == 0x37c);
static_assert(offsetof(CarRenderConn, field_380) == 0x380);
static_assert(offsetof(CarRenderConn, field_384) == 0x384);
static_assert(offsetof(CarRenderConn, field_388) == 0x388);
static_assert(offsetof(CarRenderConn, field_38c) == 0x38c);
static_assert(offsetof(CarRenderConn, field_390) == 0x390);
static_assert(offsetof(CarRenderConn, field_394) == 0x394);
static_assert(offsetof(CarRenderConn, field_398) == 0x398);
static_assert(offsetof(CarRenderConn, field_39c) == 0x39c);
static_assert(offsetof(CarRenderConn, field_3a4) == 0x3a4);
static_assert(offsetof(CarRenderConn, field_3a8) == 0x3a8);
static_assert(offsetof(CarRenderConn, field_3ac) == 0x3ac);
static_assert(offsetof(CarRenderConn, field_3b8) == 0x3b8);
static_assert(offsetof(CarRenderConn, field_3bc) == 0x3bc);
static_assert(offsetof(CarRenderConn, field_3c8) == 0x3c8);
static_assert(offsetof(CarRenderConn, field_3cc) == 0x3cc);
static_assert(offsetof(CarRenderConn, field_3d0) == 0x3d0);
static_assert(offsetof(CarRenderConn, field_3e4) == 0x3e4);
static_assert(offsetof(CarRenderConn, field_3e8) == 0x3e8);
static_assert(offsetof(CarRenderConn, field_3ec) == 0x3ec);
static_assert(offsetof(CarRenderConn, field_3f0) == 0x3f0);
static_assert(offsetof(CarRenderConn, field_3f4) == 0x3f4);

}  // namespace nfs::attrib
