#include "game/audio/state/vehicle_sound_registries.h"
#include "game/audio/connections/sound_connection_services.h"
#include "game/audio/connections/car_sound_connection.h"
#include "game/audio/connections/heli_sound_connection.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/array/original_data/objects.h"
namespace nfs::audio {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x004BA940, 105 bytes. SoundConn::UpdateServices: every car connection in
// the vector 0x00913E74 (count 0x00913E7C) is updated (0x004B15E0,
// thiscall, `ret 0x4`, argument), then every helicopter connection in
// 0x00913ED4 (count 0x00913EDC) (0x004B1A10, same shape). Both ends are
// re-read after every call. Cdecl, one stack argument.
void UpdateSoundConnectionServices(unsigned value) {
    auto& connections = ::nfs::audio::CarSoundConnectionRegistry();
    for (void** it = reinterpret_cast<void**>(connections.data);
         it != reinterpret_cast<void**>(connections.data) + connections.count; ++it) {
        // Preserve the entry adapter's private raw argument slot per call.
        volatile unsigned deltaWord = value;
        static_cast<CarSoundConn*>(*it)->UpdateState(deltaWord);
    }
    for (void** it = Global<void**>(NFS_AT(bss_00913ED0, __builtin_offsetof(::nfs::copy::Bss_00913ED0, field_04)));
         it != Global<void**>(NFS_AT(bss_00913ED0, __builtin_offsetof(::nfs::copy::Bss_00913ED0, field_04))) + Global<int>(NFS_AT(bss_00913ED0, __builtin_offsetof(::nfs::copy::Bss_00913ED0, field_0C))); ++it) {
        // Heli velocity publication overwrites its incoming argument slot.
        volatile unsigned deltaWord = value;
        static_cast<HeliSoundConn*>(*it)->UpdateState(deltaWord);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ba940, nfs::audio::UpdateSoundConnectionServices);
NFS_DIAGNOSTIC_CODE(0x004ba940, nfs::audio::UpdateSoundConnectionServices);
