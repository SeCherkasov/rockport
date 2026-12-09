#pragma once

#include "core/original.h"

#include <cstddef>
#include "game/audio/vehicle/wheel_sound_record.h"

namespace nfs::audio {

// Observed 0x25c-byte prefix; the caller allocates 0x260 bytes.
// Unknown state retains its legacy offset name for unconverted consumers.
struct VehicleSoundState {
    float field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    unsigned char pad_10[0x40];
    float field_50;
    float field_54;
    unsigned field_58;
    unsigned char pad_5c[0x4];
    unsigned field_60;
    unsigned char pad_64[0xc];
    float field_70;
    float field_74;
    unsigned field_78;
    unsigned char pad_7c[0x4];
    unsigned field_80;
    unsigned char pad_84[0x1c];
    unsigned field_a0;
    unsigned char pad_a4[0xc];
    unsigned char field_b0;
    unsigned char pad_b1[0x3];
    int field_b4;
    unsigned field_b8;
    WheelSoundRecord wheels[4];
    unsigned short field_1cc;
    unsigned short field_1ce;
    unsigned field_1d0;
    unsigned field_1d4;
    unsigned field_1d8;
    unsigned field_1dc;
    unsigned field_1e0;
    unsigned field_1e4;
    unsigned field_1e8;
    unsigned field_1ec;
    int field_1f0;
    int field_1f4;
    unsigned char field_1f8;
    unsigned char pad_1f9[0x3];
    int field_1fc;
    attrib::CollectionHandle owner;
    attrib::CollectionHandle audio;
    int field_228;
    unsigned char field_22c;
    unsigned char field_22d;
    unsigned char pad_22e[0x2];
    void* field_230;
    void* field_234;
    unsigned field_238;
    unsigned field_23c;
    unsigned field_240;
    unsigned field_244;
    unsigned field_248;
    unsigned char pad_24c[0x4];
    int field_250;
    unsigned field_254;
    int field_258;

    static VehicleSoundState* Delete(VehicleSoundState* self, const volatile unsigned& flags)
        __attribute__((force_align_arg_pointer, noipa));
    static void ReleaseOwned(VehicleSoundState* self) __attribute__((noipa));
    static VehicleSoundState* NFS_THISCALL DeleteNative(VehicleSoundState* self, unsigned flags)
        __attribute__((force_align_arg_pointer, noipa,
                       optimize("no-optimize-sibling-calls")));

    VehicleSoundState* Initialize(attrib::Collection* source, int kind, void* registryKey, void* context);
    void Destroy();
    attrib::CollectionHandle* BindWheelTerrain(attrib::CollectionHandle* result, unsigned index);
    attrib::CollectionHandle* BindPreviousWheelTerrain(attrib::CollectionHandle* result, unsigned index);
    int WheelsOnGround() const;
    static VehicleSoundState* Find(void* registryKey);
};
static_assert(offsetof(VehicleSoundState, field_0) == 0x0);
static_assert(offsetof(VehicleSoundState, field_4) == 0x4);
static_assert(offsetof(VehicleSoundState, field_8) == 0x8);
static_assert(offsetof(VehicleSoundState, field_c) == 0xc);
static_assert(offsetof(VehicleSoundState, field_50) == 0x50);
static_assert(offsetof(VehicleSoundState, field_54) == 0x54);
static_assert(offsetof(VehicleSoundState, field_58) == 0x58);
static_assert(offsetof(VehicleSoundState, field_60) == 0x60);
static_assert(offsetof(VehicleSoundState, field_70) == 0x70);
static_assert(offsetof(VehicleSoundState, field_74) == 0x74);
static_assert(offsetof(VehicleSoundState, field_78) == 0x78);
static_assert(offsetof(VehicleSoundState, field_80) == 0x80);
static_assert(offsetof(VehicleSoundState, field_a0) == 0xa0);
static_assert(offsetof(VehicleSoundState, field_b0) == 0xb0);
static_assert(offsetof(VehicleSoundState, field_b4) == 0xb4);
static_assert(offsetof(VehicleSoundState, field_b8) == 0xb8);
static_assert(offsetof(VehicleSoundState, wheels) == 0xbc);
static_assert(offsetof(VehicleSoundState, field_1cc) == 0x1cc);
static_assert(offsetof(VehicleSoundState, field_1ce) == 0x1ce);
static_assert(offsetof(VehicleSoundState, field_1d0) == 0x1d0);
static_assert(offsetof(VehicleSoundState, field_1d4) == 0x1d4);
static_assert(offsetof(VehicleSoundState, field_1d8) == 0x1d8);
static_assert(offsetof(VehicleSoundState, field_1dc) == 0x1dc);
static_assert(offsetof(VehicleSoundState, field_1e0) == 0x1e0);
static_assert(offsetof(VehicleSoundState, field_1e4) == 0x1e4);
static_assert(offsetof(VehicleSoundState, field_1e8) == 0x1e8);
static_assert(offsetof(VehicleSoundState, field_1ec) == 0x1ec);
static_assert(offsetof(VehicleSoundState, field_1f0) == 0x1f0);
static_assert(offsetof(VehicleSoundState, field_1f4) == 0x1f4);
static_assert(offsetof(VehicleSoundState, field_1f8) == 0x1f8);
static_assert(offsetof(VehicleSoundState, field_1fc) == 0x1fc);
static_assert(offsetof(VehicleSoundState, field_228) == 0x228);
static_assert(offsetof(VehicleSoundState, field_22c) == 0x22c);
static_assert(offsetof(VehicleSoundState, field_22d) == 0x22d);
static_assert(offsetof(VehicleSoundState, field_230) == 0x230);
static_assert(offsetof(VehicleSoundState, field_234) == 0x234);
static_assert(offsetof(VehicleSoundState, field_238) == 0x238);
static_assert(offsetof(VehicleSoundState, field_23c) == 0x23c);
static_assert(offsetof(VehicleSoundState, field_240) == 0x240);
static_assert(offsetof(VehicleSoundState, field_244) == 0x244);
static_assert(offsetof(VehicleSoundState, field_248) == 0x248);
static_assert(offsetof(VehicleSoundState, field_250) == 0x250);
static_assert(offsetof(VehicleSoundState, field_254) == 0x254);
static_assert(offsetof(VehicleSoundState, field_258) == 0x258);

static_assert(offsetof(VehicleSoundState, owner) == 0x200);
static_assert(offsetof(VehicleSoundState, audio) == 0x214);
static_assert(sizeof(VehicleSoundState) == 0x25c);
}  // namespace nfs::audio
