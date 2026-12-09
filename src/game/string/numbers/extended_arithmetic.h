#pragma once

#include <cstddef>

namespace nfs::str::numbers {

// Little-endian fixed-point accumulator. Carries and stores are deliberately
// separate: Add also permits its addend to alias the destination.
struct __attribute__((may_alias)) BinaryWords96 {
    unsigned low;
    unsigned middle;
    unsigned high;

    static int AddWord(unsigned left, unsigned right, void* out);
    void Add(const BinaryWords96& addend);
    void ShiftLeftOne();
    void ShiftRightOne();
};

// Guard16@0, significand64@2, sign/exponent16@A. This is distinct from
// FloatText's expanded value, whose sign/exponent is at +8.
struct __attribute__((may_alias)) GuardedExtendedBinary {
    BinaryWords96 words;

    void Multiply(const GuardedExtendedBinary& factor);
    // A zero power permits a null value and still performs the frame check.
    static void ScaleByPowerOfTen(GuardedExtendedBinary* value, int power, int keepGuard);

private:
    unsigned ReadWord(unsigned offset) const;
    unsigned short ReadHalf(unsigned offset) const;
    void WriteWord(unsigned offset, unsigned value);
    void WriteHalf(unsigned offset, unsigned short value);
};

static_assert(sizeof(BinaryWords96) == 0xc);
static_assert(offsetof(BinaryWords96, low) == 0);
static_assert(offsetof(BinaryWords96, middle) == 4);
static_assert(offsetof(BinaryWords96, high) == 8);
static_assert(sizeof(GuardedExtendedBinary) == 0xc);
static_assert(offsetof(GuardedExtendedBinary, words) == 0);

}  // namespace nfs::str::numbers
