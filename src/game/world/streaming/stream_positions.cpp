#include "game/world/roads/trackstreamer.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::world {
namespace {
struct __attribute__((may_alias)) StreamingRequest {
    unsigned volatile positionWords[3];
    unsigned volatile unknown0c[4];
    unsigned char volatile active;
    unsigned char volatile unknown1d;
    unsigned char unknown1e[2];
    unsigned short volatile unknown20;
    unsigned char unknown22[2];
    unsigned volatile region;
};
static_assert(sizeof(StreamingRequest) == 0x28);
static_assert(offsetof(StreamingRequest, active) == 0x1c);
static_assert(offsetof(StreamingRequest, unknown1d) == 0x1d);
static_assert(offsetof(StreamingRequest, unknown20) == 0x20);
static_assert(offsetof(StreamingRequest, region) == 0x24);
using Word = unsigned __attribute__((may_alias));
}  // namespace

void TrackStreamer::SetStreamingPosition(unsigned index, const unsigned* position) {
    const unsigned address = reinterpret_cast<unsigned>(this) + index * 0x64u + 0xc0u;
    auto& request = *reinterpret_cast<StreamingRequest*>(address);
    const auto* const source = reinterpret_cast<const volatile Word*>(position);
    // The source can overlap a request. Keep each load paired with its store.
    request.positionWords[0] = source[0];
    request.positionWords[1] = source[1];
    request.positionWords[2] = source[2];
    request.unknown0c[0] = 0u;
    request.unknown0c[1] = 0u;
    request.unknown0c[2] = 0u;
    request.unknown0c[3] = 0u;
    request.active = 1u;
    request.unknown1d = 0u;
    request.region = 0xffffffffu;
    request.unknown20 = 0u;
    static_cast<volatile TrackStreamer*>(this)->field_2b0 = 1u;
}
void TrackStreamer::ClearStreamingPositions() {
    auto& streamer = *static_cast<volatile TrackStreamer*>(this);
    streamer.field_dc = 0u;
    streamer.field_dd = 0u;
    streamer.field_140 = 0u;
    streamer.field_141 = 0u;
}

// Physical entries remain callable by the existing table and symbol users.
void NFS_THISCALL TrackStreamer_SetStreamingPosition(void* storage, unsigned index,
                                                    const unsigned* position) {
    static_cast<TrackStreamer*>(storage)->SetStreamingPosition(index, position);
}
void NFS_THISCALL TrackStreamer_ClearStreamingPositions(void* storage) {
    static_cast<TrackStreamer*>(storage)->ClearStreamingPositions();
}
}  // namespace nfs::world
NFS_BIND_CODE(0x00723820, nfs::world::TrackStreamer_SetStreamingPosition);
NFS_DIAGNOSTIC_CODE(0x00723820, nfs::world::TrackStreamer_SetStreamingPosition);
NFS_BIND_CODE(0x00723920, nfs::world::TrackStreamer_ClearStreamingPositions);
NFS_DIAGNOSTIC_CODE(0x00723920, nfs::world::TrackStreamer_ClearStreamingPositions);
