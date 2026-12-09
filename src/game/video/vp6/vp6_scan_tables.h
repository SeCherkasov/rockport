#pragma once

#include <cstdint>

namespace nfs::video::vp6_scan {

inline constexpr unsigned kCoefficientCount = 64;

// The inverse builders publish the selected table into the decoder state.
// The quantizer uses a separate scan order and skips its DC entry.

inline constinit std::uint32_t quantizerScan[kCoefficientCount]{
    0, 1, 8, 16, 9, 2, 3, 10,
    17, 24, 32, 25, 18, 11, 4, 5,
    12, 19, 26, 33, 40, 48, 41, 34,
    27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36,
    29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46,
    53, 60, 61, 54, 47, 55, 62, 63
};

inline constinit std::uint32_t inverseInputOrder[kCoefficientCount]{
    0, 1, 5, 6, 14, 15, 27, 28,
    2, 4, 7, 13, 16, 26, 29, 42,
    3, 8, 12, 17, 25, 30, 41, 43,
    9, 11, 18, 24, 31, 40, 44, 53,
    10, 19, 23, 32, 39, 45, 52, 54,
    20, 22, 33, 38, 46, 51, 55, 60,
    21, 34, 37, 47, 50, 56, 59, 61,
    35, 36, 48, 49, 57, 58, 62, 63
};

inline constinit std::uint32_t primaryCoefficientScan[kCoefficientCount]{
    0, 8, 1, 2, 9, 16, 24, 17,
    10, 3, 32, 11, 18, 25, 4, 12,
    5, 26, 19, 40, 33, 34, 41, 48,
    27, 6, 13, 20, 28, 21, 14, 7,
    56, 49, 42, 35, 43, 50, 57, 36,
    15, 22, 29, 30, 23, 44, 37, 58,
    51, 59, 38, 45, 52, 31, 60, 53,
    46, 39, 47, 54, 61, 62, 55, 63
};

inline constinit std::uint32_t alternateCoefficientScan[kCoefficientCount]{
    0, 8, 1, 2, 9, 16, 24, 17,
    10, 3, 4, 11, 18, 25, 32, 40,
    33, 26, 19, 12, 5, 6, 13, 20,
    27, 34, 41, 48, 56, 49, 42, 35,
    28, 21, 14, 7, 15, 22, 29, 36,
    43, 50, 57, 58, 51, 44, 37, 30,
    23, 31, 38, 45, 52, 59, 60, 53,
    46, 39, 47, 54, 61, 62, 55, 63
};

void BuildInverse(void* state, const std::uint32_t (&coefficientScan)[kCoefficientCount]);

}  // namespace nfs::video::vp6_scan
