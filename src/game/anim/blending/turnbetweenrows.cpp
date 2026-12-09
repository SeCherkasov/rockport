#if defined(__x86_64__)
#include "game/anim/blending/blend_orchestration.h"
#include "game/math/calculation.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/geometry/native_legacy_geometry.h"
namespace nfs::anim {
void TurnBetweenRows(const void* first, const void* second, void* result) {
    float a[4], b[4];
    int which;
    math::PickLongestRowXZBody(first, a, &which);
    const auto* p = static_cast<const unsigned*>(second) + which * 4;
    __builtin_memcpy(b, p, 4);
    b[1] = 0;
    __builtin_memcpy(b + 2, p + 2, 4);
    b[3] = 1;
    math::WithPrecision([&]<class Real>() {
        // 48DA30 returns a float under the current x87 precision, then the
        // original caller multiplies the register reply before storing F32.
        const math::Calculation angle = math::AngleBetweenVectors(b, a);
        volatile float degrees = Real(angle) * 57.2957763671875f;
        math::AxisAngleToAffine(result, degrees, 0, 1, 0);
        const auto* left = static_cast<const float*>(first);
        const auto* right = static_cast<const float*>(second);
        auto* out = static_cast<float*>(result);
        const float along = Real(left[12]) - right[12];
        out[13] = 0;
        out[12] = along;
        out[14] = Real(left[14]) - right[14];
    });
}
} // namespace nfs::anim

#else
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/numeric_primitives.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void PickLongestRowXZ(const void* rows, void* result, void* which);;
using PickLongestRowXZFn = void(const void* rows, void* result, void* which);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_THISCALL AxisAngleToAffine(void* result, float angle, float axisLead, float axisAcross, float axisThrough);
}  // namespace nfs::math
namespace nfs::sweep05 {
}  // namespace nfs::sweep05



// TurnBetweenRows, zEagl4Anim.obj.

// zEagl4Anim.obj: the turn about the up axis that carries one matrix's
// longest ground-plane row onto another's.

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00499990 -- the longest ground-plane row as a four-float vector and its
// number: cdecl, three stack words.
using Pick49a1a0Fn = void(const void* rows, void* result, int* which);
// 0x00499AA0 -- row `which` as a four-float vector: cdecl, three words.
using Row49a1a0Fn = void(const void* rows, void* result, int which);
// 0x0048DA30 -- the angle between two vectors: cdecl, two words, answered
// by `fpatan` and left wide in st(0).
using Angle49a1a0Fn = long double(const void* first, const void* second);
// 0x00494210 -- a turn about an axis as a full matrix: thiscall, `ret 0x10`.
using Turn49a1a0Fn = void NFS_THISCALL(void* result, float angle,
                                       float lead, float across,
                                       float through);

}  // namespace

// 0x0049A1A0, 124 bytes. The longest ground-plane row of `first` and its
// number (0x00499990; the number lands in `first`'s own argument slot once
// the pointer is in esi) pick the same row of `second` (0x00499AA0). The
// angle from the second row to the first (0x0048DA30), scaled by the float
// at 0x00890974 and rounded by the `fstp` into the argument slot, turns
// `out` about (0, 1, 0) (0x00494210; the three axis words are pushed before
// the angle call). The translation is then the difference of the two
// matrices' +0x30 and +0x38 with a zero at +0x34, written in the original's
// order. cdecl, three stack words, bare `ret`.
void TurnBetweenRows_49a1a0(void* first, void* second, void* out) {
    unsigned char firstRow[0x10];
    unsigned char secondRow[0x10];
    int which;
    ::nfs::Named<::nfs::math::PickLongestRowXZFn>(&::nfs::math::PickLongestRowXZ)(first, firstRow, &which);
    ::nfs::CodeAt<Row49a1a0Fn>(0x00499aa0u)(second, secondRow, which);
    const long double angle =
        ::nfs::CodeAt<Angle49a1a0Fn>(0x0048da30u)(secondRow, firstRow);
    ::nfs::Named<Turn49a1a0Fn>(&::nfs::math::AxisAngleToAffine)(
        out, static_cast<float>(angle * NFS_OBJ(sharedDegreesPerRadian)), 0.0f,
        1.0f, 0.0f);
    const float along = At<float>(first, 0x30) - At<float>(second, 0x30);
    At<float>(out, 0x34) = 0.0f;
    At<float>(out, 0x30) = along;
    At<float>(out, 0x38) = At<float>(first, 0x38) - At<float>(second, 0x38);
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x0049a1a0, nfs::anim::TurnBetweenRows_49a1a0);
NFS_DIAGNOSTIC_CODE(0x0049a1a0, nfs::anim::TurnBetweenRows_49a1a0);

#endif
