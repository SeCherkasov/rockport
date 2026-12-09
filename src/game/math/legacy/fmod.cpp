#if defined(__x86_64__)
#include "game/math/calculation.h"
#include "game/math/scalar/integer_conversion.h"
#include <cmath>
namespace nfs::math {
Calculation FMod_45dac0(float value, float span) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> Calculation {
        const Real scale = std::fabs(static_cast<Real>(span));
        const Real quotient = value / scale;
        Calculation whole = IntegerConversion::ToInt32(quotient);
        if (whole > quotient) whole = static_cast<Real>(whole - 1.0f);
        const Real fraction = static_cast<Real>(quotient - whole);
        return fraction * scale;
    });
}
}
#else
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// bFMod, the floating remainder of the animation and curve code.

namespace nfs::math {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

// 0x0045DAC0, 51 bytes. bFMod. The quotient of value by |span| stays wide;
// its truncation (_ftol, low word only) comes back through `fild`, and
// when that whole number is above the quotient (mask 0x41: only strictly
// greater and ordered) it drops by 1.0 (0x0089096C). The answer is the
// fraction left, times |span|, wide in st(0). Cdecl, bare `ret`.
long double FMod_45dac0(float value, float span) {
    const long double scale = __builtin_fabsl(span);
    const long double quotient = value / scale;
    long double whole = ::nfs::math::IntegerConversion::ToInt32(quotient);
    if (whole > quotient) {
        whole -= NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    }
    return (quotient - whole) * scale;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0045dac0, nfs::math::FMod_45dac0);
NFS_DIAGNOSTIC_CODE(0x0045dac0, nfs::math::FMod_45dac0);
NFS_BIND_CODE(0x005c81b0, nfs::math::FMod_45dac0);
NFS_DIAGNOSTIC_CODE(0x005c81b0, nfs::math::FMod_45dac0);

#endif
