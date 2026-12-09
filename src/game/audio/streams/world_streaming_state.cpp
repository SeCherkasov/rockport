#include "game/world/original_data/world_object_slots.h"
#include "game/audio/streams/world_streaming_state.h"
#include "game/audio/state/audio_pool_storage.h"
#include "game/world/roads/trackstreamer.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>
namespace nfs::audio {
unsigned char WorldStreamingState::IsActiveFor(const void* pointer) {
    const unsigned address = reinterpret_cast<unsigned>(pointer);
    if (address != 0) {
        const volatile AudioPool* const pool = kPool;
        const unsigned base = reinterpret_cast<unsigned>(pool->block);
        if (address <= base) return 0;
        const unsigned length = pool->size;
        if (address >= base + length) return 0;
    }
    if (*reinterpret_cast<volatile unsigned*>(NFS_AT(carLoaderStorage, offsetof(::nfs::copy::Bss_009B2C00, field_14))) != 0) return 1;
    return static_cast<volatile ::nfs::world::TrackStreamer&>(::nfs::world::TrackStreamer::Current()).field_188 != 0 ? 1 : 0;
}
}
NFS_BIND_CODE(0x004b1dd0, nfs::audio::WorldStreamingState::IsActiveFor);
NFS_DIAGNOSTIC_CODE(0x004b1dd0, nfs::audio::WorldStreamingState::IsActiveFor);
