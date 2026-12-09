#pragma once

#include <cstddef>

namespace nfs::car {

// Existing DrawHeli storage view. Service fields are proven by 6A3BD0/6A3C30;
// the other borrowed offsets remain unchanged. Full size is not asserted.
struct __attribute__((may_alias)) DrawHeli {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x20];
    void* field_2c;
    unsigned char pad_30[0x4];
    void* field_34;
    unsigned char pad_38[0x8];
    void* field_40;
    unsigned char pad_44[0x4];
    void* field_48;
    unsigned field_4c;
    unsigned char pad_50[0x4];
    unsigned field_54;
    unsigned char pad_58[0x8];
    unsigned field_60;
    unsigned char pad_64[0x20];
    void* volatile serviceTask;
    unsigned char pad_88[0x44];
    unsigned char field_cc;
    unsigned char pad_cd[0xf];
    unsigned field_dc;
    unsigned char pad_e0[0xc];
    void* field_ec;
    unsigned char pad_f0[0x4];
    void* field_f4;
    unsigned char volatile serviceEnabled;
    unsigned char pad_f9[0x3];
    unsigned volatile serviceWord;
    void* volatile serviceSource;
    void* volatile serviceOwner;
    void* field_108;
};

static_assert(offsetof(DrawHeli, field_0) == 0x0);
static_assert(offsetof(DrawHeli, field_8) == 0x8);
static_assert(offsetof(DrawHeli, field_2c) == 0x2c);
static_assert(offsetof(DrawHeli, field_34) == 0x34);
static_assert(offsetof(DrawHeli, field_40) == 0x40);
static_assert(offsetof(DrawHeli, field_48) == 0x48);
static_assert(offsetof(DrawHeli, field_4c) == 0x4c);
static_assert(offsetof(DrawHeli, field_54) == 0x54);
static_assert(offsetof(DrawHeli, field_60) == 0x60);
static_assert(offsetof(DrawHeli, serviceTask) == 0x84);
static_assert(offsetof(DrawHeli, field_cc) == 0xcc);
static_assert(offsetof(DrawHeli, field_dc) == 0xdc);
static_assert(offsetof(DrawHeli, field_ec) == 0xec);
static_assert(offsetof(DrawHeli, field_f4) == 0xf4);
static_assert(offsetof(DrawHeli, serviceEnabled) == 0xf8);
static_assert(offsetof(DrawHeli, serviceWord) == 0xfc);
static_assert(offsetof(DrawHeli, serviceSource) == 0x100);
static_assert(offsetof(DrawHeli, serviceOwner) == 0x104);
static_assert(offsetof(DrawHeli, field_108) == 0x108);

}  // namespace nfs::car
