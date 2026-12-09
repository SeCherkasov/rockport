#pragma once

#include "core/original.h"

namespace nfs::world {
struct TrackStreamer;

// Control and accounting for the streamer's live section pointer bank.
class TrackStreamerLiveRegions {
public:
    explicit TrackStreamerLiveRegions(TrackStreamer& owner) : owner_(owner) {}
    void DeactivateAll();
    unsigned HasSettled() const;
    void RecalculateWeight();

private:
    TrackStreamer& owner_;
};

void NFS_THISCALL DeactivateTrackRegions(void* owner);
unsigned NFS_THISCALL TrackRegionsSettled(void* owner);
void NFS_THISCALL RecalculateTrackRegionWeight(void* owner);
} // namespace nfs::world
