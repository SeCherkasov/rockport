#pragma once

#include <cstddef>

namespace nfs::audio {

inline constexpr unsigned kSoundChannelLimitCount = 15;
inline constexpr unsigned kRedistributionRequestChannel = 13;

struct SoundChannelLimitStorage {
    unsigned words[kSoundChannelLimitCount];
    // Keep the remainder of the copied object starting at 00911F18.
    unsigned char unk_3c[0x34];
};
static_assert(sizeof(unsigned) == 4);
static_assert(offsetof(SoundChannelLimitStorage, words) == 0);
static_assert(offsetof(SoundChannelLimitStorage, unk_3c) == 0x3c);
static_assert(sizeof(SoundChannelLimitStorage) == 0x70);
static_assert(kRedistributionRequestChannel * sizeof(unsigned) == 0x34);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SoundChannelLimitStorage soundChannelLimitStorage __asm__("soundChannelLimitStorage");
#endif

inline unsigned* SoundChannelLimitWords() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return soundChannelLimitStorage.words;
#else
    return reinterpret_cast<unsigned*>(0x00911ee4u);
#endif
}

}  // namespace nfs::audio
