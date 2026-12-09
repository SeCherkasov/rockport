#pragma once

#include "core/original.h"

namespace nfs::world {
struct TrackStreamer;

// Readiness and refresh share the live streaming state, not a cached snapshot.
class TrackStreamingReadiness {
public:
    explicit TrackStreamingReadiness(TrackStreamer& owner) : owner_(owner) {}
    bool IsBusy();
    bool NeedsLoadingBar();
    void Refresh();
    static void RefreshGlobal();
private:
    bool HasCompleted() const;
    void SwitchToCurrentZones();
    TrackStreamer& owner_;
};

// Existing no-stack-word thiscall/cdecl boundaries. Only AL is a bool reply.
bool NFS_THISCALL TrackLoadingInProgress(void* owner);
bool NFS_THISCALL TrackNeedsLoadingBar(void* owner);
void NFS_THISCALL RefreshTrackLoading(void* owner);
void RefreshWorldTrackLoading();
} // namespace nfs::world
