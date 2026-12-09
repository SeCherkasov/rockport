#pragma once

#include <cstddef>
#include "game/world/streaming/track_streaming_math.h"
#include "core/original.h"

namespace nfs::world {
struct TrackStreamer;
struct TrackStreamerSectionPrefix;

// The original source pointers are read successively after the preceding
// publications, and the low flag byte is captured before the last word store.
struct __attribute__((may_alias)) TrackMotionArguments {
    unsigned index;
    const void* position;
    const void* velocity;
    const void* alternateAxis;
    unsigned flag;
};
static_assert(sizeof(TrackMotionArguments) == 20);

class TrackStreamingPrediction {
public:
    explicit TrackStreamingPrediction(TrackStreamer& streamer) : streamer_(streamer) {}
    void Publish(volatile TrackMotionArguments& incoming);
    short Zone(TrackStreamingMotion& motion);
    static int Priority(TrackStreamerSectionPrefix& section,
                        TrackStreamingMotion* motion, unsigned char alternate);
private:
    TrackStreamer& streamer_;
};

void NFS_THISCALL PublishTrackStreamingMotion(TrackStreamer*, unsigned,
                                            const void*, const void*, const void*, unsigned);
int NFS_STDCALL ScoreTrackStreamingMotion(TrackStreamerSectionPrefix*,
                                         TrackStreamingMotion*, unsigned);
short NFS_THISCALL PredictTrackStreamingZone(TrackStreamer*, TrackStreamingMotion*);
} // namespace nfs::world
