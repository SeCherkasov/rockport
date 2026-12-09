#pragma once

#include "core/original.h"

namespace nfs::world {
struct TrackStreamer;

struct __attribute__((may_alias)) TrackPoolMove {
    unsigned source;
    unsigned destination;
    unsigned byteCount;
    unsigned applied;
};
static_assert(sizeof(TrackPoolMove) == 16);

// Each member is borrowed from the original six-word native packet.
struct __attribute__((may_alias)) TrackPoolRelocationArguments {
    TrackPoolMove* moves;
    int limit;
    int mode;
    int target;
    int* movedBytes;
    int budget;
};
static_assert(sizeof(TrackPoolRelocationArguments) == 24);

int NFS_THISCALL PlanTrackPoolRelocation(TrackStreamer*, TrackPoolMove*, int limit,
    int mode, int target, int* movedBytes, int budget);
} // namespace nfs::world
