#pragma once

#include "core/original.h"

namespace nfs::stl {

// Releases the backing allocation of a vector whose elements are eight bytes.
// Raw callers receive EAX: the incoming value when empty, otherwise the
// small-block size class or the heap release reply.
unsigned NFS_THISCALL ReleaseFastEightByteVectorStorageWithReply(void* self)
    __attribute__((naked, noipa));
inline void NFS_THISCALL ReleaseFastEightByteVectorStorage(void* self) {
    ReleaseFastEightByteVectorStorageWithReply(self);
}

// Destroys the counted handles before recycling the four-byte elements.
void NFS_THISCALL ReleaseFastCountedHandleVectorStorage(void* self);

}  // namespace nfs::stl
