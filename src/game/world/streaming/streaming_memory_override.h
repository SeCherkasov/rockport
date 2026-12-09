#pragma once

#include "core/original.h"

namespace nfs::world {
struct TSMemoryPool;

// The allocator override borrows its pool and the pool's descriptor rings.
// Flag decoding and the returned interior pointer belong to this interface;
// reservation and coalescing remain the pool services' responsibility.
class StreamingMemoryOverride {
public:
    explicit StreamingMemoryOverride(TSMemoryPool* owner) : owner_(owner) {}
    unsigned Allocate(unsigned bytes, const char* name, unsigned flags);
    unsigned Release(unsigned address);
    unsigned AvailableBytes() const;
    void* End(unsigned char fromFront) const;
private:
    TSMemoryPool* owner_;
};

unsigned AllocateStreamingPoolOverride(TSMemoryPool*, unsigned bytes,
    const char* name, unsigned reserved, unsigned flags);
unsigned ReleaseStreamingPoolOverride(TSMemoryPool*, unsigned address);
unsigned ReadStreamingPoolAvailableBytes(TSMemoryPool*);
void* NFS_THISCALL FindStreamingPoolEnd(void* owner, unsigned char fromFront);
}  // namespace nfs::world
