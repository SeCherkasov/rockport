#pragma once

#include "game/math/geometry/legacy_geometry.h"
#include <cstddef>

namespace nfs::math {
struct TwoLinkSolveArguments;
struct TwoLinkPoseArguments;

// Borrowed parameter view proved by 4A8020 and 4A9BF0. No allocation or
// complete object lifetime is inferred from these two numerical operations.
struct __attribute__((may_alias)) TwoLinkHinge {
    unsigned char unk_00[4];
    unsigned rootIndex;
    unsigned middleIndex;
    unsigned endIndex;
    float firstLength;
    float secondLength;
    float hingeAxis[3];

    void Solve(TwoLinkSolveArguments& actual) const;
    void ApplyToPose(TwoLinkPoseArguments& actual) const;

    static void NFS_MATH_THISCALL SolveEntry(const TwoLinkHinge* self,
        const void* placement, const float* target, float* destination,
        void* hinge, const void* rest, const float* pole);
    static void NFS_MATH_THISCALL ApplyToPoseEntry(const TwoLinkHinge* self,
        const void* target, const unsigned char* pose, unsigned char* output,
        unsigned derivePole, const float* pole);
};
static_assert(offsetof(TwoLinkHinge, rootIndex) == 0x04);
static_assert(offsetof(TwoLinkHinge, middleIndex) == 0x08);
static_assert(offsetof(TwoLinkHinge, endIndex) == 0x0c);
static_assert(offsetof(TwoLinkHinge, firstLength) == 0x10);
static_assert(offsetof(TwoLinkHinge, secondLength) == 0x14);
static_assert(offsetof(TwoLinkHinge, hingeAxis) == 0x18);
static_assert(sizeof(TwoLinkHinge) == 0x24);
} // namespace nfs::math
