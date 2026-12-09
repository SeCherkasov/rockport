#include "game/world/streaming/track_streamer_zone_transition.h"
#include "game/world/streaming/track_streaming_zones.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// UpdateZones, zTrack.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00730CE0, 53 bytes. Unless zone switching is locked (byte +0x2B1) or
// there is no zone table (+0x838), asks TrackStreamer::
// DetermineCurrentZones 0x0072DF20 (thiscall, `ret 0x4`, two halfwords
// written into the local word the original keeps in its push ecx slot)
// and on true switches to them (SwitchZones 0x00730460, thiscall,
// `ret 0x4`). thiscall, bare `ret`.

void NFS_THISCALL UpdateZones_730ce0(void* self) {
    if (At<unsigned char>(self, 0x2b1) != 0 ||
        At<void*>(self, 0x838) == nullptr) {
        return;
    }
    short zones[2];
    static_assert(sizeof(zones) == 4);
    if (DetermineTrackStreamingZones(static_cast<TrackStreamer*>(self), zones)) {
        SwitchTrackStreamingZones(static_cast<TrackStreamer*>(self), zones);
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00730ce0, nfs::world::UpdateZones_730ce0);
NFS_DIAGNOSTIC_CODE(0x00730ce0, nfs::world::UpdateZones_730ce0);
