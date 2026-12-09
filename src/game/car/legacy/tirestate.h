#pragma once
#include "core/original.h"

#include <cstddef>

namespace nfs::car {

// TireState, as its methods read it. Offsets are from the bodies at
// 0x00738D50, 0x00738F50, 0x007453A0, 0x00745580; `this` is the object
// itself in each. The size is not known.
struct TireState {
    static TireState* NFS_THISCALL Initialize(void* storage);
    static void NFS_THISCALL Destroy(void* storage);
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);
    static void NFS_THISCALL EmitGroundStrip(TireState* self, float strength,
        const float* heading, void* first, void* second, float width);

    // Stop every TireState maker, then clear the established owned-node list.
    static void StopAllSkids();

    unsigned field_0;
    void* field_4;
    unsigned char pad_8[0x8];
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned char field_20;
    unsigned char pad_21[0x2f];
    unsigned char field_50;
    unsigned char pad_51[0x7];
    unsigned field_58;
    unsigned field_5c;
    unsigned field_60;
    unsigned char pad_64[0x8];
    unsigned field_6c;
    unsigned field_70;
    unsigned char pad_74[0x8];
    unsigned field_7c;
    unsigned field_80;
    unsigned char field_84;
    unsigned char field_85;
    unsigned char pad_86[0x2];
    unsigned char field_88;
    unsigned char pad_89[0x3];
    unsigned field_8c;
    unsigned char pad_90[0xc];
    unsigned char field_9c;
    unsigned char pad_9d[0x3];
    unsigned field_a0;
    unsigned field_a4;
    unsigned field_a8;
    unsigned field_ac;
    unsigned field_b0;
    unsigned char field_b4;
    unsigned char pad_b5[0x3];
    unsigned field_b8;
    unsigned field_bc;
    unsigned field_c0;
    unsigned field_c4;
    unsigned field_c8;
    unsigned char field_cc;
    unsigned char pad_cd[0x3];
    unsigned field_d0;
    unsigned field_d4;
    unsigned field_d8;
    unsigned field_dc;
    unsigned field_e0;

private:
    static void BuildStripPlacement(float* placement, float* across, float* axis,
        const float* heading, void* first, void* second);
    struct Lifetime;
    static void ConstructBody(void* payload);
    static void DestroyBody(void* payload);
    static void ReleaseOne(void* payload);
    static void UnwindLifetime(void* payload);
};

static_assert(offsetof(TireState, field_0) == 0x0);
static_assert(offsetof(TireState, field_4) == 0x4);
static_assert(offsetof(TireState, field_10) == 0x10);
static_assert(offsetof(TireState, field_14) == 0x14);
static_assert(offsetof(TireState, field_18) == 0x18);
static_assert(offsetof(TireState, field_1c) == 0x1c);
static_assert(offsetof(TireState, field_20) == 0x20);
static_assert(offsetof(TireState, field_50) == 0x50);
static_assert(offsetof(TireState, field_58) == 0x58);
static_assert(offsetof(TireState, field_5c) == 0x5c);
static_assert(offsetof(TireState, field_60) == 0x60);
static_assert(offsetof(TireState, field_6c) == 0x6c);
static_assert(offsetof(TireState, field_70) == 0x70);
static_assert(offsetof(TireState, field_7c) == 0x7c);
static_assert(offsetof(TireState, field_80) == 0x80);
static_assert(offsetof(TireState, field_84) == 0x84);
static_assert(offsetof(TireState, field_85) == 0x85);
static_assert(offsetof(TireState, field_88) == 0x88);
static_assert(offsetof(TireState, field_8c) == 0x8c);
static_assert(offsetof(TireState, field_9c) == 0x9c);
static_assert(offsetof(TireState, field_a0) == 0xa0);
static_assert(offsetof(TireState, field_a4) == 0xa4);
static_assert(offsetof(TireState, field_a8) == 0xa8);
static_assert(offsetof(TireState, field_ac) == 0xac);
static_assert(offsetof(TireState, field_b0) == 0xb0);
static_assert(offsetof(TireState, field_b4) == 0xb4);
static_assert(offsetof(TireState, field_b8) == 0xb8);
static_assert(offsetof(TireState, field_bc) == 0xbc);
static_assert(offsetof(TireState, field_c0) == 0xc0);
static_assert(offsetof(TireState, field_c4) == 0xc4);
static_assert(offsetof(TireState, field_c8) == 0xc8);
static_assert(offsetof(TireState, field_cc) == 0xcc);
static_assert(offsetof(TireState, field_d0) == 0xd0);
static_assert(offsetof(TireState, field_d4) == 0xd4);
static_assert(offsetof(TireState, field_d8) == 0xd8);
static_assert(offsetof(TireState, field_dc) == 0xdc);
static_assert(offsetof(TireState, field_e0) == 0xe0);

}  // namespace nfs::car
