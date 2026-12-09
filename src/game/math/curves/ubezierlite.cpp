#if defined(__x86_64__)
#define NFS_CURVE_REAL Real
#else
#define NFS_CURVE_REAL ::nfs::math::Calculation
#endif
#include "game/math/calculation.h"
#include "game/math/curves/native_curve_paths.h"
#include "game/math/vectors/vector_arithmetic.h"
#if defined(__x86_64__)
#define NFS_CURVE_TRANSFORM ::nfs::math::TransformNativeCurveVector
#else
#define NFS_CURVE_TRANSFORM ::nfs::CodeAt<TransformFn>(0x004fa510u)
#endif
#if defined(__x86_64__)
#include "game/math/matrices/matrix.h"
namespace nfs::math { inline void TransformNativeCurveVector(const void* vector, const void* matrix, float* out) { TransformFourVector(static_cast<const float*>(vector), matrix, out); } }
#endif
#include "game/math/calculation.h"
#include "core/field.h"
#include "core/fill.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/curves/curve_basis_tables.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void MultiplyMatricesBuffered(const void* left, const void* right, void* result);
}  // namespace nfs::math



// UBezierLite, zFoundation.obj.

namespace nfs::math {
// 0x005CE2B0, 95 bytes. Bezier evaluation: the basis 0x008A3180 times the
// control matrix (0x005CAB00, cdecl (left, right, out), 64-byte out), then
// the row {t*t*t, t*t, t, 1} (the square narrowed by `fst` at 0x005CE2C9,
// the cube taken from the wide square, `fstp` at 0x005CE2DF; t as its
// bits) through it (0x004FA510, cdecl (vector, matrix, out)); out.w = 1.0.
// Cdecl, three stack words (control E+4, t E+8, out E+0xC), bare `ret`.
void Evaluate_5ce2b0(const void* control, unsigned bits, float* out) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    using MultiplyFn = void(const void* left, const void* right, void* out);
#if !defined(__x86_64__)
    using TransformFn = void(const void* vector, const void* matrix,
                             float* out);
#endif
    float matrix[16];
    unsigned row[4];
    const float t = __builtin_bit_cast(float, bits);
    const NFS_CURVE_REAL square = static_cast<NFS_CURVE_REAL>(t) * t;
    volatile float slot2 = square;
    volatile float slot3 = square * t;
    row[0] = __builtin_bit_cast(unsigned, static_cast<float>(slot3));
    row[1] = __builtin_bit_cast(unsigned, static_cast<float>(slot2));
    row[2] = bits;
    row[3] = 0x3f800000u;
    ::nfs::Named<MultiplyFn>(&::nfs::math::MultiplyMatricesBuffered)(
        CurveBasisMatrix(CurveBasis::Bezier), control, matrix);
    NFS_CURVE_TRANSFORM(row, matrix, out);
    reinterpret_cast<unsigned*>(out)[3] = 0x3f800000u;

#if defined(__x86_64__)
    });
#endif
}

}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x005ce2b0, nfs::math::Evaluate_5ce2b0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x005ce2b0, nfs::math::Evaluate_5ce2b0);
#endif
