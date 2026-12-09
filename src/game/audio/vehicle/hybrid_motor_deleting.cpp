#include "game/audio/vehicle/hybrid_motor_controller.h"
#include "game/memory/allocation/heap.h"
#include "core/hook.h"

namespace nfs::audio {

void HybridMotorController::ReleaseOwned(HybridMotorController* self) {
    // Native tests held self only after testing the late flags byte.
    if (self != nullptr) ::nfs::memory::HeapFree(self);
}

HybridMotorController* HybridMotorController::Delete(
    HybridMotorController* self, const volatile unsigned& flags) {
    self->Destroy();
    // Read just the native low byte, after the complete owned destructor call.
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        ReleaseOwned(self);
    }
    return self;
}

// Native4BD130 whole34bytes: TC1, original S4 BYTE late, full held self, RET4.
// The ordinary formal is borrowed; its actual public S4 identity is an emitted gate.
HybridMotorController* NFS_THISCALL HybridMotorController::DeleteNative(HybridMotorController* self, unsigned flags) {
    return Delete(self, flags);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004bd130, nfs::audio::HybridMotorController::DeleteNative);
NFS_DIAGNOSTIC_CODE(0x004bd130, nfs::audio::HybridMotorController::DeleteNative);
