#pragma once

#include "core/original.h"

namespace nfs::world {
struct TrackStreamer;
struct TrackZoneTransitionSlot;
struct TrackStreamerBoundaryPrefix;

// Changes the two streaming zones, preserves their motion history and releases
// sections excluded by the newly submitted identifier lists.
class TrackStreamerZoneTransition {
public:
    explicit TrackStreamerZoneTransition(TrackStreamer& owner) : owner_(owner) {}
    void Switch(const short* volatile& actualZones);
    static void SwitchIncoming(TrackStreamer*, const short* volatile* actualZones);

private:
    static bool NeedsBoundaryReset(TrackStreamerBoundaryPrefix* previous,
                                   TrackStreamerBoundaryPrefix* next);
    static void ReplaceSlot(TrackStreamer&, TrackZoneTransitionSlot&, short wanted);
    static void NameSlot(TrackStreamer&, unsigned index, int wanted);
    static void ReleaseInactive(TrackStreamer&);
    static void StartLoading(TrackStreamer&);
    TrackStreamer& owner_;
};

void NFS_THISCALL SwitchTrackStreamingZones(TrackStreamer*, const short* zones);
} // namespace nfs::world
