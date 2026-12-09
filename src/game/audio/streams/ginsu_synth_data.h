#pragma once
#include "core/original.h"

namespace nfs::audio {
// The sampling view needs only witnessed offsets; no total object size is claimed.
struct GinsuSynthData {
    static long double NFS_THISCALL CyclePeriod(GinsuSynthData* self, float position);
    static long double NFS_THISCALL FindCyclePosition(GinsuSynthData* self, int sample);
    static char NFS_THISCALL ReadPcmSamples(
        GinsuSynthData* self, int start, int count, short* output);
};
}  // namespace nfs::audio
