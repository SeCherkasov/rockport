#if defined(__x86_64__)
#include "game/math/calculation.h"
#include "game/math/scalar/inverse_trigonometry.h"
#include "game/math/scalar/turn_units.h"
namespace nfs::math {
namespace {


inline Calculation Wide(float value) { return value; }

// One `fstp` of the original into four bytes.  Naming a `float` is not a
// narrowing at -O3 and neither is a cast; the volatile slot is.
inline float Narrow(Calculation value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

}  // namespace

Calculation PathTurnAngle(float first, float second,
                                      const float* span) {
    return WithPrecision([&]<class Real>() -> Calculation {
        // The three components are loaded before anything else is computed --
        // `fld [eax+8]`, `[eax+4]`, `[eax]` -- and the two sums are associated the
        // way the original associates them: the squares of the sides added in the
        // order they were pushed, and the span's three squares as (x + y) + z.
        const Real sides = Real(first) * first + Real(second) * second;
        const Real square = (Real(span[0]) * span[0] +
                                    Real(span[1]) * span[1]) +
                                   Real(span[2]) * span[2];
        const Real divisor =
            Real(first) * second * -2.0f;

        const float cosine = Narrow((sides - square) / divisor);

        if (cosine < -0.99f) {
            return piRadians;
        }
        if (cosine > 0.99f) {
            return 0.0f;
        }
        return ::nfs::math::ArcCosine(cosine);
    });
}

}  // namespace nfs::math


#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/math/scalar/inverse_trigonometry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// 0x0049C770, `ret 0xc` -- stdcall, three stack words: two lengths and a
// pointer to three floats.  One caller, 0x004A8020.
//
// The body is the law of cosines with the sign of the cosine turned over, and
// then an arc cosine.  Written out:
//
//     value = ((a*a + b*b) - (p0*p0 + p1*p1 + p2*p2)) / (a * b * -2.0)
//
// The numerator is the usual `a² + b² - c²` with `c` the length of the span
// `p`; the divisor is `-2ab` rather than `2ab`, so what comes out is minus the
// cosine of the angle the two sides meet at, and the arc cosine of that is its
// supplement -- the angle the path turns through at the middle vertex when it
// runs `a` then `b` and ends up `p` away from where it began.  Hence the name;
// nothing here is an EA name.
//
// Every `fst`/`fstp` of the original, and where the rounding slot went:
//
//   0x0049C7B0  fstp DWORD PTR [esp+0x4]   the quotient, rounded to float and
//                                          written back over the first
//                                          argument's own slot.  Both
//                                          comparisons below and the argument
//                                          of the arc cosine read that slot
//                                          again, so the whole tail works on
//                                          the rounded copy -- `cosine` here,
//                                          taken through a `volatile float`.
//   0x0049C7B4  fstp st(0)  (x3)           register-stack cleanup, no store.
//
// There is no other store: the three branches each answer straight from the
// register stack.
//
// The two comparisons, read one pair at a time as the NaN rules require:
//
//   0x0049C7BE  fcomp -0.99 ; test ah,0x5 ; jp
//       Mask 0x5 takes C0 and C2 and the branch goes by parity.  "Below" sets
//       C0 alone -- odd, so `jp` is not taken and the fall-through answers pi.
//       "Above", "equal" and "unordered" all come out even and jump on.  That
//       is exactly `if (cosine < -0.99) return pi;` in C++: the comparison is
//       false on a NaN and a NaN goes on, which is what the original does.
//
//   0x0049C7D8  fcomp 0.99 ; test ah,0x41 ; jne
//       Mask 0x41 takes C3 and C0 and the branch goes by zero.  Only "above"
//       leaves both clear, so only "above" falls through to the answer 0.0;
//       "below" (C0), "equal" (C3) and "unordered" (both) jump on.  That is
//       `if (cosine > 0.99) return 0.0;` -- again false on a NaN, as here.
//
// The answer is left on the register stack at its full width by all three
// paths, so the return type is `long double`: the two constant branches load a
// float and the third hands back whatever the CRT helper left in st(0).
// Declaring it `float` would make GCC round it through memory before the
// `ret`, which the original never does.

namespace nfs::math {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) { return value; }

// One `fstp` of the original into four bytes.  Naming a `float` is not a
// narrowing at -O3 and neither is a cast; the volatile slot is.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

}  // namespace

long double NFS_STDCALL PathTurnAngle(float first, float second,
                                      const float* span) {
    // The three components are loaded before anything else is computed --
    // `fld [eax+8]`, `[eax+4]`, `[eax]` -- and the two sums are associated the
    // way the original associates them: the squares of the sides added in the
    // order they were pushed, and the span's three squares as (x + y) + z.
    const long double sides = Wide(first) * first + Wide(second) * second;
    const long double square = (Wide(span[0]) * span[0] +
                                Wide(span[1]) * span[1]) +
                               Wide(span[2]) * span[2];
    const long double divisor =
        Wide(first) * second * Global<const float>(NFS_AT(earlySharedFloatNegativeTwo));

    const float cosine = Narrow((sides - square) / divisor);

    if (cosine < Global<const float>(NFS_AT(rdata_00895C44))) {
        return Global<const float>(NFS_AT(rdata_00895444));
    }
    if (cosine > Global<const float>(NFS_AT(sharedFloat0p99))) {
        return Global<const float>(NFS_AT(sharedFloatZero));
    }
    return ::nfs::math::ArcCosine(cosine);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0049c770, nfs::math::PathTurnAngle);
NFS_DIAGNOSTIC_CODE(0x0049c770, nfs::math::PathTurnAngle);

#endif
