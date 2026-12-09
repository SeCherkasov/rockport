#pragma once
#include "core/original.h"

#include <cstddef>

namespace nfs::audio {

struct SoundChannelMaskState {
    unsigned requested;
    unsigned previousRequested;
    unsigned collected;
    unsigned previousCollected;
};
static_assert(sizeof(SoundChannelMaskState) == 0x10);
static_assert(offsetof(SoundChannelMaskState, previousRequested) == 0x04);
static_assert(offsetof(SoundChannelMaskState, collected) == 0x08);
static_assert(offsetof(SoundChannelMaskState, previousCollected) == 0x0c);

class SoundChannelFlags {
public:
    static unsigned Apply(unsigned char enable, int bit, const void* ignoredLabel);
    static unsigned ApplyArguments(const volatile unsigned* words, unsigned eaxSeed);

    static SoundChannelMaskState& Masks() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return masks_;
#else
        return *reinterpret_cast<SoundChannelMaskState*>(0x00911FE8u);
#endif
    }

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
private:
    static SoundChannelMaskState masks_;
#endif
};
}
