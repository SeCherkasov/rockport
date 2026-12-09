#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::camera {

// The mover caches one ground reference independently of its current point.
struct __attribute__((may_alias)) CameraGroundReference {
    unsigned char unk_00[0x50];
    volatile float referenceHeight;

    static long double Query(const float* point);
    long double HeightAbove(const float* point) const;
    void SampleWorld();
};
static_assert(offsetof(CameraGroundReference, referenceHeight) == 0x50);

long double NFS_THISCALL CameraHeightAboveGround(CameraGroundReference*,
                                                const float*);
void NFS_THISCALL SampleCameraGroundReference(CameraGroundReference*);
} // namespace nfs::camera
