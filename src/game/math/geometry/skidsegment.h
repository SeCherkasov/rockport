#pragma once

#include <cstddef>
#include "game/math/geometry/legacy_geometry.h"

namespace nfs::math {

// SkidSegment, as its methods read it. Offsets and types are from the
// bodies at 0x00721FC0, 0x00722030; the size is not proven, so it is not
// asserted.
struct SkidSegment {
    unsigned field_0;
    float field_4;
    float field_8;

    // The packed record is borrowed; these operations do not own its storage.
    static void NFS_MATH_THISCALL StorePointAndOffset(
        SkidSegment* self, const void* source, const float* offset);
    static void NFS_MATH_THISCALL ReadPointAndOffset(
        const SkidSegment* self, void* point, float* offset);
    static void NFS_MATH_THISCALL BuildCorners(
        const SkidSegment* self, float* high, float* low);
};

static_assert(offsetof(SkidSegment, field_0) == 0x0);
static_assert(offsetof(SkidSegment, field_4) == 0x4);
static_assert(offsetof(SkidSegment, field_8) == 0x8);

}  // namespace nfs::math
