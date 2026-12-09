#pragma once

#include "core/original.h"

namespace nfs::world {
struct TSMemoryPool;

// Releases backing spans without freeing the borrowed pool memory. Empty
// descriptors return to the spare ring; adjacent spans are coalesced.
class StreamingMemoryBlocks {
public:
    explicit StreamingMemoryBlocks(TSMemoryPool& owner) : owner_(owner) {}
    unsigned Release(volatile unsigned& actualAddress);
    unsigned FreeBytes() const;
    int LargestFreeSpan();
private:
    TSMemoryPool& owner_;
};

unsigned NFS_THISCALL ReleaseStreamingMemoryBlock(TSMemoryPool* owner, void* address);
unsigned NFS_THISCALL CountStreamingMemoryFreeBytes(TSMemoryPool* owner);
int NFS_THISCALL LargestStreamingMemorySpan(TSMemoryPool* owner);
int ReadLargestStreamingMemorySpan(TSMemoryPool* owner);
}  // namespace nfs::world
