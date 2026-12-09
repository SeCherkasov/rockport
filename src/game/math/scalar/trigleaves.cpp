#if defined(__x86_64__)
#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/turn_units.h"
namespace nfs::math {

// 0x00401090. Cosine of the argument, taken straight off the frame.
Calculation CosineDirect(float angle) {
    return ::nfs::Cosine(angle);
}

// 0x004010C0. Sine of the argument.
Calculation SineDirect(float angle) {
    return ::nfs::Sine(angle);
}

// 0x00401250 and 0x00401C60. The argument is a whole turn rather than an
// angle: ds:0x00890510 holds 2*pi, and the multiply happens before the sine
// with both operands wide.
Calculation SineOfTurns(float turns) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return ::nfs::Sine(turns * static_cast<Real>(turnUnits.radiansPerTurn));
    });
}

// 0x00401260 and 0x00401C80. The same for the cosine.
Calculation CosineOfTurns(float turns) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return ::nfs::Cosine(turns * static_cast<Real>(turnUnits.radiansPerTurn));
    });
}

// 0x00401C70. Sine again, with the multiply by ds:0x0089096C -- which is 1.0f.
Calculation SineOfScaledRadians(float angle) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return ::nfs::Sine(angle * static_cast<Real>(1.0f));
    });
}

// 0x00401C90. The cosine of the same.
Calculation CosineOfScaledRadians(float angle) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return ::nfs::Cosine(angle * static_cast<Real>(1.0f));
    });
}

// 0x00401210. The value a pointer names, left wide on the register stack: the
// original loads it with `fld` and returns without storing it back.
Calculation LoadThrough(const float* value) {
    return *value;
}

// 0x00401A80. The straight interpolation, and the order of the operands is the
// original's: the span is taken first, scaled, and the low end added back, so
// the answer at t = 0 is the low end exactly.
Calculation Interpolate(float low, float high, float amount) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return (high - static_cast<Real>(low)) * amount + low;
    });
}

// 0x004016F0 and 0x004019C0. The identity of a quaternion: three zeroes and
// the scalar part at +0x0C set to one. MSVC holds the zero in a register and
// writes the fields from the far end back, which is why the constant word is
// last here as well.
void MakeIdentityQuaternion(float* quaternion) {
    unsigned* const cell = reinterpret_cast<unsigned*>(quaternion);
    cell[2] = 0u;
    cell[1] = 0u;
    cell[0] = 0u;
    cell[3] = 0x3f800000u;
}

// 0x004017E0. Three components added into the first argument. The original
// takes the first sum as `left + right` and the two after it as
// `right + left`; the sums are stored narrow by `fstp`, so each cell is
// rounded before the next is read.
void AccumulateInto3(float* left, const float* right) {
    WithPrecision([&]<class Real>() -> void {
        left[0] = static_cast<float>(left[0] + static_cast<Real>(right[0]));
        left[1] = static_cast<float>(right[1] + static_cast<Real>(left[1]));
        left[2] = static_cast<float>(right[2] + static_cast<Real>(left[2]));
    });
}

// 0x00401BE0. Four components scaled in place, each product rounded on its way
// back into the cell.
void ScaleInPlace4(float* values, float amount) {
    WithPrecision([&]<class Real>() -> void {
        values[0] = static_cast<float>(amount * static_cast<Real>(values[0]));
        values[1] = static_cast<float>(amount * static_cast<Real>(values[1]));
        values[2] = static_cast<float>(amount * static_cast<Real>(values[2]));
        values[3] = static_cast<float>(amount * static_cast<Real>(values[3]));
    });
}

}  // namespace nfs::math


#else
#include "game/math/scalar/turn_units.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"

// The trigonometric leaves and the smallest of the vector helpers: bodies of
// three to a dozen instructions that the image carries in several copies each,
// all of them at the very bottom of `.text` where MSVC put the inline math
// header it compiled once per translation unit.
//
// Two things about them have to be written deliberately rather than by taste.
//
// The first is the width of the answer. `fsin`, `fcos` and every `fadd` or
// `fmul` before the `ret` leave a value on the register stack that was never
// rounded, so the answer is eighty bits wide and the declaration says
// `long double`. Naming these `float` asks GCC for an `fstps`/`flds` pair the
// original never wrote, and the callers -- which subtract and compare without
// rounding -- see a different number. See `make width`.
//
// The second is the multiply by one. 0x00401C70 and 0x00401C90 read
// ds:0x0089096C, which holds 1.0f, and multiply by it before the sine. The
// product is the same value, so the answer is bit-identical to the plain sine
// two entries above; the multiply is still written here, because the question
// `make polarity` asks is what expression the body computes, not what it
// happens to equal.

namespace nfs::math {
namespace {

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace

// 0x00401090. Cosine of the argument, taken straight off the frame.
long double CosineDirect(float angle) {
    return ::nfs::Cosine(angle);
}

// 0x004010C0. Sine of the argument.
long double SineDirect(float angle) {
    return ::nfs::Sine(angle);
}

// 0x00401250 and 0x00401C60. The argument is a whole turn rather than an
// angle: ds:0x00890510 holds 2*pi, and the multiply happens before the sine
// with both operands wide.
long double SineOfTurns(float turns) {
    return ::nfs::Sine(turns * static_cast<long double>(turnUnits.radiansPerTurn));
}

// 0x00401260 and 0x00401C80. The same for the cosine.
long double CosineOfTurns(float turns) {
    return ::nfs::Cosine(turns * static_cast<long double>(turnUnits.radiansPerTurn));
}

// 0x00401C70. Sine again, with the multiply by ds:0x0089096C -- which is 1.0f.
long double SineOfScaledRadians(float angle) {
    return ::nfs::Sine(angle * static_cast<long double>(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))));
}

// 0x00401C90. The cosine of the same.
long double CosineOfScaledRadians(float angle) {
    return ::nfs::Cosine(angle * static_cast<long double>(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))));
}

// 0x00401210. The value a pointer names, left wide on the register stack: the
// original loads it with `fld` and returns without storing it back.
long double LoadThrough(const float* value) {
    return *value;
}

// 0x00401A80. The straight interpolation, and the order of the operands is the
// original's: the span is taken first, scaled, and the low end added back, so
// the answer at t = 0 is the low end exactly.
long double Interpolate(float low, float high, float amount) {
    return (high - static_cast<long double>(low)) * amount + low;
}

// 0x004016F0 and 0x004019C0. The identity of a quaternion: three zeroes and
// the scalar part at +0x0C set to one. MSVC holds the zero in a register and
// writes the fields from the far end back, which is why the constant word is
// last here as well.
void MakeIdentityQuaternion(float* quaternion) {
    unsigned* const cell = reinterpret_cast<unsigned*>(quaternion);
    cell[2] = 0u;
    cell[1] = 0u;
    cell[0] = 0u;
    cell[3] = 0x3f800000u;
}

// 0x004017E0. Three components added into the first argument. The original
// takes the first sum as `left + right` and the two after it as
// `right + left`; the sums are stored narrow by `fstp`, so each cell is
// rounded before the next is read.
void AccumulateInto3(float* left, const float* right) {
    left[0] = static_cast<float>(left[0] + static_cast<long double>(right[0]));
    left[1] = static_cast<float>(right[1] + static_cast<long double>(left[1]));
    left[2] = static_cast<float>(right[2] + static_cast<long double>(left[2]));
}

// 0x00401BE0. Four components scaled in place, each product rounded on its way
// back into the cell.
void ScaleInPlace4(float* values, float amount) {
    values[0] = static_cast<float>(amount * static_cast<long double>(values[0]));
    values[1] = static_cast<float>(amount * static_cast<long double>(values[1]));
    values[2] = static_cast<float>(amount * static_cast<long double>(values[2]));
    values[3] = static_cast<float>(amount * static_cast<long double>(values[3]));
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00401090, nfs::math::CosineDirect);
NFS_DIAGNOSTIC_CODE(0x00401090, nfs::math::CosineDirect);
NFS_BIND_CODE(0x004010c0, nfs::math::SineDirect);
NFS_DIAGNOSTIC_CODE(0x004010c0, nfs::math::SineDirect);
NFS_BIND_CODE(0x00401250, nfs::math::SineOfTurns);
NFS_DIAGNOSTIC_CODE(0x00401250, nfs::math::SineOfTurns);
NFS_BIND_CODE(0x00401c60, nfs::math::SineOfTurns);
NFS_DIAGNOSTIC_CODE(0x00401c60, nfs::math::SineOfTurns);
NFS_BIND_CODE(0x00401260, nfs::math::CosineOfTurns);
NFS_DIAGNOSTIC_CODE(0x00401260, nfs::math::CosineOfTurns);
NFS_BIND_CODE(0x00401c80, nfs::math::CosineOfTurns);
NFS_DIAGNOSTIC_CODE(0x00401c80, nfs::math::CosineOfTurns);
NFS_BIND_CODE(0x00401c70, nfs::math::SineOfScaledRadians);
NFS_DIAGNOSTIC_CODE(0x00401c70, nfs::math::SineOfScaledRadians);
NFS_BIND_CODE(0x00401c90, nfs::math::CosineOfScaledRadians);
NFS_DIAGNOSTIC_CODE(0x00401c90, nfs::math::CosineOfScaledRadians);
NFS_BIND_CODE(0x00401210, nfs::math::LoadThrough);
NFS_DIAGNOSTIC_CODE(0x00401210, nfs::math::LoadThrough);
NFS_BIND_CODE(0x005acf50, nfs::math::LoadThrough);
NFS_DIAGNOSTIC_CODE(0x005acf50, nfs::math::LoadThrough);  // близнец, make twins
NFS_BIND_CODE(0x00401a80, nfs::math::Interpolate);
NFS_DIAGNOSTIC_CODE(0x00401a80, nfs::math::Interpolate);
NFS_BIND_CODE(0x004016f0, nfs::math::MakeIdentityQuaternion);
NFS_DIAGNOSTIC_CODE(0x004016f0, nfs::math::MakeIdentityQuaternion);
NFS_BIND_CODE(0x004019c0, nfs::math::MakeIdentityQuaternion);
NFS_DIAGNOSTIC_CODE(0x004019c0, nfs::math::MakeIdentityQuaternion);
NFS_BIND_CODE(0x004017e0, nfs::math::AccumulateInto3);
NFS_DIAGNOSTIC_CODE(0x004017e0, nfs::math::AccumulateInto3);
NFS_BIND_CODE(0x00401be0, nfs::math::ScaleInPlace4);
NFS_DIAGNOSTIC_CODE(0x00401be0, nfs::math::ScaleInPlace4);

#endif
