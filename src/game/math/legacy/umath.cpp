#if defined(__x86_64__)
#include "game/math/legacy/rawmath.h"
namespace nfs::math {
float UMath_Bound(float value, float limit) {
    const float capped = value < limit ? value : limit;
    const float negated = -limit;
    const volatile Calculation selected = negated > capped ? negated : capped;
    return static_cast<float>(selected);
}
Calculation UMath_Normalize(float* vector) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> Calculation {
        const Real x = vector[0], y = vector[1], z = vector[2];
        // 0x00410220 narrows the complete squared length before FSQRT.
        volatile float square = (x * x + y * y) + z * z;
        const Real length = SquareRootRaw(square);
        if (length != 0.0) {
            const Real inverse = 1.0f / length;
            // Stores are ordered and later components are read after each store.
            vector[0] = static_cast<float>(inverse * vector[0]);
            vector[1] = static_cast<float>(inverse * vector[1]);
            vector[2] = static_cast<float>(inverse * vector[2]);
        }
        return length;
    });
}
}
#else
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// UMath, zAI.obj.

namespace nfs::math {
// 0x00401D30. Clamps into [-limit, limit]. Both comparisons let an unordered
// pair through to the same side the original sends it: `test ah,0x5` with `jp`
// at 0x00401D3D keeps plain `<`, and `test ah,0x41` with `jne` at 0x00401D5A
// keeps plain `>`. The `fst` at 0x00401D4F narrows the negation on its way to
// the argument slot, but a sign flip is exact in both widths, so the value the
// original compares and the value it returns are the same number.
float UMath_Bound(float value, float limit) {
    const float capped = value < limit ? value : limit;
    const float negated = -limit;
    return negated > capped ? negated : capped;
}

}  // namespace nfs::math

namespace nfs::math {
namespace {
template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// The square root comes back in st(0) at the width the coprocessor produced.
// 0x00410220 compares it against zero and divides by it without ever putting it
// through a four-byte slot, so the answer is taken here as `long double`: naming
// `float` would ask GCC for a `fstps`/`flds` pair the original does not make.
using SquareRootFn = long double(float);

// The two globals every gated normalise reads: 0.0f and 1.0f out of `.rdata`.
inline float Zero() { return Global<const float>(NFS_AT(sharedFloatZero)); }
inline float One() { return Global<const float>(NFS_AT(sharedUnitAndBaseInterface)); }

}  // namespace

// 0x00410220. The vector is scaled to unit length in place and its length comes
// back in st(0). The guard is `fucompp` against 0.0f under `test ah,0x44` and
// `jnp`: on that mask only "equal" leaves PF clear, so the scaling is skipped
// on a zero length and taken on an unordered one -- which is what `!=` says in
// C++ as well.
long double UMath_Normalize(float* vector) {
    float* const source = vector;
    long double length;
    // The original overwrites its incoming pointer word with rounded len2,
    // then preserves the unrounded root below the ordered in-place products.
    asm volatile(
        "flds 8(%%esi)\n\t"
        "flds 4(%%esi)\n\t"
        "flds (%%esi)\n\t"
        "fld %%st(0)\n\t"
        "fmul %%st(1), %%st\n\t"
        "fld %%st(2)\n\t"
        "fmul %%st(3), %%st\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fld %%st(3)\n\t"
        "fmul %%st(4), %%st\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fstps %[argument]\n\t"
        "movl %[argument], %%eax\n\t"
        "fstp %%st(0)\n\t"
        "pushl %%eax\n\t"
        "fstp %%st(0)\n\t"
        "fstp %%st(0)\n\t"
        "call " NFS_ASM_CODE(6053504) "\n\t"
        "flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "addl $4, %%esp\n\t"
        "fld %%st(1)\n\t"
        "fucompp\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x44, %%ah\n\t"
        "jnp 1f\n\t"
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "fdiv %%st(1), %%st\n\t"
        "fld %%st(0)\n\t"
        "fmuls (%%esi)\n\t"
        "fstps (%%esi)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 4(%%esi)\n\t"
        "fstps 4(%%esi)\n\t"
        "fmuls 8(%%esi)\n\t"
        "fstps 8(%%esi)\n\t"
        "1:"
        : "=t" (length), [argument] "+m" (vector)
        : "S" (source)
        : "eax", "st(1)", "st(2)", "st(3)", "st(4)", "cc", "memory");
    return length;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00401d30, nfs::math::UMath_Bound);
NFS_DIAGNOSTIC_CODE(0x00401d30, nfs::math::UMath_Bound);
NFS_BIND_CODE(0x00410220, nfs::math::UMath_Normalize);
NFS_DIAGNOSTIC_CODE(0x00410220, nfs::math::UMath_Normalize);

#endif
