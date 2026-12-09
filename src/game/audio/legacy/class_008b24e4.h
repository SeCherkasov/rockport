#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::audio {

// Class_008B24E4: the object whose table at +0 is 0x008B24E4; 0x007200C0
// stores it at +0 (0x00720117); 0x0070EBF0 stores it at +0 (0x0070EC15).
// Offsets are from the bodies at 0x00701010, 0x00701090, 0x0070EBF0,
// 0x0070EF40, 0x00716C50, 0x007200C0. 0x00716C50 is handed `this+0x68` (call
// @007201a8 in 0x007200C0), and its offsets are counted back to the start
// here. The deleting entry returns 0x258 bytes to FastMem. A field is declared only
// where every body reads it as one type; the rest stay At<>.
struct Class_008B24E4 {
    void Destroy();
    static void ClearCurrent();
    static void NFS_THISCALL DestroyEntry(Class_008B24E4*)
        __attribute__((force_align_arg_pointer));
    static Class_008B24E4* NFS_THISCALL DeleteEntry(Class_008B24E4*, unsigned)
        __attribute__((naked, noipa));

    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x20];
    unsigned field_2c;
    unsigned char pad_30[0x8];
    unsigned field_38;
    unsigned char pad_3c[0xc];
    unsigned field_48;
    void* field_4c;
    void* field_50;
    unsigned char pad_54[0x28];
    unsigned field_7c;
    unsigned field_80;
    unsigned field_84;
    unsigned char pad_88[0x4];
    unsigned field_8c;
    unsigned field_90;
    unsigned field_94;
    unsigned char pad_98[0x4];
    unsigned field_9c;
    unsigned field_a0;
    unsigned field_a4;
    unsigned char pad_a8[0x4];
    unsigned field_ac;
    unsigned field_b0;
    unsigned field_b4;
    unsigned char pad_b8[0x4];
    unsigned field_bc;
    unsigned field_c0;
    unsigned field_c4;
    unsigned char pad_c8[0x4];
    unsigned field_cc;
    unsigned field_d0;
    unsigned field_d4;
    void* field_d8;
    unsigned char pad_dc[0x8];
    unsigned field_e4;
    unsigned char pad_e8[0x8];
    unsigned field_f0;
    unsigned char pad_f4[0x3c];
    unsigned field_130;
    unsigned field_134;
    unsigned char pad_138[0x4];
    unsigned field_13c;
    unsigned char pad_140[0x4];
    unsigned field_144;
    unsigned char pad_148[0x4];
    unsigned field_14c;
    unsigned field_150;
    unsigned field_154;
    unsigned field_158;
    unsigned char field_15c;
    unsigned char field_15d;
    unsigned char pad_15e[0x6];
    unsigned field_164;
    unsigned char pad_168[0x5c];
    unsigned field_1c4;
    unsigned field_1c8;
    unsigned field_1cc;
    unsigned field_1d0;
    unsigned char pad_1d4[0x4];
    unsigned field_1d8;
    unsigned field_1dc;
    unsigned field_1e0;
    unsigned field_1e4;
    unsigned field_1e8;
    unsigned field_1ec;
    unsigned field_1f0;
    unsigned field_1f4;
    unsigned char field_1f8;
    unsigned char pad_1f9[0x3];
    void* field_1fc;
    void* field_200;
    void* field_204;
    void* field_208;
    void* field_20c;
    unsigned char pad_210[0x18];
    unsigned field_228;
    unsigned field_22c;
    unsigned char pad_230[0x8];
    void* field_238;
    void* field_23c;
    void* field_240;
    void* field_244;
    void* field_248;
    void* field_24c;
    void* field_250;
    void* field_254;

private:
    static Class_008B24E4* DeleteIncoming(Class_008B24E4*, const volatile unsigned char*)
        __attribute__((force_align_arg_pointer, noipa));
};
static_assert(offsetof(Class_008B24E4, field_0) == 0x0);
static_assert(offsetof(Class_008B24E4, field_8) == 0x8);
static_assert(offsetof(Class_008B24E4, field_2c) == 0x2c);
static_assert(offsetof(Class_008B24E4, field_38) == 0x38);
static_assert(offsetof(Class_008B24E4, field_48) == 0x48);
static_assert(offsetof(Class_008B24E4, field_4c) == 0x4c);
static_assert(offsetof(Class_008B24E4, field_50) == 0x50);
static_assert(offsetof(Class_008B24E4, field_7c) == 0x7c);
static_assert(offsetof(Class_008B24E4, field_80) == 0x80);
static_assert(offsetof(Class_008B24E4, field_84) == 0x84);
static_assert(offsetof(Class_008B24E4, field_8c) == 0x8c);
static_assert(offsetof(Class_008B24E4, field_90) == 0x90);
static_assert(offsetof(Class_008B24E4, field_94) == 0x94);
static_assert(offsetof(Class_008B24E4, field_9c) == 0x9c);
static_assert(offsetof(Class_008B24E4, field_a0) == 0xa0);
static_assert(offsetof(Class_008B24E4, field_a4) == 0xa4);
static_assert(offsetof(Class_008B24E4, field_ac) == 0xac);
static_assert(offsetof(Class_008B24E4, field_b0) == 0xb0);
static_assert(offsetof(Class_008B24E4, field_b4) == 0xb4);
static_assert(offsetof(Class_008B24E4, field_bc) == 0xbc);
static_assert(offsetof(Class_008B24E4, field_c0) == 0xc0);
static_assert(offsetof(Class_008B24E4, field_c4) == 0xc4);
static_assert(offsetof(Class_008B24E4, field_cc) == 0xcc);
static_assert(offsetof(Class_008B24E4, field_d0) == 0xd0);
static_assert(offsetof(Class_008B24E4, field_d4) == 0xd4);
static_assert(offsetof(Class_008B24E4, field_d8) == 0xd8);
static_assert(offsetof(Class_008B24E4, field_e4) == 0xe4);
static_assert(offsetof(Class_008B24E4, field_f0) == 0xf0);
static_assert(offsetof(Class_008B24E4, field_130) == 0x130);
static_assert(offsetof(Class_008B24E4, field_134) == 0x134);
static_assert(offsetof(Class_008B24E4, field_13c) == 0x13c);
static_assert(offsetof(Class_008B24E4, field_144) == 0x144);
static_assert(offsetof(Class_008B24E4, field_14c) == 0x14c);
static_assert(offsetof(Class_008B24E4, field_150) == 0x150);
static_assert(offsetof(Class_008B24E4, field_154) == 0x154);
static_assert(offsetof(Class_008B24E4, field_158) == 0x158);
static_assert(offsetof(Class_008B24E4, field_15c) == 0x15c);
static_assert(offsetof(Class_008B24E4, field_15d) == 0x15d);
static_assert(offsetof(Class_008B24E4, field_164) == 0x164);
static_assert(offsetof(Class_008B24E4, field_1c4) == 0x1c4);
static_assert(offsetof(Class_008B24E4, field_1c8) == 0x1c8);
static_assert(offsetof(Class_008B24E4, field_1cc) == 0x1cc);
static_assert(offsetof(Class_008B24E4, field_1d0) == 0x1d0);
static_assert(offsetof(Class_008B24E4, field_1d8) == 0x1d8);
static_assert(offsetof(Class_008B24E4, field_1dc) == 0x1dc);
static_assert(offsetof(Class_008B24E4, field_1e0) == 0x1e0);
static_assert(offsetof(Class_008B24E4, field_1e4) == 0x1e4);
static_assert(offsetof(Class_008B24E4, field_1e8) == 0x1e8);
static_assert(offsetof(Class_008B24E4, field_1ec) == 0x1ec);
static_assert(offsetof(Class_008B24E4, field_1f0) == 0x1f0);
static_assert(offsetof(Class_008B24E4, field_1f4) == 0x1f4);
static_assert(offsetof(Class_008B24E4, field_1f8) == 0x1f8);
static_assert(offsetof(Class_008B24E4, field_1fc) == 0x1fc);
static_assert(offsetof(Class_008B24E4, field_200) == 0x200);
static_assert(offsetof(Class_008B24E4, field_204) == 0x204);
static_assert(offsetof(Class_008B24E4, field_208) == 0x208);
static_assert(offsetof(Class_008B24E4, field_20c) == 0x20c);
static_assert(offsetof(Class_008B24E4, field_228) == 0x228);
static_assert(offsetof(Class_008B24E4, field_22c) == 0x22c);
static_assert(offsetof(Class_008B24E4, field_238) == 0x238);
static_assert(offsetof(Class_008B24E4, field_23c) == 0x23c);
static_assert(offsetof(Class_008B24E4, field_240) == 0x240);
static_assert(offsetof(Class_008B24E4, field_244) == 0x244);
static_assert(offsetof(Class_008B24E4, field_248) == 0x248);
static_assert(offsetof(Class_008B24E4, field_24c) == 0x24c);
static_assert(offsetof(Class_008B24E4, field_250) == 0x250);
static_assert(offsetof(Class_008B24E4, field_254) == 0x254);
static_assert(sizeof(Class_008B24E4) == 0x258);

}  // namespace nfs::audio
