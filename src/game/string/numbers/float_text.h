#pragma once

#include <cstddef>

namespace nfs::str::numbers {
// Word representations avoid loading a double before the conversion needs it.
struct __attribute__((may_alias)) ExtendedBinary {
    unsigned low;
    unsigned high;
    unsigned short signExponent;
    unsigned short padding;

    static void Expand(ExtendedBinary* out, const void* value);
};
struct __attribute__((may_alias)) DecimalSequence {
    short exponent;
    char sign;
    unsigned char count;
    unsigned char digits[0x18];

    void SetZero();
    int Generate(unsigned low, unsigned high, unsigned top, int precision,
                 unsigned flags);
};
struct __attribute__((may_alias)) DecimalDigits {
    int sign;
    int exponent;
    int status;
    char* digits;

    static DecimalDigits* Split(unsigned low, unsigned high, DecimalDigits* out,
                                char* buffer);
    void Round(char* buffer, int count);
    char* LayoutExponent(char* buffer, int decimals, int upper, char rounded) const;
    char* LayoutFixed(char* buffer, int decimals, char exact) const;
};
class FloatText {
public:
    static char* Convert(const unsigned* value, char* out, int format,
                         int precision, int capitals);
    static char* Exponent(const unsigned* value, char* out, int precision,
                          int capitals);
    static char* Fixed(const unsigned* value, char* out, int precision);
    static char* General(const unsigned* value, char* out, int precision,
                         int capitals);
    static void OpenGap(char* text, unsigned bytes);
    static void StripTrailingZeros(char* text);
    static void EnsureDecimalPoint(char* text);
    static int IsNonnegative(const double* value);
    // The formatter callbacks remain mutable; initialization publishes each slot.
    static void InstallCallbacks();

private:
    static void EnsureDecimalPointIncoming(volatile unsigned* text);
};
static_assert(sizeof(ExtendedBinary) == 0x0c);
static_assert(offsetof(ExtendedBinary, low) == 0);
static_assert(offsetof(ExtendedBinary, high) == 4);
static_assert(offsetof(ExtendedBinary, signExponent) == 8);
static_assert(sizeof(DecimalSequence) == 0x1c);
static_assert(offsetof(DecimalSequence, exponent) == 0);
static_assert(offsetof(DecimalSequence, sign) == 2);
static_assert(offsetof(DecimalSequence, count) == 3);
static_assert(offsetof(DecimalSequence, digits) == 4);
static_assert(sizeof(DecimalDigits) == 0x10);
static_assert(offsetof(DecimalDigits, sign) == 0);
static_assert(offsetof(DecimalDigits, exponent) == 4);
static_assert(offsetof(DecimalDigits, status) == 8);
static_assert(offsetof(DecimalDigits, digits) == 0x0c);
}  // namespace nfs::str::numbers
