#pragma once

#include <cstddef>

namespace nfs::ai::cop {

// The stock request kinds select a starting slot inside one goal-name table.
enum class SupportGoalRow : unsigned {
    SinglePursuit = 0,
    PairedPursuit = 1,
    HeadOnRam = 3,
    StaticRoadblock = 5,
    LeaderKind5 = 9,
    LeaderKind6 = 10,
    LeaderFormation = 11,
};

struct PursuitSupportSettings {
    float baseSpawnDistance;
    float maximumSpawnReach;
    const char* goalNames[14];

    const char* const* Goals(SupportGoalRow row) const {
        return goalNames + static_cast<unsigned>(row);
    }
};
static_assert(offsetof(PursuitSupportSettings, maximumSpawnReach) == 4);
static_assert(offsetof(PursuitSupportSettings, goalNames) == 8);
static_assert(sizeof(PursuitSupportSettings) == 0x40);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern PursuitSupportSettings pursuitSupportSettings;
}
#endif

inline const PursuitSupportSettings& SupportSettings() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::pursuitSupportSettings;
#else
    return *reinterpret_cast<const PursuitSupportSettings*>(0x008eb1a8u);
#endif
}

}  // namespace nfs::ai::cop
