#pragma once
#include "core/original.h"

namespace nfs::video {
// The codec borrows one chunk until its return callback completes. A stream
// can hold the next chunk in word one, ahead of its cookie/reader/returner.
class VideoChunkChannel final {
public:
    static unsigned NFS_REGPARM3 ReadMadTag(void* chunk);
    static void* NFS_THISCALL Next(void* stream);
    static unsigned NFS_THISCALL GiveBack(void* stream, void* chunk);
    static void* NFS_THISCALL FetchVp6(void* codec, void** output);
    static void* NFS_THISCALL FetchMad(void* codec, void** output);
    static unsigned NFS_THISCALL ReturnVp6(void* codec, void* chunk);
    static unsigned NFS_THISCALL ReturnMad(void* codec, void* chunk);
private:
    static unsigned long long TakeHeld(unsigned stream);
    static unsigned long long PublishFetched(volatile unsigned* frame,
        unsigned codec, unsigned chunk, unsigned counterOffset);
};
} // namespace nfs::video
