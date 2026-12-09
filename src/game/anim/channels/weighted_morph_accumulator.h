#pragma once

#include "core/original.h"

namespace nfs::anim {

class WeightedMorphAccumulator {
public:
    // Physical boundary: ECX descriptor, nine stack words, full EAX reply.
    static unsigned NFS_THISCALL Accumulate(
        void* descriptor, int applied, int wanted, const void* saved,
        void* answer, int span, const unsigned short* offsets, float weight,
        int groups, const unsigned short* groupIds);

    // The raw entry supplies the actual S-1C frame and held native registers.
    static unsigned Run(volatile unsigned* frame, unsigned descriptor,
                        int applied, int wanted, int span);

private:
    class Walk;
};

}  // namespace nfs::anim
