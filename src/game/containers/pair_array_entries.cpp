#include "game/containers/pair_array.h"
#include "core/hook.h"
#include "game/audio/state/engine_sound_registries.h"

namespace nfs::array::pairs {

// Retail 4EBD10 is the cdecl entry for the engine-sound pair registry.
void AddEngineSoundPair(unsigned key, unsigned sound) {
    ::nfs::audio::EngineSoundPairRegistry().AddUnique(key, sound);
}

}  // namespace nfs::array::pairs

NFS_BIND_CODE(0x004ebd10, nfs::array::pairs::AddEngineSoundPair);
NFS_DIAGNOSTIC_CODE(0x004ebd10, nfs::array::pairs::AddEngineSoundPair);
