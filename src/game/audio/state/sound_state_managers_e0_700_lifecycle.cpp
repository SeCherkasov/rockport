#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/state/sound_state_managers_e0_700.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

SoundStateManager8986E0* SoundStateManager8986E0::Construct() {
    auto* const fields = static_cast<volatile SoundStateManager8986E0*>(this);
    fields->managerKind = 0;
    fields->stateCount = 0;
    fields->elapsed = 0;
    fields->stepWord = 0;
    fields->enteredWorld = 0;
    fields->firstState = nullptr;
    fields->vtable = NFS_AT_INT(rdata_008985D0, 0x110);
    return this;
}

void SoundStateManager8986E0::Destroy() {
    static_cast<volatile SoundStateManager8986E0*>(this)->vtable =
        NFS_AT_INT(soundObjectBaseDispatch);
}

SoundStateManager8986E0* SoundStateManager8986E0::Delete(
    const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        Free(this);
    }
    return this;
}

SoundStateManager898700* SoundStateManager898700::Construct() {
    auto* const fields = static_cast<volatile SoundStateManager898700*>(this);
    fields->managerKind = 0;
    fields->stateCount = 0;
    fields->elapsed = 0;
    fields->stepWord = 0;
    fields->enteredWorld = 0;
    fields->firstState = nullptr;
    fields->vtable = NFS_AT_INT(rdata_008985D0, 0x130);
    return this;
}

void SoundStateManager898700::Destroy() {
    static_cast<volatile SoundStateManager898700*>(this)->vtable =
        NFS_AT_INT(soundObjectBaseDispatch);
}

SoundStateManager898700* SoundStateManager898700::Delete(
    const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        Free(this);
    }
    return this;
}

}  // namespace nfs::audio
