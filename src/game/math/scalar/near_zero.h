#pragma once

#include <bit>
#include <cstdint>

namespace nfs::math {

// The original scalar comparisons load this exact binary32 threshold.
inline constexpr float nearZeroThreshold = std::bit_cast<float>(std::uint32_t{0x358637bdu});

}  // namespace nfs::math
