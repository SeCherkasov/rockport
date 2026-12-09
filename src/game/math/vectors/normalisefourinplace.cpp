#include "game/math/calculation.h"
#if defined(__i386__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::math {

// math/rawmath.cpp

// math/geom.cpp
void MultiplyQuaternions(const float* left, const float* right, float* result);
// math/geom14.cpp
void TurnVectorByQuaternion(const void* quaternion, const void* vector,
                            void* result);
// math/geom15.cpp
void TurnPointByQuaternion(const void* quaternion, const void* vector,
                           void* result);
// math/geom8.cpp
void PublishPlanarTurn(const float* from, const float* to, float* result);

}  // namespace nfs::math

namespace nfs::sweep21 {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0048E920 -- 142 bytes.
//
// Turn the unit y axis by the object's orientation, publish the planar turn of
// what comes back, and copy the object's position out. The two-float pair and
// the four-float quaternion share one frame in the original, in that order,
// because the planar turn reads a third component off the end of the pair.

void PublishPlanarFromOrientation(void* source, float* turn, float* position) {
    float frame[6];
    frame[2] = 0.0f;
    frame[3] = 1.0f;
    frame[4] = 0.0f;
    frame[5] = 1.0f;

    float turned[4];
    ::nfs::math::TurnPointByQuaternion(
        static_cast<unsigned char*>(source) + 0x10, &frame[2], turned);

    frame[0] = turned[0];
    frame[1] = turned[2];
    frame[2] = 0.0f;
    frame[3] = 1.0f;
    ::nfs::math::PublishPlanarTurn(&frame[2], &frame[0], turn);

    const float* const origin = reinterpret_cast<const float*>(
        static_cast<unsigned char*>(source) + 0x20);
    position[0] = origin[0];
    position[1] = origin[1];
    position[2] = origin[2];
}

// ---------------------------------------------------------------------------
// 0x0048E9B0 -- 163 bytes.
//
// Compose the conjugate of one rotation with another, then turn the flattened
// axis by the result and shift it. The middle component of the answer is
// written first and is always zero, exactly as the original writes it.

void ComposeInverseTurn(const float* orientation, const float* offset,
                        const float* rotation, const float* axis,
                        void* combined, float* result) {
    float conjugate[4];
    conjugate[0] = rotation[0];
    #if defined(__i386__)
    conjugate[1] = rotation[1] * Constant(NFS_AT(earlySharedFloatNegativeOne));
#else
    volatile float negativeOne = -1.0f;
    conjugate[1] = rotation[1] * negativeOne;
#endif
    conjugate[2] = rotation[2];
    conjugate[3] = rotation[3];
    ::nfs::math::MultiplyQuaternions(conjugate, orientation,
                                     static_cast<float*>(combined));

    float local[4];
    float turned[4];
    local[0] = -axis[0];
    local[1] = 0.0f;
    local[2] = -axis[2];
    local[3] = 1.0f;
    ::nfs::math::TurnPointByQuaternion(combined, local, turned);

    result[1] = 0.0f;
    result[0] = turned[0] + offset[0];
    result[2] = turned[2] + offset[2];
}

// ---------------------------------------------------------------------------
// 0x0048EA60 -- 144 bytes.
//
// Advance the state: multiply its orientation by the rotation in place, then
// turn its position by the same rotation and shift it.

void AdvanceOrientation(const float* rotation, const float* offset,
                        void* state) {
    float* const orientation = reinterpret_cast<float*>(
        static_cast<unsigned char*>(state) + 0x10);

    float turned[4];
    ::nfs::math::MultiplyQuaternions(orientation, rotation, turned);
    orientation[0] = turned[0];
    orientation[1] = turned[1];
    orientation[2] = turned[2];

    float point[4];
    point[0] = At<float>(state, 0x20);
    point[1] = At<float>(state, 0x24);
    orientation[3] = turned[3];
    point[2] = At<float>(state, 0x28);
    point[3] = 1.0f;

    ::nfs::math::TurnPointByQuaternion(rotation, point, turned);
    At<float>(state, 0x20) = turned[0] + offset[0];
    At<float>(state, 0x24) = turned[1] + offset[1];
    At<float>(state, 0x28) = turned[2] + offset[2];
}

// ---------------------------------------------------------------------------
// 0x0048EAF0 -- 72 bytes. The same composition written for a caller that owns
// both destinations.

void ComposeTurnAndOffset(const float* rotation, const float* offset,
                          const float* other, const float* vector,
                          float* combined, float* result) {
    ::nfs::math::MultiplyQuaternions(other, rotation, combined);
    ::nfs::math::TurnVectorByQuaternion(rotation, vector, result);
    result[0] = offset[0] + result[0];
    result[1] = offset[1] + result[1];
    result[2] = offset[2] + result[2];
}

}  // namespace nfs::sweep21

#if defined(__i386__)
NFS_BIND_CODE(0x0048e920, nfs::sweep21::PublishPlanarFromOrientation);
NFS_DIAGNOSTIC_CODE(0x0048e920, nfs::sweep21::PublishPlanarFromOrientation);
NFS_BIND_CODE(0x0048e9b0, nfs::sweep21::ComposeInverseTurn);
NFS_DIAGNOSTIC_CODE(0x0048e9b0, nfs::sweep21::ComposeInverseTurn);
NFS_BIND_CODE(0x0048ea60, nfs::sweep21::AdvanceOrientation);
NFS_DIAGNOSTIC_CODE(0x0048ea60, nfs::sweep21::AdvanceOrientation);
NFS_BIND_CODE(0x0048eaf0, nfs::sweep21::ComposeTurnAndOffset);
NFS_DIAGNOSTIC_CODE(0x0048eaf0, nfs::sweep21::ComposeTurnAndOffset);

#endif
