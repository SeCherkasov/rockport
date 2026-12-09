#pragma once

#include <cstddef>

namespace nfs::audio {

// CARSFX_DualGinsuEng, as its methods read it. Offsets are from the bodies at
// 0x004EEA00; the size is not known (no constructor read).
// +0x18 and +0x2C are from 0x004E8A40.
struct CARSFX_DualGinsuEng {
    unsigned char pad_0[0x10];
    void* field_10;
    unsigned char pad_14[0x4];
    void* field_18;
    unsigned char pad_1c[0x10];
    int field_2c;
    unsigned char pad_30[0xc];
    float field_3c;
    void* field_40;
    void* field_44;
    unsigned char pad_48[0x4];
    unsigned char field_4c;
    unsigned char pad_4d[0xb];
    void* field_58;
    unsigned char pad_5c[0xc];
    void* field_68;
    unsigned char pad_6c[0x4];
    void* field_70;
    unsigned char pad_74[0xc];
    void* field_80;
    unsigned char pad_84[0x4];
    int field_88;
    int field_8c;
};

static_assert(offsetof(CARSFX_DualGinsuEng, field_10) == 0x10);
static_assert(offsetof(CARSFX_DualGinsuEng, field_18) == 0x18);
static_assert(offsetof(CARSFX_DualGinsuEng, field_2c) == 0x2c);
static_assert(offsetof(CARSFX_DualGinsuEng, field_3c) == 0x3c);
static_assert(offsetof(CARSFX_DualGinsuEng, field_40) == 0x40);
static_assert(offsetof(CARSFX_DualGinsuEng, field_44) == 0x44);
static_assert(offsetof(CARSFX_DualGinsuEng, field_4c) == 0x4c);
static_assert(offsetof(CARSFX_DualGinsuEng, field_58) == 0x58);
static_assert(offsetof(CARSFX_DualGinsuEng, field_68) == 0x68);
static_assert(offsetof(CARSFX_DualGinsuEng, field_70) == 0x70);
static_assert(offsetof(CARSFX_DualGinsuEng, field_80) == 0x80);
static_assert(offsetof(CARSFX_DualGinsuEng, field_88) == 0x88);
static_assert(offsetof(CARSFX_DualGinsuEng, field_8c) == 0x8c);

}  // namespace nfs::audio
