#if defined(__x86_64__)
#include "game/math/calculation.h"
#include "game/math/scalar/turn_units.h"
#include "game/math/scalar/trigonometric_series_coefficients.h"
namespace nfs::math {
Calculation Sine_8243c5(float value) {
    return WithPrecision([&]<class Real>() -> Calculation {
        const Real turn = turnUnits.radiansPerTurn;

        Real x = value;
        while (x > turn) {
            x -= turn;
        }

        const Real x2 = x * x;
        const Real x3 = x2 * x;
        const Real x5 = x3 * x2;
        const Real x7 = x5 * x2;
        const Real x9 = x7 * x2;
        const float x11 = static_cast<float>(x9 * x2);

        Real sum = x - x3 * 0.16666667f;
        sum = sum + x5 * trigonometric_series::kSineFifth;
        sum = sum - x7 * 0.0001984127f;
        sum = sum + x9 * 0.0000027557319f;
        sum = sum - static_cast<Real>(x11) * trigonometric_series::kSineEleventh;
        sum = sum + static_cast<Real>(x11) * x2 * trigonometric_series::kSineThirteenth;

        return sum;
    });
}


}

#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "game/math/scalar/trigonometric_series_coefficients.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x008243c5. Sine, by the Taylor series to the thirteenth power, with the
// argument brought under one turn first.
//
// The six constants name it: 0x00894210 is 1/3!, 0x008c5db0 is 1/5!,
// 0x00894208 is 1/7!, 0x00894204 is 1/9!, 0x008c5dac is 1/11! and 0x008c5da8
// is 1/13!, and 0x00894218 is 2*pi. Its one caller in this band divides the
// answer by the argument, which makes it a sinc window.
//
// The reduction is a subtraction loop and nothing more: it takes a turn away
// while the argument is above one, and it does not touch an argument below
// zero. That is a real limit of the original, not a shortcut of ours, and a
// large or negative argument gets the same answer here as there.
//
// Two things about it are not free choices. The powers are built by squaring
// upwards -- x2 from x, then each next power by one more multiply by x2 -- so
// that the roundings fall where the original's fall; and the eleventh power
// alone goes out to a four-byte slot and comes back (0x008243fe and
// 0x00824429), losing the bits a float cannot hold, before it is used twice.
// The thirteenth is that reloaded value times x2, so it carries the same loss.
//
// Everything else stays at the width the x87 stack carries it at, which is
// what `long double` says on this target. Writing the intermediates as `float`
// would be a different function on the last bit.
//
// The answer is wide, and the type has to say so. The original ends on
// `faddp` and moves the sum into st(6) with `fstp st(6)` (0x0082443F and
// 0x00824441) -- no store to memory anywhere, so the caller is handed the
// register-stack value at full width. Declared `float`, GCC put an
// `fstps (%esp); flds (%esp)` pair in front of the return and rounded an
// answer the original never rounded.
//
// Note that the entry for this address in the database runs to 0x0082447b and
// the body ends at 0x0082444e: what follows from 0x0082444f is a separate
// function.
long double Sine_8243c5(float value) {
    const long double turn = NFS_OBJ(rdata_00894218);

    long double x = value;
    while (x > turn) {
        x -= turn;
    }

    const long double x2 = x * x;
    const long double x3 = x2 * x;
    const long double x5 = x3 * x2;
    const long double x7 = x5 * x2;
    const long double x9 = x7 * x2;
    const float x11 = static_cast<float>(x9 * x2);

    long double sum = x - x3 * NFS_OBJ(sharedFloatOneSixth);
    sum = sum + x5 * trigonometric_series::kSineFifth;
    sum = sum - x7 * NFS_OBJ(rdata_00894208);
    sum = sum + x9 * NFS_OBJ(rdata_00894204);
    sum = sum - static_cast<long double>(x11) * trigonometric_series::kSineEleventh;
    sum = sum + static_cast<long double>(x11) * x2 * trigonometric_series::kSineThirteenth;

    return sum;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x008243c5, nfs::math::Sine_8243c5);
NFS_DIAGNOSTIC_CODE(0x008243c5, nfs::math::Sine_8243c5);

#endif
