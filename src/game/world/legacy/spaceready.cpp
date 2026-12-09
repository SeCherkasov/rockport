#include "game/world/streaming/track_streaming_completion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// SpaceReady, zTrack.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00731000, 60 bytes. Pool-space callback installed by 0x00731040 at
// +0x858 with the streamer as its argument: the streamer makes room for
// the size at +0x868 (0x00730BF0, thiscall, `ret 0x8`, flag 1), then the
// user callback at +0x860 and its argument at +0x864 are taken, the three
// fields cleared, and the callback tail-jumped with that argument in
// place of its own (cdecl). Cdecl, bare `ret`.
using Space731000DoneFn = void(void* argument);

void SpaceReady_731000(void* streamer) {
    MakeTrackStreamingSpace(static_cast<TrackStreamer*>(streamer),
        At<int>(streamer, 0x868), 1u);
    Space731000DoneFn* const done = At<Space731000DoneFn*>(streamer, 0x860);
    void* const argument = At<void*>(streamer, 0x864);
    At<void*>(streamer, 0x860) = nullptr;
    At<void*>(streamer, 0x864) = nullptr;
    At<int>(streamer, 0x868) = 0;
    done(argument);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00731000, nfs::world::SpaceReady_731000);
NFS_DIAGNOSTIC_CODE(0x00731000, nfs::world::SpaceReady_731000);
