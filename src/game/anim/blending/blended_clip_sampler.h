#pragma once

#include <cstddef>

namespace nfs::anim {

// The class whose vtable is at 0x00895B20 (the constructor 0x0049A4D0 and
// the destructor 0x004A67C0 store it), as its methods read it. Offsets are
// from the bodies at 0x004AA190 and 0x004AA310 (slots 6 and 8). The blend
// weight +0x28 is read as a float and passed on as a word, so it stays At<>.
// The size is 0x80: the deleting destructor 0x004A9990 (slot 0) hands that
// to the sized free behind 0x008EE4D4.
// +0x24, +0x58, +0x5C, +0x60, +0x64, +0x68 are from the bodies at
// 0x0049A540, 0x004A99C0.
struct BlendedClipSampler {
    unsigned char pad_0[0x10];
    void** field_10;
    void* field_14;
    void* field_18;
    void* field_1c;
    void* field_20;
    unsigned field_24;
    unsigned char pad_28[0x8];
    int field_30;
    void* field_34;
    float field_38;
    float field_3c;
    float field_40;
    float field_44;
    float field_48;
    unsigned field_4c;
    float field_50;
    unsigned char pad_54[0x4];
    unsigned field_58;
    unsigned field_5c;
    unsigned field_60;
    unsigned field_64;
    unsigned char field_68;
    unsigned char pad_69[0x17];
};
static_assert(offsetof(BlendedClipSampler, field_10) == 0x10);
static_assert(offsetof(BlendedClipSampler, field_14) == 0x14);
static_assert(offsetof(BlendedClipSampler, field_18) == 0x18);
static_assert(offsetof(BlendedClipSampler, field_1c) == 0x1c);
static_assert(offsetof(BlendedClipSampler, field_20) == 0x20);
static_assert(offsetof(BlendedClipSampler, field_24) == 0x24);
static_assert(offsetof(BlendedClipSampler, field_30) == 0x30);
static_assert(offsetof(BlendedClipSampler, field_34) == 0x34);
static_assert(offsetof(BlendedClipSampler, field_38) == 0x38);
static_assert(offsetof(BlendedClipSampler, field_3c) == 0x3c);
static_assert(offsetof(BlendedClipSampler, field_40) == 0x40);
static_assert(offsetof(BlendedClipSampler, field_44) == 0x44);
static_assert(offsetof(BlendedClipSampler, field_48) == 0x48);
static_assert(offsetof(BlendedClipSampler, field_4c) == 0x4c);
static_assert(offsetof(BlendedClipSampler, field_50) == 0x50);
static_assert(offsetof(BlendedClipSampler, field_58) == 0x58);
static_assert(offsetof(BlendedClipSampler, field_5c) == 0x5c);
static_assert(offsetof(BlendedClipSampler, field_60) == 0x60);
static_assert(offsetof(BlendedClipSampler, field_64) == 0x64);
static_assert(offsetof(BlendedClipSampler, field_68) == 0x68);
static_assert(sizeof(BlendedClipSampler) == 0x80);

}  // namespace nfs::anim
