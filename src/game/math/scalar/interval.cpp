#if defined(__x86_64__)
#include "game/math/scalar/interval.h"
#include "game/math/calculation.h"
#include "game/math/scalar/near_zero.h"
namespace nfs::math {
float ScalarInterval::ClampedPosition(float value) const {
    float low = lower;
    return PositionArguments(value, low, upper);
}
float ScalarInterval::PositionArguments(const float& value, float& low, const float& high) {
    return WithPrecision([&]<class Real>() -> float {
        const Real span = Real(high) - low;
        if (!(span > nearZeroThreshold)) return 0.0f;
        volatile float position = static_cast<float>((Real(value) - low) / span);
        low = position;
        if (!(low < 1.0f)) return 1.0f;
        return 0.0f > low ? 0.0f : low;
    });
}
}

#else
#include "game/math/scalar/interval.h"
#include "game/math/scalar/near_zero.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"

namespace nfs::math {

float ScalarInterval::ClampedPosition(float value) const {
    float low = lower;
    float high = upper;
    return PositionArguments(value, low, high);
}

float ScalarInterval::PositionArguments(const float& value, float& low,
                                        const float& high) {
    float result;
    // Original 0x00401AE0..0x00401B43: high is loaded before low, the
    // quotient overwrites the incoming low word, and each clamp reads that
    // rounded word. Preserve both status-word gates and the two-slot peak.
    asm volatile(
        "flds %[high]\n\t"
        "fsubs %[low]\n\t"
        "fcoms %[epsilon]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne 3f\n\t"
        "flds %[value]\n\t"
        "fsubs %[low]\n\t"
        "fdiv %%st(1), %%st\n\t"
        "fstps %[low]\n\t"
        "fstp %%st(0)\n\t"
        "flds %[low]\n\t"
        "fcomps %[one]\n\t"
        "fnstsw %%ax\n\t"
        "testb $5, %%ah\n\t"
        "jp 2f\n\t"
        "flds %[low]\n\t"
        "flds %[zero]\n\t"
        "fcomps %[low]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne 4f\n\t"
        "fstp %%st(0)\n\t"
        "flds %[zero]\n\t"
        "jmp 4f\n\t"
        "2: flds %[one]\n\t"
        "jmp 4f\n\t"
        "3: fstp %%st(0)\n\t"
        "flds %[zero]\n\t"
        "4:"
        : "=t"(result), [low] "+m"(low)
        : [value] "m"(value), [high] "m"(high),
          [epsilon] "m"(nearZeroThreshold),
          [one] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedUnitAndBaseInterface))),
          [zero] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedFloatZero)))
        : "eax", "st(1)", "cc", "memory");
    return result;
}

}  // namespace nfs::math

#endif
