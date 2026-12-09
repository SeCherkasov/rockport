#if defined(__x86_64__)
#include "game/math/curves/curve_search.h"
#include "game/math/curves/native_curve_paths.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/camera/legacy/tcubic1d.h"
#include "core/field.h"
#include <cmath>
#include <cstring>
namespace nfs::math { namespace {
template<class T> T& At(void* p,unsigned offset){return *reinterpret_cast<T*>(static_cast<unsigned char*>(p)+offset);}
template<class Real> Real Wide(float value){return value;}
inline short& Stage(void* p,unsigned offset){return At<short>(p,offset);}
inline unsigned ReadWord(const void* p,unsigned offset){unsigned word;std::memcpy(&word,static_cast<const char*>(p)+offset,4);return word;}
inline Calculation CurveFacing(void* self,const float* point,float parameter){return Facing_65a3e0(self,point,__builtin_bit_cast(unsigned,parameter));}
inline Calculation CurveProjection(void* self,const float* point,float parameter){return Project_65a370(self,point,__builtin_bit_cast(unsigned,parameter));}
} // namespace
void Advance_6519e0(void* state, float step, float speed_limit,
                    float accel_limit) {
    return WithPrecision([&]<class Real>() -> void {
    const int stage = *reinterpret_cast<const short*>(
        static_cast<const unsigned char*>(state) + 0x28);

    if (stage != 1) {
        if (stage != 2) {
            return;
        }

        const bool restart = *reinterpret_cast<const short*>(
                                 static_cast<const unsigned char*>(state) + 0x2a) == 0;
        At<float>(state, 0x20) = 0.0f;
        if (restart) {
            *reinterpret_cast<short*>(static_cast<unsigned char*>(state) + 0x28) = 1;
        }

        if (speed_limit > 0.0f) {
            ::nfs::math::tCubic1D_ClampDerivative(state, speed_limit);
        }

        // The travel and the sum of the two rates, both kept on the register
        // stack: the four coefficients below are all written from them without
        // either being rounded on the way.
        const Real travel = Wide<Real>(At<float>(state, 0x08)) - At<float>(state, 0x00);
        const Real rates = Wide<Real>(At<float>(state, 0x0c)) + At<float>(state, 0x04);

        // Both are plain word copies in the original, but both are read back
        // as floats further down the same body -- so they are written here as
        // the floats they are, which lays down the same four bytes without
        // giving the compiler two types for one place.
        At<float>(state, 0x1c) = At<float>(state, 0x00);
        At<float>(state, 0x18) = At<float>(state, 0x04);
        At<float>(state, 0x10) = static_cast<float>(rates - (travel + travel));
        At<float>(state, 0x14) = static_cast<float>(
            (travel * 3.0f - At<float>(state, 0x0c)) -
            (Wide<Real>(At<float>(state, 0x04)) + At<float>(state, 0x04)));

        if (accel_limit > 0.0f) {
            ::nfs::math::tCubic1D_ClampSecondDerivative(state, accel_limit);
        }
    }

    // The place along the journey is compared before it is rounded, and read
    // back afterwards from what was written.
    const Real reached =
        Wide<Real>(step) / At<float>(state, 0x24) + At<float>(state, 0x20);
    At<float>(state, 0x20) = static_cast<float>(reached);
    if (reached > 1.0f) {
        At<float>(state, 0x20) = 1.0f;
        At<float>(state, 0x00) = At<float>(state, 0x08);
        At<float>(state, 0x04) = At<float>(state, 0x0c);
        *reinterpret_cast<short*>(static_cast<unsigned char*>(state) + 0x28) = 0;
    }

    const float where = At<float>(state, 0x20);
    const Real cubic = Wide<Real>(where) * At<float>(state, 0x10);

    At<float>(state, 0x00) = static_cast<float>(
        ((cubic + At<float>(state, 0x14)) * where + At<float>(state, 0x18)) *
            where +
        At<float>(state, 0x1c));

    At<float>(state, 0x04) = static_cast<float>(
        (cubic * 3.0f +
         (Wide<Real>(At<float>(state, 0x14)) + At<float>(state, 0x14))) *
            where +
        At<float>(state, 0x18));
    });
}
} // namespace nfs::math
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_THISCALL tCubic1D_ClampDerivative(void* self, float limit);
void NFS_THISCALL tCubic1D_ClampSecondDerivative(void* self, float limit);
}  // namespace nfs::math



namespace nfs::math {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *::nfs::OpaqueAt<const float>(address);
}
inline long double Wide(float value) { return value; }

using LimitFn = void NFS_THISCALL(void*, float);

}  // namespace

// 0x006519E0. One step of the cubic.
//
// The state at +0x00 and +0x04 is where the value and its rate are now; +0x08
// and +0x0C are where they are asked to be, and +0x24 is how long the whole
// journey takes. The word at +0x28 says what stage this is: two means the
// coefficients still have to be laid down, one means they are already there,
// and anything else means there is nothing to do.
//
// The coefficients are the ordinary Hermite ones -- the difference doubled and
// tripled against the two rates -- and they are laid down before the two
// limits are applied, because both limits are read off them.
void Advance_6519e0(void* state, float step, float speed_limit,
                    float accel_limit) {
    const int stage = *reinterpret_cast<const short*>(
        static_cast<const unsigned char*>(state) + 0x28);

    if (stage != 1) {
        if (stage != 2) {
            return;
        }

        const bool restart = *reinterpret_cast<const short*>(
                                 static_cast<const unsigned char*>(state) + 0x2a) == 0;
        At<float>(state, 0x20) = 0.0f;
        if (restart) {
            *reinterpret_cast<short*>(static_cast<unsigned char*>(state) + 0x28) = 1;
        }

        if (speed_limit > Constant(NFS_AT_INT(sharedFloatZero))) {
            ::nfs::Named<LimitFn>(&::nfs::math::tCubic1D_ClampDerivative)(state, speed_limit);
        }

        // The travel and the sum of the two rates, both kept on the register
        // stack: the four coefficients below are all written from them without
        // either being rounded on the way.
        const long double travel = Wide(At<float>(state, 0x08)) - At<float>(state, 0x00);
        const long double rates = Wide(At<float>(state, 0x0c)) + At<float>(state, 0x04);

        // Both are plain word copies in the original, but both are read back
        // as floats further down the same body -- so they are written here as
        // the floats they are, which lays down the same four bytes without
        // giving the compiler two types for one place.
        At<float>(state, 0x1c) = At<float>(state, 0x00);
        At<float>(state, 0x18) = At<float>(state, 0x04);
        At<float>(state, 0x10) = static_cast<float>(rates - (travel + travel));
        At<float>(state, 0x14) = static_cast<float>(
            (travel * Constant(NFS_AT_INT(sharedFloat3)) - At<float>(state, 0x0c)) -
            (Wide(At<float>(state, 0x04)) + At<float>(state, 0x04)));

        if (accel_limit > Constant(NFS_AT_INT(sharedFloatZero))) {
            ::nfs::Named<LimitFn>(&::nfs::math::tCubic1D_ClampSecondDerivative)(state, accel_limit);
        }
    }

    // The place along the journey is compared before it is rounded, and read
    // back afterwards from what was written.
    const long double reached =
        Wide(step) / At<float>(state, 0x24) + At<float>(state, 0x20);
    At<float>(state, 0x20) = static_cast<float>(reached);
    if (reached > Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) {
        At<float>(state, 0x20) = 1.0f;
        At<float>(state, 0x00) = At<float>(state, 0x08);
        At<float>(state, 0x04) = At<float>(state, 0x0c);
        *reinterpret_cast<short*>(static_cast<unsigned char*>(state) + 0x28) = 0;
    }

    const float where = At<float>(state, 0x20);
    const long double cubic = Wide(where) * At<float>(state, 0x10);

    At<float>(state, 0x00) = static_cast<float>(
        ((cubic + At<float>(state, 0x14)) * where + At<float>(state, 0x18)) *
            where +
        At<float>(state, 0x1c));

    At<float>(state, 0x04) = static_cast<float>(
        (cubic * Constant(NFS_AT_INT(sharedFloat3)) +
         (Wide(At<float>(state, 0x14)) + At<float>(state, 0x14))) *
            where +
        At<float>(state, 0x18));
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006519e0, nfs::math::Advance_6519e0);
NFS_DIAGNOSTIC_CODE(0x006519e0, nfs::math::Advance_6519e0);

#endif
