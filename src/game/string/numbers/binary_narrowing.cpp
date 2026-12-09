#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/string/numbers/binary_narrowing.h"
#include "game/string/numbers/decimal_scanner.h"

#include <bit>

namespace nfs::str::numbers {
namespace {
// The two immutable records passed by 0x7DE8C0 and 0x7DE8E0.
constexpr NarrowingFormat kDoubleFormat{1024, -1023, 53, 11, 64, 1023};
constexpr NarrowingFormat kFloatFormat{128, -127, 24, 8, 32, 127};

inline unsigned ReadWord32(const void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

inline unsigned short ReadWord16(const void* base, unsigned offset) {
    unsigned short value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

inline void WriteWord32(void* base, unsigned offset, unsigned value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

}  // namespace

int DescendingMantissa96::TailIsZero(int position) const {
    int word = position / 32;
    const int shift = 31 - position % 32;
    const unsigned mask = ~(0xffffffffu << (shift & 31));
    if ((words[word] & mask) != 0) {
        return 0;
    }
    for (word += 1; word < 3; ++word) {
        if (words[word] != 0) {
            return 0;
        }
    }
    return 1;
}

int DescendingMantissa96::AddOneAtBit(int position) {
    int word = position / 32;
    const int shift = 31 - position % 32;
    const unsigned bit = 1u << (shift & 31);
    int carry = BinaryWords96::AddWord(words[word], bit,
                                      &words[word]);
    for (word -= 1; word >= 0 && carry != 0; --word) {
        carry = BinaryWords96::AddWord(words[word], 1u,
                                      &words[word]);
    }
    return carry;
}

int DescendingMantissa96::RoundAtBit(int position) {
    int carry = 0;
    const int previous = position - 1;
    const int here = previous + 1;
    const int word = here / 32;
    const int shift = 31 - here % 32;
    if ((words[word] & (1u << (shift & 31))) != 0) {
        if (TailIsZero(here) == 0) {
            carry = AddOneAtBit(previous);
        }
    }
    words[word] &= 0xffffffffu << (shift & 31);
    // The original clears the words above `word` in a loop; written out
    // because at -O3 a loop of stores turns into a call into `memset`.
    if (word + 1 < 3) {
        words[word + 1] = 0;
    }
    if (word + 2 < 3) {
        words[word + 2] = 0;
    }
    return carry;
}

void DescendingMantissa96::CopyFrom(const DescendingMantissa96& source) {
    words[0] = source.words[0];
    words[1] = source.words[1];
    words[2] = source.words[2];
}

void DescendingMantissa96::Zero() {
    words[0] = 0;
    words[1] = 0;
    words[2] = 0;
}

int DescendingMantissa96::IsZero() const {
    if (words[0] != 0) {
        return 0;
    }
    if (words[1] != 0) {
        return 0;
    }
    if (words[2] != 0) {
        return 0;
    }
    return 1;
}

void DescendingMantissa96::ShiftRight(int count) {
    const int word = count / 32;
    const int bits = count % 32;
    const unsigned mask = ~(0xffffffffu << (bits & 31));
    unsigned carry = 0;
    for (int index = 0; index < 3; ++index) {
        const unsigned held = words[index] & mask;
        words[index] = (words[index] >> (bits & 31)) | carry;
        carry = (bits == 0) ? 0u : (held << (32 - bits));
    }
    for (int index = 2; index >= 0; --index) {
        words[index] = (index >= word) ? words[index - word] : 0u;
    }
}

int BinaryNarrowing::Narrow(const GuardedExtendedBinary* source, void* destination,
                            const NarrowingFormat* format) {
    int exponent = static_cast<int>(ReadWord16(source, 0xa) & 0x7fffu) - 0x3fff;
    const unsigned sign = ReadWord16(source, 0xa) & 0x8000u;

    DescendingMantissa96 mantissa;
    mantissa.words[0] = ReadWord32(source, 6);
    mantissa.words[1] = ReadWord32(source, 2);
    mantissa.words[2] = static_cast<unsigned>(ReadWord16(source, 0)) << 16;

    unsigned field = 0;
    int status;

    if (exponent == -0x3fff) {
        field = 0;
        if (mantissa.IsZero() != 0) {
            status = 0;
        } else {
            mantissa.Zero();
            status = 2;
        }
    } else {
        DescendingMantissa96 saved;
        saved.CopyFrom(mantissa);
        if (mantissa.RoundAtBit(format->precisionBits) != 0) {
            exponent += 1;
        }
        if (exponent < format->minimumExponent - format->precisionBits) {
            mantissa.Zero();
            field = 0;
            status = 2;
        } else if (exponent <= format->minimumExponent) {
            const int down = format->minimumExponent - exponent;
            mantissa.CopyFrom(saved);
            mantissa.ShiftRight(down);
            mantissa.RoundAtBit(format->precisionBits);
            mantissa.ShiftRight(format->rightShift + 1);
            field = 0;
            status = 2;
        } else if (exponent >= format->maximumExponent) {
            mantissa.Zero();
            mantissa.words[0] |= 0x80000000u;
            mantissa.ShiftRight(format->rightShift);
            field = static_cast<unsigned>(format->maximumExponent + format->exponentBias);
            status = 1;
        } else {
            field = static_cast<unsigned>(exponent + format->exponentBias);
            mantissa.words[0] &= 0x7fffffffu;
            mantissa.ShiftRight(format->rightShift);
            status = 0;
        }
    }

    const int lift = 0x20 - (format->rightShift + 1);
    unsigned high = (field << (lift & 31)) | mantissa.words[0];
    high |= (sign != 0) ? 0x80000000u : 0u;

    if (format->storageBits == 0x40) {
        WriteWord32(destination, 4, high);
        WriteWord32(destination, 0, mantissa.words[1]);
    } else if (format->storageBits == 0x20) {
        WriteWord32(destination, 0, high);
    }
    return status;
}

int BinaryNarrowing::ToDouble(const GuardedExtendedBinary* source, void* destination) {
    return Narrow(source, destination, &kDoubleFormat);
}

int BinaryNarrowing::ToFloat(const GuardedExtendedBinary* source, void* destination) {
    return Narrow(source, destination, &kFloatFormat);
}

void BinaryNarrowing::AssignText(int isDouble, unsigned* target, const char* text) {
    if (isDouble != 0) {
        unsigned wide[2];
        TextToDouble(wide, text);
        target[0] = wide[0];
        target[1] = wide[1];
        return;
    }
    unsigned narrow[1];
    TextToFloat(narrow, text);
    target[0] = narrow[0];
}

int BinaryNarrowing::TextToDouble(void* result, const char* text) {
    const unsigned cookie = runtime::StackCookie::Capture();
    GuardedExtendedBinary work;
    const char* stopped;
    DecimalScanner::Scan(
        &work, &stopped, text, 0, 0, 0, 0);
    const int status = ToDouble(&work, result);
    return std::bit_cast<int>(runtime::StackCookie::PreserveReply(
        cookie, std::bit_cast<unsigned>(status)));
}

int BinaryNarrowing::TextToFloat(void* result, const char* text) {
    const unsigned cookie = runtime::StackCookie::Capture();
    GuardedExtendedBinary work;
    const char* stopped;
    DecimalScanner::Scan(
        &work, &stopped, text, 0, 0, 0, 0);
    const int status = ToFloat(&work, result);
    return std::bit_cast<int>(runtime::StackCookie::PreserveReply(
        cookie, std::bit_cast<unsigned>(status)));
}

}  // namespace nfs::str::numbers
