#if defined(__x86_64__)
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <emmintrin.h>
namespace nfs::math {
long long IntegerConversion::ToInt64(Calculation value) {
    // 0x007C4B80 first stores a float, then rounds to int64 and corrects its
    // fractional remainder. For a binary64 input that correction always
    // equals truncation: a nonzero rounded integer has no remainder small
    // enough to underflow the float test. Keep the float conversion only for
    // its overflow/underflow/inexact effects; CVTTSD2SI supplies the result.
    __m128d input = _mm_set_sd(value);
    __m128 narrowed = _mm_cvtsd_ss(_mm_setzero_ps(), input);
    // Keep the exceptional conversion executed before the integer operation,
    // without materializing its unused float in memory.
    asm volatile("" : "+x"(narrowed), "+x"(input));
    return _mm_cvttsd_si64(input);
}
int IntegerConversion::ToInt32(Calculation value) {
    // The original consumes the low word of _ftol's int64 result. A direct
    // 32-bit CVTTSD2SI would instead saturate to INT_MIN above INT32_MAX.
    return std::bit_cast<int>(static_cast<unsigned>(ToInt64(value)));
}
int IntegerConversion::ToInt32FromFloat(float value) {
    // Widening retains FLD32's denormal/NaN exception effects. No corrective
    // arithmetic or branch is required on this binary32 route.
    const double widened = value;
    const auto result = _mm_cvttsd_si64(_mm_set_sd(widened));
    return std::bit_cast<int>(static_cast<unsigned>(result));
}
int IntegerConversion::ToInt32FromFloatBits(unsigned bits) {
    return ToInt32FromFloat(std::bit_cast<float>(bits));
}
}

#else
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/integer_conversion_x87.h"

namespace nfs::math {

long long IntegerConversion::ToInt64(long double value) {
    long long rounded;
    unsigned signBits;
    long double integerValue;
    long double originalValue;
    // Keep both x87 operands live: integerValue is ST0, originalValue is ST1.
    // FISTP uses the existing control word; changing RC is not equivalent.
    __asm__ volatile("fld %%st(0)\n\t"
                     "fsts %2\n\t"
                     "fistpq %3\n\t"
                     "fildq %3"
                     : "=t"(integerValue), "=u"(originalValue),
                       "=m"(signBits), "=m"(rounded)
                     : "0"(value)
                     : "memory");

    unsigned long long bits = __builtin_bit_cast(unsigned long long, rounded);
    if (static_cast<unsigned>(bits) == 0 &&
        (static_cast<unsigned>(bits >> 32) & 0x7fffffffu) == 0) {
        // Zero and integer-indefinite bypass subtraction, but still perform
        // both float stores, including their original exception side effects.
        __asm__ volatile("fstps %0\n\tfstps %0"
                         : "=m"(signBits)
                         : "t"(integerValue), "u"(originalValue)
                         : "st", "st(1)", "memory");
        return rounded;
    }

    unsigned remainderBits;
    // GAS fsubrp emits DE E9: originalValue - integerValue.
    __asm__ volatile("fsubrp %%st, %%st(1)\n\tfstps %0"
                     : "=m"(remainderBits)
                     : "t"(integerValue), "u"(originalValue)
                     : "st", "st(1)", "memory");
    if ((signBits & 0x80000000u) != 0) {
        bits += (remainderBits ^ 0x80000000u) > 0x80000000u;
    } else {
        bits -= remainderBits > 0x80000000u;
    }
    return __builtin_bit_cast(long long, bits);
}

int IntegerConversion::ToInt32(long double value) {
    const unsigned low = static_cast<unsigned>(ToInt64(value));
    return __builtin_bit_cast(int, low);
}

int IntegerConversion::ToInt32FromFloat(float value) {
    long double extended;
    __asm__ volatile("flds %1" : "=t"(extended) : "m"(value) : "memory");
    return ToInt32(extended);
}

int IntegerConversion::ToInt32FromFloatBits(unsigned bits) {
    long double extended;
    __asm__ volatile("flds %1" : "=t"(extended) : "m"(bits) : "memory");
    return ToInt32(extended);
}

__attribute__((naked)) void TruncateX87ToInt64() {
    __asm__ volatile("push %%ebp\n\t"
                     "mov %%esp, %%ebp\n\t"
                     "and $-16, %%esp\n\t"
                     "sub $16, %%esp\n\t"
                     "fstpt (%%esp)\n\t"
                     "call %c0\n\t"
                     "leave\n\t"
                     "ret"
                     :: "i"(&::nfs::math::IntegerConversion::ToInt64)
                     : "memory");
}

}  // namespace nfs::math

#endif
