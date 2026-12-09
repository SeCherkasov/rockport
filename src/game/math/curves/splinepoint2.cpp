#include "game/math/sampling/sample_bits.h"
#include "game/math/curves/native_curve_paths.h"
#include "game/math/vectors/vector_arithmetic.h"
#if defined(__x86_64__)
#define NFS_CURVE_EVALUATE_RAW ::nfs::math::SampleNativeSpline
#else
#define NFS_CURVE_EVALUATE_RAW ::nfs::CodeAt<Evaluate657cf0Fn>(0x006497b0u)
#endif
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// The two siblings of Point_657cb0 (math/splinepoint.cpp) over the spline
// evaluation 0x006497B0. Belongs next to math/splinepoint.cpp.

namespace nfs::math {

// 0x006497B0 -- evaluates the spline into four words at `out`: thiscall,
// three words (out, the parameter word, the selector), `ret 0xc`.
using Evaluate657cf0Fn = void NFS_THISCALL(void* self, void* out,
                                           unsigned value, unsigned index);

// 0x00657CF0, 53 bytes. Evaluates the spline (still in ecx) at `value` with
// the selector 1 into a 16-byte aligned local and copies the first three
// words to `out`: the first through the x87 (`fld` at 0x00657D09, `fstp`
// at 0x00657D13), the other two as words. eax is `out` at the `ret`.
// Thiscall, two words, `ret 0x8`.
float* NFS_THISCALL Point_657cf0(void* self, float* out, unsigned value) {
    alignas(16) unsigned point[4];
    NFS_CURVE_EVALUATE_RAW(self, point, value, 1u);
    #if defined(__x86_64__)
    const float x = QuietSample(point[0]);
#else
    const volatile float* const first =
        reinterpret_cast<const volatile float*>(&point[0]);
    const float x = *first;
#endif
    *reinterpret_cast<volatile float*>(out) = x;
    reinterpret_cast<unsigned*>(out)[1] = point[1];
    reinterpret_cast<unsigned*>(out)[2] = point[2];
    return out;
}

// 0x00657D30, 35 bytes. Evaluates the spline at `value` with the selector 0
// into a 16-byte aligned local and answers its fourth float (`fld
// [esp+0xc]` at 0x00657D49 once the callee has popped its three words): a
// plain load, no arithmetic, so a float answer is exact. Thiscall, one
// word, `ret 0x4`.
float NFS_THISCALL Fourth_657d30(void* self, unsigned value) {
    alignas(16) float point[4];
    NFS_CURVE_EVALUATE_RAW(self, point, value, 0u);
    return point[3];
}

}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x00657cf0, nfs::math::Point_657cf0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00657cf0, nfs::math::Point_657cf0);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00657d30, nfs::math::Fourth_657d30);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00657d30, nfs::math::Fourth_657d30);
#endif
