#pragma once

#include "core/original_data/copy.h"

namespace nfs::audio {
struct MusicRequestSlot {
    uint32_t requestWord;
    uint32_t pendingMask;
    uint32_t activeCount;
    uint32_t previousIndex;
    uint32_t selectedIndex;
    uint32_t randomized;
};
struct MusicRequestStorage {
    char testMarkerName[64];
    MusicRequestSlot slots[2];
};
static_assert(sizeof(MusicRequestSlot) == 0x18);
static_assert(offsetof(MusicRequestStorage, slots) == 0x40);
static_assert(sizeof(MusicRequestStorage) == 0x70);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern MusicRequestStorage gMusicRequests;
#endif

inline MusicRequestStorage& MusicRequests() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return gMusicRequests;
#else
    return *reinterpret_cast<MusicRequestStorage*>(0x008f2040u);
#endif
}

inline std::uintptr_t MusicRequestAddress(unsigned selector) {
    // Native requests can touch the marker buffer before checking -1.
    return reinterpret_cast<std::uintptr_t>(&MusicRequests()) +
           offsetof(MusicRequestStorage, slots) +
           selector * sizeof(MusicRequestSlot);
}

inline volatile uint32_t& MusicRequestWord(unsigned selector, std::size_t offset) {
    using Word = uint32_t __attribute__((may_alias));
    return *reinterpret_cast<volatile Word*>(MusicRequestAddress(selector) + offset);
}
}  // namespace nfs::audio
