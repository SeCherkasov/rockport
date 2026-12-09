#pragma once
#if defined(__x86_64__)
#include "game/audio/controllers/master_volume_native.h"
#else
#include "core/original.h"
#include "game/audio/controllers/sound_controller.h"
namespace nfs::audio {
// Native 0x28-byte owner, table 896DB8. The parameter block is base.output.
struct __attribute__((may_alias)) MasterVolumeSoundController {
    SoundController base;
    unsigned unk_20;
    unsigned unk_24;
    MasterVolumeSoundController* Construct();
    void Destroy();
    static void NFS_THISCALL DestroyEntry(MasterVolumeSoundController*);
    static const void* NFS_THISCALL FactoryTag(const MasterVolumeSoundController*);
    static const char* NFS_THISCALL FactoryClassName(const MasterVolumeSoundController*);
    static void NFS_THISCALL EmptySlot1c(MasterVolumeSoundController*);
    MasterVolumeSoundController* Delete(const volatile unsigned& flags);
    static MasterVolumeSoundController* Create(volatile unsigned& placed);
    void Update();
    void UpdateChannelLevels();
    void UpdateModeFlags();
    void UpdateFinalLevels();
};
static_assert(sizeof(MasterVolumeSoundController) == 0x28);
static_assert(offsetof(MasterVolumeSoundController, unk_24) == 0x24);
void* NFS_THISCALL ConstructMasterVolume_4b5990(void* self);
}  // namespace nfs::audio

#endif
