#pragma once

#include "core/original.h"

namespace nfs::anim {

// Accumulation policy over the existing descriptor; this is not a file layout.
class QuantisedChannelAccumulator {
public:
    // Physical compatibility entry: nine words, ECX self, full EAX reply.
    static unsigned NFS_THISCALL Accumulate(
        void* descriptor, unsigned first, int total, int from, int upto,
        const void* seed, void* output, int width,
        const unsigned short* offsets, float weight);

    // frame points at native S-1C after the conditional fourth save.
    static unsigned Run(volatile unsigned* frame, unsigned table,
                        int from, int upto, unsigned channels);

private:
    class Walk;
};

}  // namespace nfs::anim
