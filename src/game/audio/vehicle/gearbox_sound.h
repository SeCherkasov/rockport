#if defined(__x86_64__)
#pragma once
#include "game/audio/vehicle/gearbox_sound_computation.h"
namespace nfs::audio {
struct GearboxSound : GearboxSoundRuntime {
    void Update();
    void PlayShift();
    void PlayAttributeShift();
    void PlayDisengage();
    void PlaySecondDisengage();
    void PlayWhine();
    void PlayBrakeMash();
    void BuildExtraVoice();
    void PublishLimit();
    void SilenceVoices();
};
}
#else
#pragma once
#include <cstddef>
#include "game/audio/controllers/sound_controller.h"
#include "game/attrib/collections/collection_handle.h"
namespace nfs::audio {
struct ShiftSoundController;
// CARSFX_Shift storage: factory 4f79f0 allocates exactly 0x58 bytes.
struct __attribute__((may_alias)) GearboxSound {
    SoundController base;
    unsigned unk_20;
    void* unk_24;
    void* shiftVoice;
    void* brakeVoice;
    void* extraVoice;
    void* attributeVoice;
    void* disengageVoice;
    void* secondDisengageVoice;
    void* whineVoice;
    unsigned unk_44;
    ShiftSoundController* shifting;
    unsigned unk_4c;
    void* settings;
    attrib::CollectionHandle* attributes;

    GearboxSound* Initialize();
    void Update();
    void PlayShift();
    void PlayAttributeShift();
    void PlayWhine();
    void PlayDisengage();
    void PlaySecondDisengage();
    void BuildExtraVoice();
    void PublishLimit();
    void* MarkPackedStateDirty();
    void SilenceVoices();
    void ReleaseVoices();
    void PublishAttributes();
    void PlayBrakeMash();
    void Destroy();
    GearboxSound* Delete(unsigned flags);
    void* PackedState() const { return reinterpret_cast<void*>(base.unk_10); }
};
static_assert(sizeof(GearboxSound) == 0x58);
static_assert(offsetof(GearboxSound, base) == 0);
static_assert(offsetof(GearboxSound, shiftVoice) == 0x28);
static_assert(offsetof(GearboxSound, extraVoice) == 0x30);
static_assert(offsetof(GearboxSound, attributeVoice) == 0x34);
static_assert(offsetof(GearboxSound, disengageVoice) == 0x38);
static_assert(offsetof(GearboxSound, secondDisengageVoice) == 0x3c);
static_assert(offsetof(GearboxSound, whineVoice) == 0x40);
static_assert(offsetof(GearboxSound, shifting) == 0x48);
static_assert(offsetof(GearboxSound, settings) == 0x50);
static_assert(offsetof(GearboxSound, attributes) == 0x54);
}  // namespace nfs::audio

#endif
