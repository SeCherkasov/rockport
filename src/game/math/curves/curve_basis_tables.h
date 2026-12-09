#pragma once

#include "game/math/transforms/transform.h"
#include <cstdint>

namespace nfs::math {

enum class CurveBasis : unsigned {
    Bezier,
    Interpolating,
    BezierDerivative,
    InterpolatingDerivative,
    BezierSecondDerivative,
    InterpolatingSecondDerivative,
};

struct CurveBasisTables {
    Matrix4 matrices[6];
    char palNameAndPadding[8];
    unsigned palTag;
};

static_assert(offsetof(CurveBasisTables, matrices) == 0);
static_assert(offsetof(CurveBasisTables, palNameAndPadding) == 0x180);
static_assert(offsetof(CurveBasisTables, palTag) == 0x188);
static_assert(sizeof(CurveBasisTables) == 0x18c);

extern const CurveBasisTables curveBasisTables __asm__("nfs_math_curve_basis");

[[gnu::always_inline]] inline const Matrix4* CurveBasisMatrix(CurveBasis basis) {
    const unsigned index = static_cast<unsigned>(basis);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return &curveBasisTables.matrices[index];
#else
    return reinterpret_cast<const Matrix4*>(0x008A3180u + index * sizeof(Matrix4));
#endif
}

// The legacy table selectors return the address in a raw 32-bit ABI slot.
[[gnu::always_inline]] inline std::uintptr_t CurveBasisAddress(CurveBasis basis) {
    return reinterpret_cast<std::uintptr_t>(CurveBasisMatrix(basis));
}

}  // namespace nfs::math
