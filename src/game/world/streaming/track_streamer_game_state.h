#pragma once

#include "core/original.h"

namespace nfs::world {
struct TrackStreamer;

// Per-frame zone switching and accounting for the streamer's live sections.
class TrackStreamerGameState {
public:
    explicit TrackStreamerGameState(TrackStreamer& owner) : owner_(owner) {}
    void Service();

private:
    static void RefreshZones(TrackStreamer& owner);
    static void RecountUnvisitedBytes(TrackStreamer& owner);
    TrackStreamer& owner_;
};

void NFS_THISCALL ServiceTrackStreamingGameState(TrackStreamer* owner);
} // namespace nfs::world
