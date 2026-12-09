#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::world {
struct TrackStreamer;

// History attached to one of the streamer's two 0x64-byte motion slots.
struct __attribute__((may_alias)) TrackZoneHistory {
    unsigned char motion[0x1c];
    unsigned char active;
    unsigned char unk_1d;
    unsigned short wanted;
    unsigned short predicted;
    unsigned short unk_22;
    unsigned stablePolls;
    unsigned char unk_28[0x3c];
};
static_assert(offsetof(TrackZoneHistory, wanted) == 0x1e);
static_assert(offsetof(TrackZoneHistory, predicted) == 0x20);
static_assert(offsetof(TrackZoneHistory, stablePolls) == 0x24);
static_assert(sizeof(TrackZoneHistory) == 0x64);

class TrackStreamingZones {
public:
    explicit TrackStreamingZones(TrackStreamer& owner) : owner_(owner) {}
    unsigned char Determine(short* output);
private:
    unsigned short Refresh(TrackZoneHistory& history);
    TrackStreamer& owner_;
};

unsigned char NFS_THISCALL DetermineTrackStreamingZones(TrackStreamer*, short* output);
} // namespace nfs::world
