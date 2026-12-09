#include "game/audio/legacy/sound_audioevent.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"

namespace nfs::audio {

void Sound_AudioEvent::ReleaseOwned(Sound_AudioEvent* self) {
    // Native scalar route uses CRT release652B00, with no held-self null gate.
    ::nfs::memory::runtime::Release(self);
}

Sound_AudioEvent* Sound_AudioEvent::Delete(
    Sound_AudioEvent* self, const volatile unsigned& flags) {
    self->Destroy();
    // Original public S4 is tested as a BYTE only after the owned destructor.
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        ReleaseOwned(self);
    }
    return self;
}

// Native4B8860 whole30bytes: TC1/late S4 BYTE/full held self/RET4.
// Physical original-S4 identity is a mandatory emitted gate for this C++ formal.
Sound_AudioEvent* NFS_THISCALL Sound_AudioEvent::DeleteNative(Sound_AudioEvent* self, unsigned flags) {
    return Delete(self, flags);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b8860, nfs::audio::Sound_AudioEvent::DeleteNative);
NFS_DIAGNOSTIC_CODE(0x004b8860, nfs::audio::Sound_AudioEvent::DeleteNative);
