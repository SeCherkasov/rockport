#include "game/math/sampling/sample_bits.h"
#include "game/math/curves/native_curve_paths.h"
#include "game/math/vectors/vector_arithmetic.h"
#if defined(__x86_64__)
#define NFS_CURVE_EVALUATE_RAW ::nfs::math::SampleNativeSpline
#else
#define NFS_CURVE_EVALUATE_RAW ::nfs::CodeAt<Evaluate657cb0Fn>(0x006497b0u)
#endif
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// A spline's point as three words: the four-word answer of the spline
// evaluation (Evaluate_6497b0, math/mischelpers.cpp) cut down to x, y, z.
// Belongs next to math/mischelpers.cpp.

namespace nfs::math {

// 0x006497B0 -- evaluate the spline into four words at `out`: thiscall,
// three words, `ret 0xc`; answers out.
using Evaluate657cb0Fn = void* NFS_THISCALL(void* self, void* out,
                                            unsigned value, unsigned index);

// 0x00657CB0, 55 bytes. Evaluates the spline (0x006497B0, the spline passed
// on in ecx untouched) at `value`/`index` into a 16-byte aligned local and
// copies the first three words to `out`: the first through the x87 (`fld`
// then `fstp`), the other two as words. Answers out. Thiscall, three words,
// `ret 0xc`.
float* NFS_THISCALL Point_657cb0(void* self, float* out, unsigned value,
                                 unsigned index) {
    alignas(16) unsigned point[4];
    NFS_CURVE_EVALUATE_RAW(self, point, value, index);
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

}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x00657cb0, nfs::math::Point_657cb0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00657cb0, nfs::math::Point_657cb0);
#endif
