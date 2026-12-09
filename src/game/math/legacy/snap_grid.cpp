#include "game/math/legacy/snap_grid.h"
#include "game/math/scalar/integer_conversion.h"

namespace nfs::math {
// 0x006548C0. FILD loads int32 exactly even in PC24; ordinary arithmetic
// rounds to Real, while each FST keeps its separate binary32 memory value.
Calculation SnapGrid(int count, float scale) {
    return WithPrecision([&]<class Real>() -> Calculation {
        const Real scaledCount = static_cast<Real>(static_cast<Calculation>(count) * 0x1.0624dep-12f);
        const Real quotientWide = scaledCount / static_cast<Real>(scale);
        volatile float quotient = static_cast<float>(quotientWide);
        Calculation whole = IntegerConversion::ToInt32(quotientWide);
        volatile float wholeRounded = static_cast<float>(whole);
        if (whole > quotient) {
            whole = static_cast<Real>(whole - 1.0f);
            wholeRounded = static_cast<float>(whole);
        }
        const Calculation picked =
            !(static_cast<Real>(quotient) - wholeRounded >= 0.5f)
                ? whole : static_cast<Real>(wholeRounded + Real{1.0f});
        const Real scaled = static_cast<Real>(picked * scale);
        const Real productWide = scaled * Real{4000.0f};
        volatile float product = static_cast<float>(productWide);
        Calculation answer = IntegerConversion::ToInt32(productWide);
        if (answer < product) answer = static_cast<Real>(answer + 1.0f);
        return static_cast<Real>(answer * 0x1.0624dep-12f);
    });
}
int SnappedGridCount(int count, float scale) {
    return WithPrecision([&]<class Real>() -> int {
        const Real scaled = static_cast<Real>(SnapGrid(count, scale) * 4000.0f);
        return IntegerConversion::ToInt32(scaled + Real{0.5f});
    });
}
} // namespace nfs::math
