#pragma once

#include <cstddef>

namespace nfs::audio {

// The indexed retail banks have 21 builders and 21 sizes. The final seven
// sizes share the beginning of MixerWorkingSet and are read there.
struct VoiceChainDispatch {
    unsigned builders[21];
    unsigned sizePrefix[3];
    unsigned sizes[14];
};
static_assert(offsetof(VoiceChainDispatch, sizePrefix) == 0x54);
static_assert(offsetof(VoiceChainDispatch, sizes) == 0x60);
static_assert(sizeof(VoiceChainDispatch) == 0x98);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern VoiceChainDispatch voiceChainDispatch;
#endif

[[gnu::always_inline]] inline VoiceChainDispatch& VoiceChainDispatchState() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return voiceChainDispatch;
#else
    return *reinterpret_cast<VoiceChainDispatch*>(0x009C2328u);
#endif
}

inline volatile unsigned& VoiceChainBuilderSlot(unsigned entry) {
    return VoiceChainDispatchState().builders[entry];
}

inline volatile unsigned& VoiceChainSizeSlot(unsigned entry) {
    return VoiceChainDispatchState().sizes[entry];
}

}  // namespace nfs::audio
