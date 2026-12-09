#pragma once

#include <cstddef>

namespace nfs::race {
namespace detail {

struct RacePublication {
    void* status;
    void* database;
    unsigned char unk_08;
    unsigned char hashPursuitFieldNames;
    unsigned char showAllGameplayIcons;
    unsigned char unk_0b;
};
static_assert(sizeof(RacePublication) == 0xc);
static_assert(offsetof(RacePublication, database) == 4);
static_assert(offsetof(RacePublication, hashPursuitFieldNames) == 9);
static_assert(offsetof(RacePublication, showAllGameplayIcons) == 10);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern RacePublication publishedRace __asm__("nfs_race_publication");
#endif
}  // namespace detail

struct PublishedRaceStatus {
    static constexpr auto Immediate() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return &detail::publishedRace.status;
#else
        return 0x0091e000u;
#endif
    }
    static unsigned Address() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return reinterpret_cast<unsigned>(Immediate());
#else
        return Immediate();
#endif
    }
};

struct PublishedRaceDatabase {
    static constexpr auto Immediate() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return &detail::publishedRace.database;
#else
        return 0x0091e004u;
#endif
    }
    static unsigned Address() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return reinterpret_cast<unsigned>(Immediate());
#else
        return Immediate();
#endif
    }
};

inline unsigned PursuitFieldHashFlagAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<unsigned>(&detail::publishedRace.hashPursuitFieldNames);
#else
    return 0x0091e009u;
#endif
}
inline unsigned AllGameplayIconsAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<unsigned>(&detail::publishedRace.showAllGameplayIcons);
#else
    return 0x0091e00au;
#endif
}

void ReleasePublishedRaceStatus();
}  // namespace nfs::race
