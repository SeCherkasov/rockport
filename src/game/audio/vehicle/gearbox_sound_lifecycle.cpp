#include "game/audio/state/sound_dispatch_tables.h"
#include "game/audio/vehicle/gearbox_sound.h"
#include "game/audio/legacy/audiomem.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
int NFS_THISCALL Guarded_831782(void*);
int RegisterUnderMutex(void*);

namespace {
using RawPointer __attribute__((may_alias)) = void*;

void ReleaseVoice(void* volatile& slot) {
    void* const node = slot;
    if (node == nullptr) {
        return;
    }
    void* const handle = *static_cast<RawPointer const volatile*>(node);
    if (handle != nullptr) {
        Guarded_831782(handle);
    }
    RegisterUnderMutex(node);
    slot = nullptr;
}

struct Destruction {
    GearboxSound* sound;
    volatile bool basePending;
};

void DestroyMembers(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    work.sound->ReleaseVoices();
    // The base owns the unregister/restore stage once it is entered.
    work.basePending = false;
    work.sound->base.Destroy();
}

void UnwindMembers(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    if (work.basePending) {
        work.basePending = false;
        work.sound->base.Destroy();
    }
}
}  // namespace

void GearboxSound::ReleaseVoices() {
    auto& sound = *static_cast<volatile GearboxSound*>(this);
    ReleaseVoice(sound.extraVoice);
    ReleaseVoice(sound.attributeVoice);
    ReleaseVoice(sound.shiftVoice);
    ReleaseVoice(sound.brakeVoice);
    ReleaseVoice(sound.disengageVoice);
    ReleaseVoice(sound.secondDisengageVoice);
    ReleaseVoice(sound.whineVoice);
}

void GearboxSound::Destroy() {
    static_cast<volatile GearboxSound*>(this)->base.vtable =
        static_cast<int>(::nfs::audio::kGearboxSoundDispatch.Address());
    // Native state zero runs the base destructor if a voice release unwinds.
    // State one belongs to SoundController::Destroy and restores its base table.
    Destruction work{this, true};
    platform::RunWithRuntimeCleanup(DestroyMembers, UnwindMembers, &work);
}

GearboxSound* GearboxSound::Delete(unsigned flags) {
    Destroy();
    if ((flags & 1) != 0) {
        Free(this);
    }
    return this;
}
}  // namespace nfs::audio
