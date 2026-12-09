#pragma once

#include "core/original.h"

namespace nfs::world {
struct TrackStreamer;

// The name is part of the original packet but is not inspected by this allocator.
struct __attribute__((may_alias)) TrackUserMemoryRequest {
    unsigned bytes;
    const char* name;
    unsigned tag;
};
static_assert(sizeof(TrackUserMemoryRequest) == 12);

class TrackStreamerUserMemory {
public:
    explicit TrackStreamerUserMemory(TrackStreamer& owner) : owner_(owner) {}
    static void* Allocate(volatile TrackUserMemoryRequest& incoming);
    // The returned sentinel preserves the native EAX reply; callers discard it.
    void* Release(void* block);

private:
    static void* VisitAllocationRing(TrackStreamer& owner);
    TrackStreamer& owner_;
};

void* NFS_THISCALL AllocateTrackUserMemory(void* owner, unsigned bytes,
                                          const char* name, unsigned tag);
void* NFS_THISCALL ReleaseTrackUserMemory(void* owner, void* block);
}  // namespace nfs::world
