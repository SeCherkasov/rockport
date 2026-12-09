#include "game/audio/state/sound_state_manager.h"
#include "game/memory/allocation/heap.h"
#include "core/hook.h"

namespace nfs::audio {

void SoundStateManager::ReleaseOwned(SoundStateManager* self) {
    // Native tests held self only after testing the late flags byte.
    if (self != nullptr) ::nfs::memory::HeapFree(self);
}

SoundStateManager* SoundStateManager::Delete(
    SoundStateManager* self, const volatile unsigned& flags) {
    self->Destroy();
    // Read just the native low byte, after the complete owned destructor call.
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        ReleaseOwned(self);
    }
    return self;
}

// Native4BA780 whole34bytes: TC1, original S4 BYTE late, full held self, RET4.
// The ordinary formal is borrowed; its actual public S4 identity is an emitted gate.
SoundStateManager* NFS_THISCALL SoundStateManager::DeleteNative(SoundStateManager* self, unsigned flags) {
    return Delete(self, flags);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ba780, nfs::audio::SoundStateManager::DeleteNative);
NFS_DIAGNOSTIC_CODE(0x004ba780, nfs::audio::SoundStateManager::DeleteNative);
