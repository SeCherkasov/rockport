#pragma once

#include "core/original.h"

namespace nfs::world {
struct TrackStreamer;
struct TSMemoryPool;

// Original byte-count cell becomes the allocation scratch during construction.
TSMemoryPool* NFS_THISCALL InitializeTrackStreamerMemory(TrackStreamer*, unsigned);
void NFS_THISCALL ReleaseTrackStreamerMemory(TrackStreamer*);
} // namespace nfs::world
