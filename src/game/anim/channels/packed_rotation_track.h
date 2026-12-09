#pragma once

#include "core/original.h"

namespace nfs::anim {

class PackedRotationTrack {
public:
    // ECX channel, six stack words, RET18h. EAX retains output high24/AL1.
    // The first stack word is carried by the caller but never read here.
    static unsigned NFS_THISCALL Sample(
        void* channel, float unusedTime, void* output, const unsigned* mask,
        unsigned interpolate, int frame, float blend);

    // Actual F=S-38 after SUB28h and four native saved-register homes.
    static unsigned Run(volatile unsigned* frame, unsigned channel,
                        unsigned heldMask);
private:
    class Walk;
};

}  // namespace nfs::anim
