#include "game/math/legacy/gaussian.h"
#include "game/math/legacy/rawmath.h"
#if defined(__x86_64__)
#include <cmath>
#endif

namespace nfs::math {
namespace {
Calculation Logarithm(Calculation value) {
#if defined(__x86_64__)
    return std::log(value);
#else
    Calculation result;
    asm("fldln2\n\tfxch %%st(1)\n\tfyl2x" : "=t"(result) : "0"(value));
    return result;
#endif
}
template<class Real> Real Uniform(int (*next)()) {
    // Stored source operand at 0x008957C0, retained as binary32.
    return static_cast<Real>(next()) * Real{0x1.0002p-14f} - Real{1.0f};
}
}
Calculation GaussianSample(float& saved, unsigned char& available, int (*next)()) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> Calculation {
        if (available != 0) {
            available = 0;
            return saved;
        }
        float first, second;
        Real sum;
        for (;;) {
            volatile float firstSlot = Uniform<Real>(next);
            first = firstSlot;
            const Real wide = Uniform<Real>(next);
            volatile float secondSlot = wide;
            second = secondSlot;
            // The second operand is squared as wide times its stored binary32.
            sum = wide * second + static_cast<Real>(first) * first;
            if (!(sum >= 1.0f)) break;
        }
        const Real quotient = static_cast<Real>(Logarithm(sum) / sum);
        volatile float factor = quotient * Real{-2.0f};
        const Real root = SquareRootRaw(factor);
        available = 1;
        saved = static_cast<float>(static_cast<Real>(second) * root);
        return root * first;
    });
}
Calculation GaussianJitter(float value, float spread, Calculation deviate) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> Calculation {
        const Real scale = static_cast<Real>(value) * spread;
        const Real offset = static_cast<Real>(deviate * scale);
        return offset + static_cast<Real>(value);
    });
}
} // namespace nfs::math
