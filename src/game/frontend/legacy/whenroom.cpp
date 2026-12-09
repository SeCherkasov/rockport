#include "game/world/streaming/track_streaming_completion.h"
#include "game/world/streaming/track_streamer_readiness.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/roads/trackstreamer.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::frontend {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
using Callback731040Fn = void(void* param);

}  // namespace

// 0x00731040, 109 bytes. Runs a callback once there is room. With +0x188
// clear the loading test (0x007303D0) is called once for nothing; then, if
// the streamer is idle, room is made for `size` with force (0x00730BF0)
// and the callback runs with its parameter at once; if busy, size,
// callback and parameter are parked at +0x868 / +0x860 / +0x864 with the
// continuation 0x00731000 and the streamer at +0x858 / +0x85C.
// thiscall, `ret 0xc`.
void NFS_THISCALL WhenRoom_731040(void* self, int size,
                                  Callback731040Fn* callback, void* param) {
    auto* const obj = static_cast<::nfs::world::TrackStreamer*>(self);
    if (At<int>(self, 0x188u) == 0) {
        ::nfs::world::TrackLoadingInProgress(self);
    }
    if (!::nfs::world::TrackLoadingInProgress(self)) {
        ::nfs::world::MakeTrackStreamingSpace(obj, size, 1u);
        callback(param);
        return;
    }
    At<int>(self, 0x868u) = size;
    At<Callback731040Fn*>(self, 0x860u) = callback;
    At<void*>(self, 0x864u) = param;
    obj->field_858 = CodeAddress(0x00731000u);
    At<void*>(self, 0x85cu) = self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00731040, nfs::frontend::WhenRoom_731040);
NFS_DIAGNOSTIC_CODE(0x00731040, nfs::frontend::WhenRoom_731040);
