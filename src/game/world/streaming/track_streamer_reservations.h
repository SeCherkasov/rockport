#pragma once

#include "core/original.h"

namespace nfs::world {
struct TrackStreamer;
struct TrackDiscBundle;

// The output pointer is read from its original cell only on the ordinary exit.
unsigned NFS_THISCALL ReservePendingTrackSections(TrackStreamer*, int* totalBytes);
void NFS_THISCALL ReleaseReservedTrackSections(TrackStreamer*);
void NFS_THISCALL CompleteTrackDiscBundle(TrackStreamer*, TrackDiscBundle*);
} // namespace nfs::world
