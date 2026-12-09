#include "game/audio/vehicle/vehicle_sound_state.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"

namespace nfs::audio {

void VehicleSoundState::ReleaseOwned(VehicleSoundState* self) {
    // Native scalar route uses CRT release652B00, with no held-self null gate.
    ::nfs::memory::runtime::Release(self);
}

VehicleSoundState* VehicleSoundState::Delete(
    VehicleSoundState* self, const volatile unsigned& flags) {
    self->Destroy();
    // Original public S4 is tested as a BYTE only after the owned destructor.
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        ReleaseOwned(self);
    }
    return self;
}

// Native4CB060 whole30bytes: TC1/late S4 BYTE/full held self/RET4.
// Physical original-S4 identity is a mandatory emitted gate for this C++ formal.
VehicleSoundState* NFS_THISCALL VehicleSoundState::DeleteNative(VehicleSoundState* self, unsigned flags) {
    return Delete(self, flags);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004cb060, nfs::audio::VehicleSoundState::DeleteNative);
NFS_DIAGNOSTIC_CODE(0x004cb060, nfs::audio::VehicleSoundState::DeleteNative);
