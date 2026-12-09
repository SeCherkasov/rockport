#pragma once

#include <cstddef>

namespace nfs::audio {

// SOUND and replay may publish full words here; the audio engine also reads
// selected gates as booleans. Retain the words and their retail defaults.
struct AudioFeatureGates {
    unsigned masterMask;
    unsigned streamedAudioMask;
    unsigned speechEnabled;
    unsigned speechModuleEnabled;
};

static_assert(offsetof(AudioFeatureGates, masterMask) == 0);
static_assert(offsetof(AudioFeatureGates, streamedAudioMask) == 4);
static_assert(offsetof(AudioFeatureGates, speechEnabled) == 8);
static_assert(offsetof(AudioFeatureGates, speechModuleEnabled) == 12);
static_assert(sizeof(AudioFeatureGates) == 16);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern AudioFeatureGates audioFeatureGates __asm__("audioFeatureGates");
#endif

inline AudioFeatureGates& AudioGates() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return audioFeatureGates;
#else
    return *reinterpret_cast<AudioFeatureGates*>(0x008f86f8u);
#endif
}

}  // namespace nfs::audio
