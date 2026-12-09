#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::anim {
// Proven sampler prefix only: descriptor+C and cached WORD10. No allocation
// size or relationship to the other interfaces in the aggregate is inferred.
struct KeyedPoseClipSampler {
    unsigned char unknown00[12];
    void* volatile descriptor;
    volatile unsigned short cachedKey;
    static unsigned NFS_THISCALL Sample(KeyedPoseClipSampler*, float time,
                                        const void* sets, float* output);
    static unsigned Run(KeyedPoseClipSampler*, unsigned descriptor,
                        int wantedFrame, volatile unsigned* originalArguments);
};
static_assert(offsetof(KeyedPoseClipSampler, descriptor) == 12);
static_assert(offsetof(KeyedPoseClipSampler, cachedKey) == 16);
} // namespace nfs::anim
