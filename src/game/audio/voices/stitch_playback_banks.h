#pragma once

#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include <cstddef>
#include <cstdint>

namespace nfs::audio::playbackdetail {

struct PlaybackBank {
    volatile unsigned vtable;
    void* volatile entries;
    volatile unsigned bytes;
    volatile int count;
    unsigned char unk_10[0x158];
};
inline constexpr unsigned kPlaybackBankCount = 3;
using PlaybackBanks = PlaybackBank[kPlaybackBankCount];
static_assert(sizeof(PlaybackBank) == 0x168);
static_assert(offsetof(PlaybackBank, entries) == 4);
static_assert(offsetof(PlaybackBank, bytes) == 8);
static_assert(offsetof(PlaybackBank, count) == 12);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern PlaybackBanks stitchPlaybackBanks __asm__("stitchPlaybackBanks");
#endif

inline PlaybackBank* Bank(unsigned row) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    const auto base = reinterpret_cast<std::uintptr_t>(stitchPlaybackBanks);
#else
    const auto base = NFS_AT_INT(bss_009123E0);
#endif
    // The original indexes this storage with 32-bit address arithmetic.
    return reinterpret_cast<PlaybackBank*>(base + row * sizeof(PlaybackBank));
}

}  // namespace nfs::audio::playbackdetail
