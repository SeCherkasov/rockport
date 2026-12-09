#pragma once

#include <cstddef>

namespace nfs::net {

// Local and received HURRY commands share the two pending bytes. The online
// room clears the displayed notice after publishing it.
struct RaceCountdownNotices {
    unsigned char hurryUp;
    unsigned char hurryDown;
    unsigned char unk_02[2];
};
static_assert(offsetof(RaceCountdownNotices, hurryUp) == 0);
static_assert(offsetof(RaceCountdownNotices, hurryDown) == 1);
static_assert(offsetof(RaceCountdownNotices, unk_02) == 2);
static_assert(sizeof(RaceCountdownNotices) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern RaceCountdownNotices raceCountdownNotices __asm__("raceCountdownNotices");
}  // namespace detail
#endif

inline RaceCountdownNotices& PendingRaceCountdownNotices() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::raceCountdownNotices;
#else
    return *reinterpret_cast<RaceCountdownNotices*>(0x009b41c8u);
#endif
}

}  // namespace nfs::net
