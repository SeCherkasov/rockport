#include "game/audio/voices/stitch_playback.h"
#include "game/audio/state/audio_feature_gates.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// UnloadStitches, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using PlainFn = void NFS_THISCALL(void* self);

}  // namespace

// 0x004C7CF0, 47 bytes. vtable 0x008F7DD8 slot 44, an unloader: for the
// chunk id 0x8003B500 destroy all stitches of the playback at +0x88 of
// 0x00911FA8 (0x004C7980, thiscall) when 0x008F86F8 is set, and answer 1;
// any other chunk answers 0. cdecl, bare `ret`.
int UnloadStitches_4c7cf0(void* chunk) {
    if (At<unsigned>(chunk, 0x0) != 0x8003b500u) {
        return 0;
    }
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) != 0u) {
        ::nfs::Named<PlainFn>(&::nfs::audio::DestroyAllStitches_4c7980)(
            At<void*>(NFS_OBJ(bss_00911FA8, .field_00), 0x88));
    }
    return 1;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004c7cf0, nfs::audio::UnloadStitches_4c7cf0);
NFS_DIAGNOSTIC_CODE(0x004c7cf0, nfs::audio::UnloadStitches_4c7cf0);
