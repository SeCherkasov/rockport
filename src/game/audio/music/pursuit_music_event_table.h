#pragma once

#include <cstdint>

namespace nfs::audio {

struct PursuitMusicEvent {
    uint32_t pathKey;
    uint32_t eventIndex;
};

struct PursuitMusicEventTable {
    static constexpr unsigned kBankCount = 4;
    static constexpr unsigned kEventsPerBank = 21;
    static constexpr unsigned kInteractiveEvent = 18;

    using Bank = PursuitMusicEvent[kEventsPerBank];
    Bank banks[kBankCount];
};
static_assert(sizeof(PursuitMusicEvent) == 8);
static_assert(sizeof(PursuitMusicEventTable::Bank) == 0xa8);
static_assert(sizeof(PursuitMusicEventTable) == 0x2a0);
static_assert(PursuitMusicEventTable::kInteractiveEvent * sizeof(PursuitMusicEvent) == 0x90);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
alignas(16) extern PursuitMusicEventTable pursuitMusicEvents;
#endif

inline const PursuitMusicEventTable& PursuitMusicEvents() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return pursuitMusicEvents;
#else
    return *reinterpret_cast<const PursuitMusicEventTable*>(0x008ee7e8u);
#endif
}

}  // namespace nfs::audio
