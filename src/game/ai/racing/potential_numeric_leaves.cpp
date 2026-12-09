#include "game/ai/racing/potential_numeric_leaves.h"
#include "game/ai/racing/potential_arithmetic.h"
namespace nfs::ai {
namespace {
const volatile float& Field(const void* p, unsigned offset) {
    return *reinterpret_cast<const volatile float*>(static_cast<const unsigned char*>(p) + offset);
}
} // namespace
// 0x0066BC10 keeps the optional product and the final addition in ST0.
math::Calculation PotentialNosFirst(const void* base, const void* step) {
#if defined(__i386__)
    const volatile float one = 1, quarter = 0.25f;
    long double result;
    if (step != nullptr) {
        asm volatile(
            "flds %[source]; flds %[step]; fmuls %[quarter]; fadds %[one]; fmulp %%st,%%st(1); fadds %[one]"
            : "=t"(result)
            : [source] "m"(Field(base, 4)), [step] "m"(Field(step, 0x14)), [quarter] "m"(quarter),
              [one] "m"(one)
            : "st(1)", "memory");
    } else {
        asm volatile("flds %[source]; fadds %[one]"
                     : "=t"(result)
                     : [source] "m"(Field(base, 4)), [one] "m"(one)
                     : "memory");
    }
    return result;
#else
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        using A = potential_detail::Arithmetic<Real>;
        auto value = A::Load(Field(base, 4));
        if (step != nullptr) {
            const auto factor = A::AddMemory(A::MultiplyMemory(A::Load(Field(step, 0x14)), 0.25f), 1);
            value = A::Multiply(value, factor);
        }
        return A::AddMemory(value, 1);
    });
#endif
}
// 0x0066BC40 keeps the reduction wide until the caller's maximum store.
math::Calculation PotentialNosSecond(const void* base, const void* step) {
#if defined(__i386__)
    const volatile float quarter = 0.25f;
    long double result;
    if (step != nullptr) {
        asm volatile("flds %[source]; fld %%st(0); fmuls %[step]; fmuls %[quarter]; .byte 0xde,0xe9"
                     : "=t"(result)
                     : [source] "m"(Field(base, 0x10)), [step] "m"(Field(step, 0x14)), [quarter] "m"(quarter)
                     : "st(1)", "memory");
    } else {
        asm volatile("flds %[source]" : "=t"(result) : [source] "m"(Field(base, 0x10)) : "memory");
    }
    return result;
#else
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        using A = potential_detail::Arithmetic<Real>;
        const auto value = A::Load(Field(base, 0x10));
        return step != nullptr
                   ? A::Subtract(value, A::MultiplyMemory(A::MultiplyMemory(value, Field(step, 0x14)), 0.25f))
                   : value;
    });
#endif
}
// 0x0066BAE0, called after the part's ST0 is narrowed into its argument slot.
math::Calculation PotentialScaledPartLoad(const void* base, float value) {
#if defined(__i386__)
    const volatile float scale = 2000;
    long double result;
    asm volatile("flds %[value]; fmuls %[source]; fmuls %[scale]"
                 : "=t"(result)
                 : [value] "m"(value), [source] "m"(Field(base, 0x68)), [scale] "m"(scale)
                 : "memory");
    return result;
#else
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        using A = potential_detail::Arithmetic<Real>;
        return A::MultiplyMemory(A::MultiplyMemory(A::Load(value), Field(base, 0x68)), 2000);
    });
#endif
}
} // namespace nfs::ai
