#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::render {

// EmitterGroup, as its methods read it. Offsets are from the bodies at
// 0x00503A90, 0x00503C00, 0x00508060, 0x00508BA0, 0x005094C0, 0x0050AF90,
// 0x0050C260, 0x0050C650; the full size is not known.
// The fields at +0x60, +0x6C are from the body at 0x004FF180.
struct EmitterGroup {
    EmitterGroup* Initialize(int collectionKey, int flags);
    bool BindCollection();
    bool CreateEmitters();
    void SetInheritedVelocity(const float* velocity);
    unsigned ParticleCount() const;
    int MakeOneShot(unsigned char forced);
    void SetTransform(const void* matrix);
    void EnableEmission();
    void DisableEmission();
    static void* NFS_THISCALL SetCompletionCallback(EmitterGroup* group, void* context,
                                                    unsigned callbackAddress);
    void ClearCompletionCallback();
    void ClearEmitters();
    void UnloadEmitters(bool killParticles);
    void ReleaseResources();
    // Preserve the frame time word until an emitter actually needs arithmetic.
    void Update(unsigned timeStepBits);

    unsigned char* field_0;
    unsigned char* field_4;
    unsigned char* field_8;
    void* field_c;
    unsigned char pad_10[0x8];
    unsigned field_18;
    unsigned short field_1c;
    unsigned char pad_1e[0x2];
    float field_20;
    float field_24;
    float field_28;
    float field_2c;
    float field_30;
    float field_34;
    float field_38;
    float field_3c;
    float field_40;
    float field_44;
    float field_48;
    float field_4c;
    float field_50;
    float field_54;
    float field_58;
    float field_5c;
    unsigned field_60;
    unsigned field_64;
    float field_68;
    unsigned field_6c;
    void* field_70;
    int field_74;
    int field_78;
    int field_7c;
};
static_assert(offsetof(EmitterGroup, field_0) == 0x0);
static_assert(offsetof(EmitterGroup, field_4) == 0x4);
static_assert(offsetof(EmitterGroup, field_8) == 0x8);
static_assert(offsetof(EmitterGroup, field_c) == 0xc);
static_assert(offsetof(EmitterGroup, field_18) == 0x18);
static_assert(offsetof(EmitterGroup, field_1c) == 0x1c);
static_assert(offsetof(EmitterGroup, field_20) == 0x20);
static_assert(offsetof(EmitterGroup, field_24) == 0x24);
static_assert(offsetof(EmitterGroup, field_28) == 0x28);
static_assert(offsetof(EmitterGroup, field_2c) == 0x2c);
static_assert(offsetof(EmitterGroup, field_30) == 0x30);
static_assert(offsetof(EmitterGroup, field_34) == 0x34);
static_assert(offsetof(EmitterGroup, field_38) == 0x38);
static_assert(offsetof(EmitterGroup, field_3c) == 0x3c);
static_assert(offsetof(EmitterGroup, field_40) == 0x40);
static_assert(offsetof(EmitterGroup, field_44) == 0x44);
static_assert(offsetof(EmitterGroup, field_48) == 0x48);
static_assert(offsetof(EmitterGroup, field_4c) == 0x4c);
static_assert(offsetof(EmitterGroup, field_50) == 0x50);
static_assert(offsetof(EmitterGroup, field_54) == 0x54);
static_assert(offsetof(EmitterGroup, field_58) == 0x58);
static_assert(offsetof(EmitterGroup, field_5c) == 0x5c);
static_assert(offsetof(EmitterGroup, field_60) == 0x60);
static_assert(offsetof(EmitterGroup, field_64) == 0x64);
static_assert(offsetof(EmitterGroup, field_68) == 0x68);
static_assert(offsetof(EmitterGroup, field_6c) == 0x6c);
static_assert(offsetof(EmitterGroup, field_70) == 0x70);
static_assert(offsetof(EmitterGroup, field_74) == 0x74);
static_assert(offsetof(EmitterGroup, field_78) == 0x78);
static_assert(offsetof(EmitterGroup, field_7c) == 0x7c);

}  // namespace nfs::render
