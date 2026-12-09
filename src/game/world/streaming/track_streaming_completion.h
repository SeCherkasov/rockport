#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::world {
struct TrackStreamer;
struct TrackStreamerSectionPrefix;
struct __attribute__((may_alias)) TrackSpaceArguments {
    int bytes;
    unsigned force;
};
static_assert(sizeof(TrackSpaceArguments) == 8);

class TrackStreamingCompletion {
public:
    explicit TrackStreamingCompletion(TrackStreamer& owner) : owner_(owner) {}
    bool MakeSpace(volatile TrackSpaceArguments& incoming);
    void Finish();
private:
    TrackStreamerSectionPrefix* OldestLoaded() const;
    bool ReleaseOne(volatile TrackSpaceArguments& incoming);
    TrackStreamer& owner_;
};
bool NFS_THISCALL MakeTrackStreamingSpace(TrackStreamer*, int bytes, unsigned force);
void NFS_THISCALL FinishTrackStreamingLoad(TrackStreamer*);
} // namespace nfs::world
