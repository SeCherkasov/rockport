#pragma once

#include <array>

namespace nfs::math {

struct SplineArcLengthResolution {
    float scaledUnitLength;
    float unitLength;
    float entriesPerUnitLength;
};

// The builder chooses a resolution class; the lookup reads the same class.
inline constexpr std::array<SplineArcLengthResolution, 7> kSplineArcLengthResolutions{{
    {16.0f,    0x1p-12f, 0x1p-4f},
    {64.0f,    0x1p-10f, 0x1p-6f},
    {256.0f,   0x1p-8f,  0x1p-8f},
    {1024.0f,  0x1p-6f,  0x1p-10f},
    {4096.0f,  0x1p-4f,  0x1p-12f},
    {16384.0f, 0x1p-2f,  0x1p-14f},
    {65536.0f, 1.0f,     0x1p-16f},
}};

}  // namespace nfs::math
