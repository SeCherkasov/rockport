#include "game/math/curves/curve_operands.h"
#if defined(__x86_64__)
#define NFS_CURVE_REAL Real
#else
#define NFS_CURVE_REAL ::nfs::math::Calculation
#endif
#include "game/math/calculation.h"
#include "game/math/curves/native_curve_paths.h"
#include "game/math/vectors/vector_arithmetic.h"
#if defined(__x86_64__)
#define NFS_CURVE_ACCUMULATE ::nfs::math::AccumulateNativePath
#else
#define NFS_CURVE_ACCUMULATE ::nfs::CodeAt<SpreadFn>(0x00659ce0u)
#endif
#if defined(__x86_64__)
#define NFS_CURVE_OUTPUT float*
#else
#define NFS_CURVE_OUTPUT unsigned
#endif
#include <cstdint>
#include "game/math/calculation.h"
#if !defined(__x86_64__)
#include "core/original_data/shared/shared_numeric_constants.h"
#endif
#if !defined(__x86_64__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#endif
#if !defined(__x86_64__)
#include "core/original_data/shared/early_shared_numeric_operands.h"
#endif
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/opaque.h"
#include "core/original.h"
#if !defined(__x86_64__)
#include "core/original_data/shared/objects.h"
#endif

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// SplitAndCurve, zMisc.obj.

namespace nfs::math {
namespace {
inline float Constant(std::uintptr_t address) {
    return *::nfs::OpaqueAt<const float>(address);
}

inline ::nfs::math::Calculation Wide(float value) { return value; }

using SpreadFn = void NFS_THISCALL(void*, unsigned, float, float, float, float,
                                   float);

}  // namespace

// 0x00659DB0. A number split into its floor and the four weights of the cubic
// that goes with what is left over.
//
// The four are the halves of 2t^2 - t^3 - t, 3t^3 - 5t^2 + 2, 4t^2 - 3t^3 + t
// and t^3 - t^2, in that order. Nothing here is written out to a float on the
// way -- every power stays on the register stack until the weight it belongs
// to is stored -- so the whole chain is at full width.
void NFS_THISCALL SplitAndCurve_659db0(void* self, NFS_CURVE_OUTPUT tag, float value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    const int truncated = static_cast<int>(value);
    float whole = static_cast<float>(truncated);
    if (static_cast<Calculation>(truncated) > value) {
        whole = static_cast<float>(Wide(whole) - ::nfs::math::CurveOperands::One());
    }

    const NFS_CURVE_REAL part = Wide(value) - whole;
    const NFS_CURVE_REAL squared = part * part;
    const NFS_CURVE_REAL cubed = squared * part;
    const NFS_CURVE_REAL thrice = ::nfs::math::CurveOperands::Three() * cubed;

    const float first = static_cast<float>(
        (((squared + squared) - cubed) - part) * ::nfs::math::CurveOperands::Half());
    const float second = static_cast<float>(
        ((thrice - squared * ::nfs::math::CurveOperands::Five()) + ::nfs::math::CurveOperands::Two()) *
        ::nfs::math::CurveOperands::Half());
    const float third = static_cast<float>(
        ((squared * ::nfs::math::CurveOperands::Four() - thrice) + part) *
        ::nfs::math::CurveOperands::Half());
    const float fourth =
        static_cast<float>((cubed - squared) * ::nfs::math::CurveOperands::Half());

    NFS_CURVE_ACCUMULATE(self, tag, whole, first, second, third,
                                         fourth);

#if defined(__x86_64__)
    });
#endif
}

}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x00659db0, nfs::math::SplitAndCurve_659db0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00659db0, nfs::math::SplitAndCurve_659db0);
#endif
