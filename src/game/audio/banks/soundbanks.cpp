#include "core/field.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/effects/audio_system.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// CloseSound, UnloadFrontEnd, UnloadInGame, zEAXSound.obj.

namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x004D0A40, 21 bytes. With the sound flag 0x008F86F8 set, shuts down
// the manager held at 0x00911FA8 (0x004D09A0, tail jump); eax is zero
// without it. Cdecl, `ret`.
int CloseSound_4d0a40() {
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        return 0;
    }
    return AudioSystem::Current()->ShutdownFrame();
}

}  // namespace nfs::audio

namespace nfs::audio {

// 0x004D19F0, 21 bytes. With the sound flag equal to one, unloads the
// front-end banks of the manager (0x004D1460, tail jump). Cdecl, `ret`.
void UnloadFrontEnd_4d19f0() {
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 1) {
        AudioSystem::Current()->UnloadFrontEndBanks();
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004D1A40, 21 bytes. Same for the in-game banks (0x004D17E0). Cdecl,
// `ret`.
void UnloadInGame_4d1a40() {
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 1) {
        AudioSystem::Current()->UnloadInGameBanks();
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004d0a40, nfs::audio::CloseSound_4d0a40);
NFS_DIAGNOSTIC_CODE(0x004d0a40, nfs::audio::CloseSound_4d0a40);
NFS_BIND_CODE(0x004d19f0, nfs::audio::UnloadFrontEnd_4d19f0);
NFS_DIAGNOSTIC_CODE(0x004d19f0, nfs::audio::UnloadFrontEnd_4d19f0);
NFS_BIND_CODE(0x004d1a40, nfs::audio::UnloadInGame_4d1a40);
NFS_DIAGNOSTIC_CODE(0x004d1a40, nfs::audio::UnloadInGame_4d1a40);
