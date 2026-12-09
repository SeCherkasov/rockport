#pragma once

#include "core/original.h"

namespace nfs::video {
// Owns the available/active MAD frame lists and their reference transitions.
class MadFramePool final {
public:
    static void* NFS_THISCALL TakeReference(void* codec);
    static void* NFS_THISCALL TakeBidirectional(void* codec);
    static unsigned NFS_THISCALL AddAvailable(void* codec, unsigned width,
                                             unsigned height);
    static void* NFS_THISCALL Release(void* codec, void* frame);

private:
    static void* Take(void* codec, unsigned kind, const char* emptyMessage);
    static unsigned AddBorrowed(unsigned codec, volatile unsigned* nativeFrame);
};
}  // namespace nfs::video
