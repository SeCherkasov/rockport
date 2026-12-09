#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {

// Effects, as its methods read it. Offsets are from the bodies at
// 0x0069B900, 0x006A7BD0; native deleting entry6A79F0 frees 0xEC bytes.
// +0x58, +0x70, +0x78, +0x88, +0x8C, +0x90, +0xDC are from the bodies at
// 0x0069BA10, 0x006A7A20.
struct Effects {
    static void* NFS_THISCALL ConstructEntry(void* storage, void* parameters);
    static void* NFS_THISCALL DestroyEntry(void* storage);
    static void* NFS_THISCALL DeleteEntry(void* storage, unsigned flags);
    static void* NFS_THISCALL DeleteInterfaceEntry(void* storage, unsigned flags);
    static void* DeleteIncoming(Effects*, const volatile unsigned char* flags);

    // Both entries borrow their original argument homes: speed squared,
    // thresholds and impact share overwrite native incoming cells.
    static unsigned char NFS_THISCALL EmitContinuous(
        void*, void* context, void* origin, const float* velocity,
        const float* heading, unsigned key, void* lookupKey);
    static unsigned char NFS_THISCALL EmitImpact(
        void*, void* context, float amount, const void* origin,
        const float* velocity, const float* heading, unsigned key, void* lookupKey);
    static unsigned char EmitContinuousIncoming(Effects*, volatile unsigned*);
    static unsigned char EmitImpactIncoming(Effects*, volatile unsigned*);

    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x28];
    void* field_34;
    unsigned char pad_38[0x10];
    unsigned field_48;
    void* volatile collisionBody;
    unsigned char field_50;
    unsigned char pad_51[0x7];
    unsigned field_58;
    unsigned char pad_5c[0xc];
    float field_68;
    float field_6c;
    unsigned char field_70;
    unsigned char pad_71[0x7];
    unsigned field_78;
    unsigned char pad_7c[0xc];
    unsigned field_88;
    unsigned field_8c;
    unsigned char field_90;
    unsigned char pad_91[0x4b];
    unsigned char field_dc;
    unsigned char pad_dd[0xb];
    unsigned field_e8;

private:
    struct Construction;
    struct Destruction;
    struct ContinuousEmission;
    struct ImpactEmission;
};
static_assert(sizeof(Effects) == 0xec);
static_assert(offsetof(Effects, field_0) == 0x0);
static_assert(offsetof(Effects, field_8) == 0x8);
static_assert(offsetof(Effects, field_34) == 0x34);
static_assert(offsetof(Effects, field_48) == 0x48);
static_assert(offsetof(Effects, collisionBody) == 0x4c);
static_assert(offsetof(Effects, field_50) == 0x50);
static_assert(offsetof(Effects, field_58) == 0x58);
static_assert(offsetof(Effects, field_68) == 0x68);
static_assert(offsetof(Effects, field_6c) == 0x6c);
static_assert(offsetof(Effects, field_70) == 0x70);
static_assert(offsetof(Effects, field_78) == 0x78);
static_assert(offsetof(Effects, field_88) == 0x88);
static_assert(offsetof(Effects, field_8c) == 0x8c);
static_assert(offsetof(Effects, field_90) == 0x90);
static_assert(offsetof(Effects, field_dc) == 0xdc);
static_assert(offsetof(Effects, field_e8) == 0xe8);

}  // namespace nfs::car
