#pragma once

#include "core/original.h"

namespace nfs::anim {

class QuantisedRangeAccumulator {
public:
    // ECX descriptor, six stack words, full physical EAX reply (RET 18h).
    static unsigned NFS_THISCALL Accumulate(
        const void* descriptor, unsigned first, int width, int applied,
        int wanted, const void* seed, void* output);
    // F is the actual S-18 frame after the unequal-path saves.
    static unsigned Run(volatile unsigned* frame, unsigned descriptor,
                        int applied, int wanted, int width, unsigned table);
private:
    class Walk;
};

class MorphTargetAccumulator {
public:
    // ECX descriptor, seven stack words, full physical EAX reply (RET 1Ch).
    static unsigned NFS_THISCALL Accumulate(
        const void* descriptor, int span, int applied, int wanted,
        const void* seed, void* output, int groups, const void* groupIds);
    // F is the actual S-1C frame; descriptor/span/applied/wanted are held.
    static unsigned Run(volatile unsigned* frame, unsigned descriptor,
                        int applied, int wanted, int span);
private:
    class Walk;
};

}  // namespace nfs::anim
