#pragma once

#include "core/original.h"

namespace nfs::world {
struct TrackStreamer;

// Native InitRegion reuses the original flag word as its section index.
struct __attribute__((may_alias)) TrackRegionArguments {
    const char* name;
    unsigned flagAndIndex;
};
static_assert(sizeof(TrackRegionArguments) == 8);

void NFS_THISCALL InitializeTrackRegion(TrackStreamer*, const char*, unsigned);
void NFS_THISCALL ClearTrackCurrentZones(TrackStreamer*);
void NFS_THISCALL FlushTrackHibernatingSections(TrackStreamer*);
void NFS_THISCALL SetTrackLoadingPhase(TrackStreamer*, unsigned);
void NFS_THISCALL RestoreTrackJettisonedSections(TrackStreamer*);
} // namespace nfs::world
