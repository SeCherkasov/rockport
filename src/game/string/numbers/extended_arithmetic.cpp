#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/string/numbers/extended_arithmetic.h"
#include "core/original.h"

namespace nfs::str::numbers {
namespace {

// The originals reach the fields of a twelve-byte value through a `char*` and
// at offsets that are not always aligned, so every access says so.
unsigned ReadWord32(const void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

unsigned short ReadWord16(const void* base, unsigned offset) {
    unsigned short value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

void WriteWord32(void* base, unsigned offset, unsigned value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

void WriteWord16(void* base, unsigned offset, unsigned short value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

// What the original writes into the target for an infinity: the sign bit and
// a full exponent, laid down as the word at +0x08 so that the two bytes of it
// that reach +0x0A are the exponent word.
void PublishInfinity(void* value, unsigned short sign) {
    WriteWord32(value, 8, (sign != 0 ? 0x80000000u : 0u) + 0x7fff8000u);
    WriteWord32(value, 4, 0);
    WriteWord32(value, 0, 0);
}

void PublishZero(void* value) {
    WriteWord32(value, 8, 0);
    WriteWord32(value, 4, 0);
    WriteWord32(value, 0, 0);
}

}  // namespace

unsigned GuardedExtendedBinary::ReadWord(unsigned offset) const {
    return ReadWord32(this, offset);
}
unsigned short GuardedExtendedBinary::ReadHalf(unsigned offset) const {
    return ReadWord16(this, offset);
}
void GuardedExtendedBinary::WriteWord(unsigned offset, unsigned value) {
    WriteWord32(this, offset, value);
}
void GuardedExtendedBinary::WriteHalf(unsigned offset, unsigned short value) {
    WriteWord16(this, offset, value);
}

// Original entry: 0x007E5B90. The destination may be unaligned.
int BinaryWords96::AddWord(unsigned a, unsigned b, void* out) {
    const unsigned sum = a + b;
    int carry = 0;
    if (sum < a) {
        carry = 1;
    } else if (sum < b) {
        carry = 1;
    }
    __builtin_memcpy(out, &sum, sizeof sum);
    return carry;
}

// Original entry: 0x007E5BD0. Read the next addend only after carry stores.
void BinaryWords96::Add(const BinaryWords96& addend) {
    if (AddWord(low, addend.low, &low) != 0) {
        if (AddWord(middle, 1u, &middle) != 0) {
            high += 1u;
        }
    }
    if (AddWord(middle, addend.middle, &middle) != 0) {
        high += 1u;
    }
    AddWord(high, addend.high, &high);
}

// Original entry: 0x007E5C80. Capture both carries before publishing a word.
void BinaryWords96::ShiftLeftOne() {
    const unsigned carry0 = (low & 0x80000000u) != 0 ? 1u : 0u;
    const unsigned carry1 = (middle & 0x80000000u) != 0 ? 1u : 0u;
    low = low << 1;
    middle = (middle << 1) | carry0;
    high = (high << 1) | carry1;
}

// Original entry: 0x007E5CE0. Publish from the high word down.
void BinaryWords96::ShiftRightOne() {
    const unsigned carry2 = (high & 1u) != 0 ? 0x80000000u : 0u;
    const unsigned carry1 = (middle & 1u) != 0 ? 0x80000000u : 0u;
    high = high >> 1;
    middle = (middle >> 1) | carry2;
    low = (low >> 1) | carry1;
}

// Original entry: 0x007E6A70. Five halfword passes, with the native rounding.
void GuardedExtendedBinary::Multiply(const GuardedExtendedBinary& multiplier) {
    void* const value = this;
    const void* const factor = &multiplier;
    const unsigned cookie = runtime::StackCookie::Capture();

    // The last partial-product carry writes a halfword at +C. Keep that
    // spill outside the twelve bytes shifted and rounded below.
    struct ProductScratch {
        BinaryWords96 words;
        unsigned carryTail;
    } work;
    static_assert(sizeof(ProductScratch) == 0x10);
    unsigned char* const scratch = reinterpret_cast<unsigned char*>(&work);
    int sticky = 0;
    WriteWord32(scratch, 0, 0);
    WriteWord32(scratch, 4, 0);
    WriteWord32(scratch, 8, 0);
    WriteWord32(scratch, 12, 0);

    unsigned short left = ReadWord16(value, 0xa);
    unsigned short right = ReadWord16(factor, 0xa);
    const unsigned short sign =
        static_cast<unsigned short>((left ^ right) & 0x8000u);
    left = static_cast<unsigned short>(left & 0x7fffu);
    right = static_cast<unsigned short>(right & 0x7fffu);
    unsigned short exponent = static_cast<unsigned short>(left + right);

    if (left >= 0x7fffu || right >= 0x7fffu || exponent > 0xbffdu) {
        PublishInfinity(value, sign);
        runtime::StackCookie::Check(cookie);
        return;
    }
    if (exponent <= 0x3fbfu) {
        PublishZero(value);
        runtime::StackCookie::Check(cookie);
        return;
    }

    // A zero exponent means the significand is not normalised, and the bias
    // of such a value is one lower. The operand is only then looked at as a
    // whole: an operand that is zero in all three words ends the multiply,
    // and which of the two it is decides what is left behind -- the target's
    // own exponent word is cleared when the target is the zero, and the whole
    // target is when the factor is.
    if (left == 0) {
        exponent = static_cast<unsigned short>(exponent + 1);
        if ((ReadWord32(value, 8) & 0x7fffffffu) == 0 &&
            ReadWord32(value, 4) == 0 && ReadWord32(value, 0) == 0) {
            WriteWord16(value, 0xa, 0);
            runtime::StackCookie::Check(cookie);
            return;
        }
    }
    if (right == 0) {
        exponent = static_cast<unsigned short>(exponent + 1);
        if ((ReadWord32(factor, 8) & 0x7fffffffu) == 0 &&
            ReadWord32(factor, 4) == 0 && ReadWord32(factor, 0) == 0) {
            PublishZero(value);
            runtime::StackCookie::Check(cookie);
            return;
        }
    }

    // Five halfwords of the target against five of the factor, the factor's
    // walked downwards from +0x08 so that every pass sums to the same weight.
    // The pass that starts at the target's halfword `i` is one product
    // shorter than the one before it.
    unsigned place = 0;
    for (int step = 0; step < 5; ++step) {
        unsigned leftOffset = static_cast<unsigned>(step) * 2u;
        unsigned rightOffset = 8;
        for (int remaining = 5 - step; remaining > 0; --remaining) {
            unsigned char* const cell = &scratch[place];
            const unsigned product =
                static_cast<unsigned>(ReadWord16(value, leftOffset)) *
                static_cast<unsigned>(ReadWord16(factor, rightOffset));
            const int carry = BinaryWords96::AddWord(
                ReadWord32(cell, 0), product,
                cell);
            if (carry != 0) {
                WriteWord16(scratch, place + 4,
                            static_cast<unsigned short>(
                                ReadWord16(scratch, place + 4) + 1));
            }
            leftOffset += 2;
            rightOffset -= 2;
        }
        place += 2;
    }

    exponent = static_cast<unsigned short>(exponent - 0x3ffeu);

    // Up while there is room above the significand, then down while the
    // exponent is still below the smallest one the format has. Every bit that
    // falls off the bottom on the way down is remembered, and one sticky bit
    // is put back at the end.
    while (static_cast<short>(exponent) > 0 &&
           (ReadWord32(scratch, 8) & 0x80000000u) == 0) {
        work.words.ShiftLeftOne();
        exponent = static_cast<unsigned short>(exponent - 1);
    }
    if (static_cast<short>(exponent) <= 0) {
        exponent = static_cast<unsigned short>(exponent - 1);
        while (static_cast<short>(exponent) < 0) {
            if ((ReadWord16(scratch, 0) & 1u) != 0) {
                sticky += 1;
            }
            work.words.ShiftRightOne();
            exponent = static_cast<unsigned short>(exponent + 1);
        }
        if (sticky != 0) {
            WriteWord16(scratch, 0,
                        static_cast<unsigned short>(ReadWord16(scratch, 0) |
                                                    1u));
        }
    }

    if (ReadWord16(scratch, 0) > 0x8000u ||
        (ReadWord32(scratch, 0) & 0x1ffffu) == 0x18000u) {
        if (ReadWord32(scratch, 2) == 0xffffffffu) {
            WriteWord32(scratch, 2, 0);
            if (ReadWord32(scratch, 6) == 0xffffffffu) {
                WriteWord32(scratch, 6, 0);
                if (ReadWord16(scratch, 0xa) == 0xffffu) {
                    WriteWord16(scratch, 0xa, 0x8000);
                    exponent = static_cast<unsigned short>(exponent + 1);
                } else {
                    WriteWord16(scratch, 0xa,
                                static_cast<unsigned short>(
                                    ReadWord16(scratch, 0xa) + 1));
                }
            } else {
                WriteWord32(scratch, 6, ReadWord32(scratch, 6) + 1);
            }
        } else {
            WriteWord32(scratch, 2, ReadWord32(scratch, 2) + 1);
        }
    }

    if (exponent >= 0x7fffu) {
        PublishInfinity(value, sign);
    } else {
        // The two guard bytes at the bottom of the scratch are dropped here:
        // what goes out is the scratch from +0x02 upwards.
        WriteWord16(value, 0, ReadWord16(scratch, 2));
        WriteWord32(value, 2, ReadWord32(scratch, 4));
        WriteWord32(value, 6, ReadWord32(scratch, 8));
        WriteWord16(value, 0xa,
                    static_cast<unsigned short>(exponent | sign));
    }
    runtime::StackCookie::Check(cookie);
}

}  // namespace nfs::str::numbers
