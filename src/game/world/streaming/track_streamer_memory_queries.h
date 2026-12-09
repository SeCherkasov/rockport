#pragma once

#include "core/original.h"

namespace nfs::world {
struct TrackStreamer;

class TrackStreamerMemoryQueries {
public:
    explicit TrackStreamerMemoryQueries(TrackStreamer& owner) : owner_(owner) {}
    unsigned ContainsAddress(unsigned address) const;
    unsigned CountUnclaimedBytes(void** volatile& actualCandidate);
    unsigned AvailableBytes();

private:
    TrackStreamer& owner_;
};

unsigned NFS_THISCALL TrackUserMemoryContains(void* owner, unsigned address);
unsigned NFS_THISCALL CountTrackUserMemory(void* owner, void** candidate);
unsigned NFS_THISCALL TrackUserMemoryAvailable(void* owner);
}  // namespace nfs::world
