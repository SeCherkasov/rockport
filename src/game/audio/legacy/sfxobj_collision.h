#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::audio {

// SFXObj_Collision, as its methods read it. Offsets are from the bodies at
// 0x004DD2E0, 0x004DD330, 0x004DD4B0, 0x004E6BC0, 0x004EF7F0; the size is
// not known (no constructor read).
struct SFXObj_Collision {
    unsigned char pad_0[0xc];
    void* field_c;
    void* field_10;
    void* field_14;
    unsigned char pad_18[0x10];
    void* field_28;
    void* field_2c;
    void* field_30;
    float field_34;
    unsigned char pad_38[0x4];
    void* field_3c;
    void* field_40;
    int field_44;
    int field_48;
    int field_4c;
    int field_50;
    unsigned char field_54;
    unsigned char pad_55[0x3];
    int field_58;
    unsigned char pad_5c[0x14];
    unsigned field_70;
    float field_74;
    float field_78;

    void NFS_THISCALL Refresh(float unused);

private:
    void ClearReflectionLevels();
    void UpdateCollisionReflection();
    void PublishCollisionPosition();
    static void AnnounceReflection(void* record);
};
static_assert(offsetof(SFXObj_Collision, field_c) == 0xc);
static_assert(offsetof(SFXObj_Collision, field_10) == 0x10);
static_assert(offsetof(SFXObj_Collision, field_14) == 0x14);
static_assert(offsetof(SFXObj_Collision, field_28) == 0x28);
static_assert(offsetof(SFXObj_Collision, field_2c) == 0x2c);
static_assert(offsetof(SFXObj_Collision, field_30) == 0x30);
static_assert(offsetof(SFXObj_Collision, field_34) == 0x34);
static_assert(offsetof(SFXObj_Collision, field_3c) == 0x3c);
static_assert(offsetof(SFXObj_Collision, field_40) == 0x40);
static_assert(offsetof(SFXObj_Collision, field_44) == 0x44);
static_assert(offsetof(SFXObj_Collision, field_48) == 0x48);
static_assert(offsetof(SFXObj_Collision, field_4c) == 0x4c);
static_assert(offsetof(SFXObj_Collision, field_50) == 0x50);
static_assert(offsetof(SFXObj_Collision, field_54) == 0x54);
static_assert(offsetof(SFXObj_Collision, field_58) == 0x58);
static_assert(offsetof(SFXObj_Collision, field_70) == 0x70);
static_assert(offsetof(SFXObj_Collision, field_74) == 0x74);
static_assert(offsetof(SFXObj_Collision, field_78) == 0x78);

}  // namespace nfs::audio
