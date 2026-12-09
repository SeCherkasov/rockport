#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#if defined(__i386__)
#include "core/original_data/shared/objects.h"
#endif
#include "game/math/calculation.h"
#include "game/math/vectors/face_intersection.h"
#include <cmath>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// SegmentCrossesFace, zTrack.obj.

namespace nfs::math {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The x87 keeps everything at stack width until a store rounds it.

}  // namespace


// 0x00726D20. Where a segment crosses the plane this object carries, when it
// crosses it at all and the crossing is inside the face.
//
// The plane is a point at +0x30 and a normal at +0x70. Both ends are measured
// against it; the answer is nothing unless the two measurements have opposite
// signs, which is asked as "is their product below nought" so that a NaN falls
// out with the rest. The crossing is placed by the ratio of the two distances
// and handed to 0x00726AF0, which says whether it is within the face; only then
// does the caller's buffer get written, and only if it asked for one.
//
// The near measurement never leaves the register, so its product and its
// magnitude are both at register width. The far one is stored to a slot and
// read back for the ratio, so the ratio uses the rounded value while the
// product uses the unrounded one. That is in the original and both are written
// out here rather than smoothed into one.
unsigned char NFS_THISCALL SegmentCrossesFace_726d20(void* self,
                                                     const void* from,
                                                     const void* to,
                                                     void* hit) {
    return WithPrecision([&]<class Real>() -> unsigned char {
#if defined(__i386__)
    using LerpFn = float* (float*, const void*, const float*, float);
    using InsideFn = unsigned char NFS_THISCALL(void*, const float*, int);
#endif

    const float nx = At<float>(self, 0x70);
    const float ny = At<float>(self, 0x74);
    const float nz = At<float>(self, 0x78);

    const Real a0 = Real(At<float>(from, 0x00)) - At<float>(self, 0x30);
    const Real a1 = Real(At<float>(from, 0x04)) - At<float>(self, 0x34);
    const Real a2 = Real(At<float>(from, 0x08)) - At<float>(self, 0x38);
    const float b0 =
        static_cast<float>(Real(At<float>(to, 0x00)) - At<float>(self, 0x30));
    const float b1 =
        static_cast<float>(Real(At<float>(to, 0x04)) - At<float>(self, 0x34));
    const float b2 =
        static_cast<float>(Real(At<float>(to, 0x08)) - At<float>(self, 0x38));

    const Real nearSide = (a1 * ny + a2 * nz) + a0 * nx;
    const Real farWide = (Real(b2) * nz + Real(b1) * ny) + Real(b0) * nx;
    const float farSide = static_cast<float>(farWide);
#if defined(__x86_64__)
    if (!(farWide * nearSide < 0.0)) {
#else
    if (!(farWide * nearSide < Constant(NFS_AT_INT(sharedFloatZero)))) {
#endif
        return 0;
    }

    float delta[3];
    delta[0] =
        static_cast<float>(Real(At<float>(to, 0x00)) - At<float>(from, 0x00));
    delta[1] =
        static_cast<float>(Real(At<float>(to, 0x04)) - At<float>(from, 0x04));
    delta[2] =
        static_cast<float>(Real(At<float>(to, 0x08)) - At<float>(from, 0x08));

    const Real reach = std::abs(nearSide);
    const float ratio = static_cast<float>(
        reach / (std::abs(static_cast<Real>(farSide)) + reach));

    float placed[3];
#if defined(__x86_64__)
    const auto* start = static_cast<const float*>(from);
    for (unsigned i = 0; i < 3; ++i) placed[i] = float(Real(delta[i]) * ratio + start[i]);
    if (!PointInsidePolygon_726af0(self, placed, nullptr)) {
#else
    ::nfs::CodeAt<LerpFn>(0x0045f640u)(placed, from, delta, ratio);
    if (::nfs::CodeAt<InsideFn>(0x00726af0u)(self, placed, 0) == 0) {
#endif
        return 0;
    }
    if (hit != nullptr) {
        __builtin_memcpy(hit, placed, sizeof placed);
    }
    return 1;
    });
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00726d20, nfs::math::SegmentCrossesFace_726d20);
NFS_DIAGNOSTIC_CODE(0x00726d20, nfs::math::SegmentCrossesFace_726d20);
