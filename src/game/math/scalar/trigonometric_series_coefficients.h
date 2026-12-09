#pragma once

#include <bit>
#include <cstdint>

namespace nfs::math::trigonometric_series {

// The wide, turn-reduced polynomials use these exact binary32 factors.
inline constexpr float kCosineTwelfth =
    std::bit_cast<float>(std::uint32_t{0x310f76c8});
inline constexpr float kSineThirteenth =
    std::bit_cast<float>(std::uint32_t{0x2f309211});
inline constexpr float kSineEleventh =
    std::bit_cast<float>(std::uint32_t{0x32d7322b});
// The shorter sine polynomial has a different rounding of the fifth term.
inline constexpr float kSineFifth =
    std::bit_cast<float>(std::uint32_t{0x3c088885});

}  // namespace nfs::math::trigonometric_series
