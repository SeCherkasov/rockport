#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace nfs::car {

struct RidePartExclusion {
    std::int16_t model;
    std::int16_t slot;
    std::uint32_t partId;
};

inline constexpr std::size_t kRidePartExclusionCount = 330;
static_assert(sizeof(RidePartExclusion) == 8);
static_assert(offsetof(RidePartExclusion, partId) == 4);

std::uint32_t ReadRidePartSlotKind(std::uint32_t slot);
std::span<const RidePartExclusion, kRidePartExclusionCount> RandomRidePartExclusions();

}  // namespace nfs::car
