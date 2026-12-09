#pragma once

#include "core/original.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/roads/trackstreamersection.h"

namespace nfs::world {
void NFS_THISCALL ActivateTrackSection(TrackStreamer*, TrackStreamerSectionPrefix*);
unsigned NFS_THISCALL ReleaseTrackSection(TrackStreamer*, TrackStreamerSectionPrefix*);
void NFS_THISCALL TrackSectionLoaded(TrackStreamer*, TrackStreamerSectionPrefix*);
unsigned NFS_THISCALL ReleaseOldestTrackSection(TrackStreamer*);
unsigned NFS_THISCALL UnactivateTrackSection(TrackStreamer*, TrackStreamerSectionPrefix*);
} // namespace nfs::world
