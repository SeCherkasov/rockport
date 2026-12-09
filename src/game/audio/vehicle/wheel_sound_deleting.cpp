#include "game/audio/vehicle/wheel_sound_controller.h"
#include "game/memory/allocation/heap.h"
#include "core/hook.h"

namespace nfs::audio {

void WheelSoundController::ReleaseOwned(WheelSoundController* self) {
    // Native tests held self only after testing the late flags byte.
    if (self != nullptr) ::nfs::memory::HeapFree(self);
}

WheelSoundController* WheelSoundController::Delete(
    WheelSoundController* self, const volatile unsigned& flags) {
    self->Destroy();
    // Read just the native low byte, after the complete owned destructor call.
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        ReleaseOwned(self);
    }
    return self;
}

// Native4BB450 whole34bytes: TC1, original S4 BYTE late, full held self, RET4.
// The ordinary formal is borrowed; its actual public S4 identity is an emitted gate.
WheelSoundController* NFS_THISCALL WheelSoundController::DeleteNative(WheelSoundController* self, unsigned flags) {
    return Delete(self, flags);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004bb450, nfs::audio::WheelSoundController::DeleteNative);
NFS_DIAGNOSTIC_CODE(0x004bb450, nfs::audio::WheelSoundController::DeleteNative);
