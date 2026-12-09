#pragma once

#include "core/original.h"
#include "game/world/roads/trackstreamer.h"

namespace nfs::world {
unsigned char NFS_THISCALL SettleTrackMemoryBudget(TrackStreamer*);
unsigned NFS_THISCALL JettisonTrackSection(TrackStreamer*, TrackStreamerSectionPrefix*);
bool NFS_THISCALL JettisonLeastImportantTrackSection(TrackStreamer*);
} // namespace nfs::world
