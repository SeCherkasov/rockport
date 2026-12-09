#include "game/math/calculation.h"
#if defined(__i386__)
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#endif

namespace nfs::math {

void NormaliseThree(float* result, const float* source);
void CrossIntoFirst(float* result, const float* left, const float* right);

}  // namespace nfs::math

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

}  // namespace

// 0x006BE080. An orthonormal basis out of two vectors sixteen bytes apart. The
// first row is the first vector normalised; the third is the normalised cross
// of it with the second; the middle row closes the set. The original leaves
// the fourth column of each row holding whatever the cross wrote past its
// three components and only then clears it, so the clearing is what stands
// here.
void BasisFromTwoVectors_6be080(void* result, const void* vectors) {
    float forward[3];
    float side[3];
    float upward[3];

    ::nfs::math::NormaliseThree(forward,
                                &At<float>(vectors, 0x00));
    ::nfs::math::CrossIntoFirst(side, forward, &At<float>(vectors, 0x10));
    ::nfs::math::NormaliseThree(side, side);
    ::nfs::math::CrossIntoFirst(upward, side, forward);

    At<float>(result, 0x00) = forward[0];
    At<float>(result, 0x04) = forward[1];
    At<float>(result, 0x08) = forward[2];
    At<unsigned>(result, 0x0c) = 0u;
    At<float>(result, 0x10) = upward[0];
    At<float>(result, 0x14) = upward[1];
    At<float>(result, 0x18) = upward[2];
    At<unsigned>(result, 0x1c) = 0u;
    At<float>(result, 0x20) = side[0];
    At<float>(result, 0x24) = side[1];
    At<float>(result, 0x28) = side[2];
    At<unsigned>(result, 0x2c) = 0u;
    At<unsigned>(result, 0x30) = 0u;
    At<unsigned>(result, 0x34) = 0u;
    At<unsigned>(result, 0x38) = 0u;
    At<unsigned>(result, 0x3c) = 0x3f800000u;
}

}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x006be080, nfs::math::BasisFromTwoVectors_6be080);
NFS_DIAGNOSTIC_CODE(0x006be080, nfs::math::BasisFromTwoVectors_6be080);

#endif
