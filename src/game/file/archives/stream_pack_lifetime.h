#pragma once

#include "core/original.h"
#include "game/file/legacy/streampack.h"

namespace nfs::file {
struct StreamPackAcquireArguments;

// Initial pack reads and retirement share the loader ring and its population.
// Allocation rollback and deferred/reentrant retirement are current runtime
// policy; they are intentionally retained separately from the native gates.
class StreamPackLifetime final {
public:
    static StreamPackPrefix* NFS_THISCALL Acquire(void* loader, const char* name,
        StreamRequestDoneFn* done, void* context, unsigned flags)
        __attribute__((naked, noinline));
    // Found/released-reference reply, not a claim that storage was freed.
    static int NFS_THISCALL Release(void* loader, const char* name)
        __attribute__((force_align_arg_pointer));
    static void RetireIfUnreferenced(void* borrowedPack);
    static int AcquireSolid(const char* name, StreamRequestDoneFn* done, void* context, unsigned flags);
    static int AcquireTexture(const char* name, StreamRequestDoneFn* done, void* context, unsigned flags);
    static int ReleaseSolid(const char* name);
    static int ReleaseTexture(const char* name);
private:
    static StreamPackPrefix* AcquireEntry(void* loader,
        StreamPackAcquireArguments* arguments, volatile int* sizeCell)
        __attribute__((noipa));
};
}  // namespace nfs::file
