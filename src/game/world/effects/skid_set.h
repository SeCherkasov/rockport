#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::world {

// SkidSet, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
struct SkidSet {
    // Open the shared set pool and publish the original texture table.
    static void InitializeResources(unsigned count);
    static void ShutdownResources();

    // Recycle the oldest pooled set when necessary, then publish a new set.
    static void* Create(void* maker, const float* where, const float* other,
                        int kind, float intensity);
    // Remove one pooled set and its two ring memberships.
    static void ReleasePooled(void* set);
    static void NFS_THISCALL DestroyMembership(void* set);

    // Native construction, point continuation and rendering entry profiles.
    static void* NFS_THISCALL Initialize(void* storage, void* maker,
        const float* where, const float* other, int kind, float intensity);
    static int NFS_THISCALL AddSegment(void* storage, const float* point,
        const float* colour, int unread, float level);
    static void NFS_THISCALL Render(void* storage, void* owner, unsigned char lower);
    static void NFS_THISCALL ReadLastSegment(
        void* storage, void* point, float* offset);
    // Return the held maker pointer while clearing both link endpoints.
    static void* NFS_THISCALL DetachMaker(void* storage);

    unsigned char pad_0[0x10];
    float field_10;
    float field_14;
    float field_18;
    unsigned char pad_1c[0x4];
    float field_20;
    unsigned char* field_24;
    unsigned char pad_28[0x4];
    int* field_2c;
    unsigned field_30;
    unsigned char pad_34[0x1c];
    float field_50;
    float field_54;
    float field_58;
    unsigned char pad_5c[0x4];
    float field_60;
    float field_64;
    float field_68;
    unsigned char pad_6c[0x84];
    int field_f0;
    unsigned char pad_f4[0xc];
    float field_100;
    float field_104;
    float field_108;

private:
    void PublishSegment(void* segment, const float* point, const float* colour,
                        const float& length, const float& level);
    void EmitQuad(unsigned char* shape, unsigned char* node, void* owner,
                  unsigned char lower);
};
static_assert(offsetof(SkidSet, field_10) == 0x10);
static_assert(offsetof(SkidSet, field_14) == 0x14);
static_assert(offsetof(SkidSet, field_18) == 0x18);
static_assert(offsetof(SkidSet, field_20) == 0x20);
static_assert(offsetof(SkidSet, field_24) == 0x24);
static_assert(offsetof(SkidSet, field_2c) == 0x2c);
static_assert(offsetof(SkidSet, field_30) == 0x30);
static_assert(offsetof(SkidSet, field_50) == 0x50);
static_assert(offsetof(SkidSet, field_54) == 0x54);
static_assert(offsetof(SkidSet, field_58) == 0x58);
static_assert(offsetof(SkidSet, field_60) == 0x60);
static_assert(offsetof(SkidSet, field_64) == 0x64);
static_assert(offsetof(SkidSet, field_68) == 0x68);
static_assert(offsetof(SkidSet, field_f0) == 0xf0);
static_assert(offsetof(SkidSet, field_100) == 0x100);
static_assert(offsetof(SkidSet, field_104) == 0x104);
static_assert(offsetof(SkidSet, field_108) == 0x108);

}  // namespace nfs::world
