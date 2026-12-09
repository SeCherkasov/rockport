#pragma once
#include <cstddef>
#include "game/string/numbers/extended_arithmetic.h"

namespace nfs::str::numbers {
// Most significant word first; this is not BinaryWords96's little-endian order.
struct __attribute__((may_alias)) DescendingMantissa96 {
    unsigned words[3];
    int TailIsZero(int position) const;
    int AddOneAtBit(int position);
    int RoundAtBit(int position);
    void CopyFrom(const DescendingMantissa96& source);
    void Zero();
    int IsZero() const;
    void ShiftRight(int count);
};
struct __attribute__((may_alias)) NarrowingFormat {
    int maximumExponent;
    int minimumExponent;
    int precisionBits;
    int rightShift;
    int storageBits;
    int exponentBias;
};
class BinaryNarrowing {
public:
    // Destinations contain binary words, never a host floating-point value.
    static int Narrow(const GuardedExtendedBinary* source, void* destination,
                      const NarrowingFormat* format);
    static int ToDouble(const GuardedExtendedBinary* source, void* destination);
    static int ToFloat(const GuardedExtendedBinary* source, void* destination);
    // Parses into local binary words before publishing the destination.
    static void AssignText(int isDouble, unsigned* target, const char* text);
    static int TextToDouble(void* result, const char* text);
    static int TextToFloat(void* result, const char* text);
};
static_assert(sizeof(DescendingMantissa96) == 0xc);
static_assert(offsetof(DescendingMantissa96, words) == 0);
static_assert(sizeof(NarrowingFormat) == 0x18);
static_assert(offsetof(NarrowingFormat, maximumExponent) == 0);
static_assert(offsetof(NarrowingFormat, minimumExponent) == 4);
static_assert(offsetof(NarrowingFormat, precisionBits) == 8);
static_assert(offsetof(NarrowingFormat, rightShift) == 0xc);
static_assert(offsetof(NarrowingFormat, storageBits) == 0x10);
static_assert(offsetof(NarrowingFormat, exponentBias) == 0x14);
}  // namespace nfs::str::numbers
