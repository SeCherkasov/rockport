#include "game/math/vectors/vector_products.h"
#include "game/math/vectors/vector_normalization.h"

namespace nfs::math {
namespace {
using Word = unsigned __attribute__((may_alias));

const volatile float* Read(const float* const& pointer) {
    return static_cast<const float* const volatile&>(pointer);
}
float* Read(float* const& pointer) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Calculation;
#endif

    return static_cast<float* const volatile&>(pointer);

#if defined(__x86_64__)
    });
#endif
}
unsigned RoundWord(VectorScalar value) {
    volatile float rounded = static_cast<float>(value);
    return __builtin_bit_cast(unsigned, static_cast<float>(rounded));
}
}

void VectorProducts::Cross(const float* first, const float* second, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Calculation;
#endif

    CrossArguments(first, second, result);

#if defined(__x86_64__)
    });
#endif
}
float* VectorProducts::UnitCross(const float* first, const float* second, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Calculation;
#endif

    return VectorNormalization::GatedInPlace(CrossArguments(first, second, result));

#if defined(__x86_64__)
    });
#endif
}
float* VectorProducts::UnitDifference(const float* first, const float* second, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Calculation;
#endif

    return VectorNormalization::GatedInPlace(DifferenceArguments(first, second, result));

#if defined(__x86_64__)
    });
#endif
}

float* VectorProducts::CrossArguments(const float* const& first,
                                     const float* const& second, float* const& result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Calculation;
#endif

    const volatile float* const b = Read(second);
    const volatile float* const a = Read(first);
    const Real bx = b[2];
    const Real ay = a[1];
    const Real by = b[1];
    const Real az = a[2];
    const unsigned x = RoundWord(bx * ay - by * az);
    const Real b0 = b[0];
    const Real a2 = a[2];
    const Real a0 = a[0];
    const Real b2 = b[2];
    const unsigned y = RoundWord(b0 * a2 - a0 * b2);
    const Real a0Again = a[0];
    const Real b1Again = b[1];
    const Real b0Again = b[0];
    const Real a1Again = a[1];
    const Real left = a0Again * b1Again;
    const Real right = b0Again * a1Again;
    float* const destination = Read(result);
    auto* const output = reinterpret_cast<volatile Word*>(destination);
    output[0] = x;
    const Real z = left - right;
    output[1] = y;
    output[2] = RoundWord(z);
    return destination;

#if defined(__x86_64__)
    });
#endif
}

float* VectorProducts::DifferenceArguments(const float* const& first,
                                          const float* const& second, float* const& result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Calculation;
#endif

    const volatile float* const b = Read(second);
    const Real b0 = b[0];
    const volatile float* const a = Read(first);
    const Real a0 = a[0];
    const Real x = b0 - a0;
    float* const destination = Read(result);
    auto* const output = reinterpret_cast<volatile Word*>(destination);
    output[0] = RoundWord(x);
    const Real b1 = b[1];
    const Real a1 = a[1];
    output[1] = RoundWord(b1 - a1);
    const Real b2 = b[2];
    const Real a2 = a[2];
    output[2] = RoundWord(b2 - a2);
    return destination;

#if defined(__x86_64__)
    });
#endif
}
}  // namespace nfs::math
