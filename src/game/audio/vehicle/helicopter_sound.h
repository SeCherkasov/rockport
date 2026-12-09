#if defined(__x86_64__)
#pragma once
#include "game/audio/vehicle/helicopter_sound_computation.h"
namespace nfs::audio { struct SFXCTL_Helicopter : HelicopterControllerRuntime { static void DetachOwner(SFXCTL_Helicopter*); static void UpdateParams(SFXCTL_Helicopter*, unsigned); }; }
#else
#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {

// SFXCTL_Helicopter, as its methods read it. Offsets are from the bodies at
// 0x004BFA30; the size is not known.
struct SFXCTL_Helicopter {
    static void NFS_THISCALL DetachOwner(SFXCTL_Helicopter* self);
    static void NFS_THISCALL UpdateParams(SFXCTL_Helicopter* self, unsigned unread);

    unsigned char pad_0[0x28];
    void* owner;
    unsigned char pad_2c[0x4];
    float field_30;
    float field_34;
    float field_38;
    unsigned char pad_3c[0x4];
    float field_40;
    float field_44;
    float field_48;
    unsigned char pad_4c[0x8];
    float field_54;
    float field_58;
    unsigned char pad_5c[0x4];
    float field_60;
    float field_64;
    unsigned field_68;

private:
    void PublishOwnerFrame(void* owner);
};
static_assert(offsetof(SFXCTL_Helicopter, owner) == 0x28);
static_assert(offsetof(SFXCTL_Helicopter, field_30) == 0x30);
static_assert(offsetof(SFXCTL_Helicopter, field_34) == 0x34);
static_assert(offsetof(SFXCTL_Helicopter, field_38) == 0x38);
static_assert(offsetof(SFXCTL_Helicopter, field_40) == 0x40);
static_assert(offsetof(SFXCTL_Helicopter, field_44) == 0x44);
static_assert(offsetof(SFXCTL_Helicopter, field_48) == 0x48);
static_assert(offsetof(SFXCTL_Helicopter, field_54) == 0x54);
static_assert(offsetof(SFXCTL_Helicopter, field_58) == 0x58);
static_assert(offsetof(SFXCTL_Helicopter, field_60) == 0x60);
static_assert(offsetof(SFXCTL_Helicopter, field_64) == 0x64);
static_assert(offsetof(SFXCTL_Helicopter, field_68) == 0x68);

}  // namespace nfs::audio

#endif
