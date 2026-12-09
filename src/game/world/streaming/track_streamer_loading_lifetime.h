#pragma once

#include "core/original.h"

namespace nfs::world {
struct TrackStreamer;

// Completion notification and release of the streamer's loaded section set.
// Allocation, section teardown and callback dispatch remain with their owners.
class TrackStreamerLoadingLifetime {
public:
    explicit TrackStreamerLoadingLifetime(TrackStreamer& owner) : owner_(owner) {}
    void Complete();
    void Shutdown();
    void UnloadOne(volatile unsigned& actualIdentifier);
    static void UnloadIncoming(TrackStreamer*, volatile unsigned* actualIdentifier);

private:
    static void WaitForReads(TrackStreamer&);
    static void ReleaseLoadedSections(TrackStreamer&);
    static void QueueCompletion(TrackStreamer&);
    TrackStreamer& owner_;
};

void NFS_THISCALL CompleteTrackStreaming(TrackStreamer*);
void NFS_THISCALL ShutdownTrackStreaming(TrackStreamer*);
void NFS_THISCALL UnloadTrackStreamingSection(TrackStreamer*, unsigned identifier);
} // namespace nfs::world
