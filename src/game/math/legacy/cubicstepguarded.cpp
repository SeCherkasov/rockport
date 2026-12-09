#if defined(__x86_64__)
#include "game/math/curves/curve_search.h"
#include "game/math/curves/native_curve_paths.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/camera/legacy/tcubic1d.h"
#include "game/math/precision_arithmetic.h"
#include "core/field.h"
#include <cmath>
#include <cstring>
namespace nfs::math { namespace {
template<class T> T& At(void* p,unsigned offset){return *reinterpret_cast<T*>(static_cast<unsigned char*>(p)+offset);}
inline short& Stage(void* p,unsigned offset){return At<short>(p,offset);}
inline unsigned ReadWord(const void* p,unsigned offset){unsigned word;std::memcpy(&word,static_cast<const char*>(p)+offset,4);return word;}
inline Calculation CurveFacing(void* self,const float* point,float parameter){return Facing_65a3e0(self,point,__builtin_bit_cast(unsigned,parameter));}
inline Calculation CurveProjection(void* self,const float* point,float parameter){return Project_65a370(self,point,__builtin_bit_cast(unsigned,parameter));}
} // namespace
void tCubic1D_Update(void* self, float step,
                                      float speed_limit, float accel_limit) {
    return WithPrecision([&]<class Real>() -> void {
    const auto round = [](Calculation value) { return RoundCalculation<Real>(value); };
    auto* const cubic = static_cast<::nfs::camera::tCubic1D*>(self);
    const int stage = Stage(self, 0x28);

    if (stage != 1) {
        if (stage != 2) {
            return;
        }

        const bool restart = Stage(self, 0x2a) == 0;
        ::nfs::StoreWord(self, 0x20, 0u);
        if (restart) {
            Stage(self, 0x28) = 1;
        }

        if (speed_limit > 0.0f) {
            ::nfs::math::tCubic1D_ClampDerivative(self, speed_limit);
        }

        // The travel and the sum of the two rates, both kept on the register
        // stack: the four coefficients are written from them without either
        // being rounded on the way.
        const auto travel = round(Calculation(cubic->field_8) - cubic->field_0);
        const auto rates = round(Calculation(cubic->field_c) + cubic->field_4);

        ::nfs::StoreWord(self, 0x1c, ReadWord(self, 0x00));
        ::nfs::StoreWord(self, 0x18, ReadWord(self, 0x04));
        cubic->field_10 = StoreCalculation32(round(rates - round(travel + travel)));
        cubic->field_14 = StoreCalculation32(round(
            round(round(travel * 3.0f) - cubic->field_c) -
            round(Calculation(cubic->field_4) + cubic->field_4)));

        if (accel_limit > 0.0f) {
            ::nfs::math::tCubic1D_ClampSecondDerivative(self, accel_limit);
        }
    }

    if (cubic->field_24 > 0.00001f) {
        cubic->field_20 = StoreCalculation32(round(
            round(Calculation(step) / cubic->field_24) + cubic->field_20));
    } else {
        ::nfs::StoreWord(self, 0x20, 0x3f800000u);
    }

    if (cubic->field_20 > 1.0f) {
        ::nfs::StoreWord(self, 0x20, 0x3f800000u);
        ::nfs::StoreWord(self, 0x00, ReadWord(self, 0x08));
        ::nfs::StoreWord(self, 0x04, ReadWord(self, 0x0c));
        Stage(self, 0x28) = 0;
    }

    const float where = cubic->field_20;
    const auto wide_cubic = round(Calculation(where) * cubic->field_10);

    cubic->field_0 = StoreCalculation32(round(
        round(round(round(round(wide_cubic + cubic->field_14) * where) + cubic->field_18) * where) +
        cubic->field_1c));

    cubic->field_4 = StoreCalculation32(round(
        round(round(round(wide_cubic * 3.0f) +
                    round(Calculation(cubic->field_14) + cubic->field_14)) * where) +
        cubic->field_18));
    });
}
} // namespace nfs::math
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/hook.h"
#include "core/field.h"
#include "core/original.h"
#include "game/camera/legacy/tcubic1d.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_THISCALL tCubic1D_ClampDerivative(void* self, float limit);
void NFS_THISCALL tCubic1D_ClampSecondDerivative(void* self, float limit);
}  // namespace nfs::math



// 0x006513C0, `ret 0xc` -- thiscall on the channel, three stack floats: the
// time step, a speed limit and an acceleration limit.  Four callers
// (0x004762D0, 0x0047D3C0, 0x00651720, 0x00651980).
//
// This is the near twin of 0x006519E0, restored in math/advance.cpp:
// one step of a cubic that carries a value and its rate from where they are to
// where they were asked to be.  The layout is the same channel --
//
//     +0x00 float  value now          +0x18 float  c1 (the starting rate)
//     +0x04 float  rate now           +0x1c float  c0 (the starting value)
//     +0x08 float  value wanted       +0x20 float  how far along, 0..1
//     +0x0c float  rate wanted        +0x24 float  how long the journey takes
//     +0x10 float  c3                 +0x28 short  stage
//     +0x14 float  c2                 +0x2a short  restart flag
//
// -- and the coefficients are the ordinary Hermite ones.  The twin is not a
// copy, though, and the three places the two differ are the whole reason this
// body is written out rather than pointed at the other one:
//
//   * the channel arrives in ecx here and as the first stack word there;
//   * the time advance is guarded.  0x006519E0 divides by +0x24 whatever it
//     holds; this one compares +0x24 against 1e-5 first (0x0065145C) and, when
//     the journey is not longer than that, drops the position straight at 1.0
//     rather than dividing by something near zero;
//   * the position is rounded before it is compared.  0x006519E0 keeps the
//     sum on the register stack (`fst` at 0x00651A7C) and compares the wide
//     copy; here it is `fstp DWORD PTR [ecx+0x20]` at 0x0065146D and then
//     `fld DWORD PTR [ecx+0x20]` at 0x00651475, so the comparison and
//     everything after it see the value rounded to float.
//
// Every `fst`/`fstp` of the original, and where the rounding went:
//
//   0x0065141D  fstp [ecx+0x10]   c3.  A plain store into a float field, and
//                                 the value is not carried on -- the tail
//                                 reads the field back, and the two limit
//                                 helpers may have rewritten it by then.  No
//                                 slot needed; the store itself rounds.
//   0x00651430  fstp [ecx+0x14]   c2, likewise.
//   0x0065146D  fstp [ecx+0x20]   the position.  Read back at 0x00651475, so
//                                 the field is the slot: everything below uses
//                                 `At<float>(self, 0x20)` afresh.
//   0x006514B0  fstp [ecx]        the value.  Not carried on.
//   0x006514C4  fstp [ecx+0x4]    the rate.  Not carried on.
//
// The one value the original does keep wide across two uses is `t * c3`
// (0x0065149E): it goes into the polynomial and, tripled, into the derivative
// without being written down in between.  It is `wide_cubic` below, and it is
// built with `Wide()` on the first operand -- naming a `long double` is not
// enough to keep GCC from spilling the product as `fstps`.
//
// Four comparisons, each read as its own mask-and-branch pair:
//
//   0x006513F2  test ah,0x41 ; jne     mask C3|C0, branch on zero: only
//       "above" leaves both clear and falls through to the call.  `speed_limit
//       > 0.0` -- false on a NaN, and the original does not call on one.
//   0x0065143F  the same, for `accel_limit > 0.0`.
//   0x0065145E  the same, for `duration > 1e-5`; a NaN duration takes the
//       else, which drops the position at 1.0.
//   0x00651480  the same, for `position > 1.0`.
//
// Both writes the original makes as plain words into fields it reads back as
// floats -- +0x1c and +0x18 from +0x00 and +0x04, and +0x00 and +0x04 from
// +0x08 and +0x0c in the finished branch -- go through `StoreWord`, which is a
// byte copy of the object rather than an access through a type.  The bits are
// the same bits; what changes is that the float loads below have to see them.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

inline short& Stage(void* self, unsigned offset) {
    return *reinterpret_cast<short*>(static_cast<unsigned char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

// A `mov` of the original: four bytes of a field it also reads as a float.
// Read through memcpy rather than through `At<unsigned>` so that the place
// never has two types -- `make types` is right to refuse that, and at -O3 GCC
// would be within its rights to move the load past the float store below.
inline unsigned ReadWord(const void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value,
                     static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

// 0x006512A0 and 0x006512F0, both `ret 0x4` -- thiscall on the channel, one
// float.  The first holds the peak slope of the cubic down to the limit it is
// given, the second the peak curvature; each rewrites the coefficients it
// reads.  Both addresses are replacements of ours by now, so the call is
// written `CodeAt`: what the original reached is whatever stands at the
// address, and our body stands in for it faithfully.
using LimitFn = void NFS_THISCALL(void*, float);

}  // namespace

void NFS_THISCALL tCubic1D_Update(void* self, float step,
                                      float speed_limit, float accel_limit) {
    auto* const cubic = static_cast<::nfs::camera::tCubic1D*>(self);
    const int stage = Stage(self, 0x28);

    if (stage != 1) {
        if (stage != 2) {
            return;
        }

        const bool restart = Stage(self, 0x2a) == 0;
        ::nfs::StoreWord(self, 0x20, 0u);
        if (restart) {
            Stage(self, 0x28) = 1;
        }

        if (speed_limit > Constant(NFS_AT(sharedFloatZero))) {
            ::nfs::Named<LimitFn>(&::nfs::math::tCubic1D_ClampDerivative)(self, speed_limit);
        }

        // The travel and the sum of the two rates, both kept on the register
        // stack: the four coefficients are written from them without either
        // being rounded on the way.
        const long double travel =
            Wide(cubic->field_8) - cubic->field_0;
        const long double rates =
            Wide(cubic->field_c) + cubic->field_4;

        ::nfs::StoreWord(self, 0x1c, ReadWord(self, 0x00));
        ::nfs::StoreWord(self, 0x18, ReadWord(self, 0x04));
        cubic->field_10 = static_cast<float>(rates - (travel + travel));
        cubic->field_14 = static_cast<float>(
            (travel * Constant(NFS_AT(sharedFloat3)) - cubic->field_c) -
            (Wide(cubic->field_4) + cubic->field_4));

        if (accel_limit > Constant(NFS_AT(sharedFloatZero))) {
            ::nfs::Named<LimitFn>(&::nfs::math::tCubic1D_ClampSecondDerivative)(self, accel_limit);
        }
    }

    if (cubic->field_24 > Constant(NFS_AT(sharedFloat1eMinus5))) {
        cubic->field_20 = static_cast<float>(
            Wide(step) / cubic->field_24 + cubic->field_20);
    } else {
        ::nfs::StoreWord(self, 0x20, 0x3f800000u);
    }

    if (cubic->field_20 > Constant(NFS_AT(sharedUnitAndBaseInterface))) {
        ::nfs::StoreWord(self, 0x20, 0x3f800000u);
        ::nfs::StoreWord(self, 0x00, ReadWord(self, 0x08));
        ::nfs::StoreWord(self, 0x04, ReadWord(self, 0x0c));
        Stage(self, 0x28) = 0;
    }

    const float where = cubic->field_20;
    const long double wide_cubic = Wide(where) * cubic->field_10;

    cubic->field_0 = static_cast<float>(
        ((wide_cubic + cubic->field_14) * where + cubic->field_18) *
            where +
        cubic->field_1c);

    cubic->field_4 = static_cast<float>(
        (wide_cubic * Constant(NFS_AT(sharedFloat3)) +
         (Wide(cubic->field_14) + cubic->field_14)) *
            where +
        cubic->field_18);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006513c0, nfs::math::tCubic1D_Update);
NFS_DIAGNOSTIC_CODE(0x006513c0, nfs::math::tCubic1D_Update);

#endif
