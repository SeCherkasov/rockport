#include "core/field.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/runtime/locale/characters.h"
#include "game/runtime/locale/conversion_category.h"
#include "game/string/numbers/decimal_scanner.h"

#include <bit>

namespace nfs::str::numbers {
namespace {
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

inline void WriteWord16(void* base, unsigned offset, unsigned short value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

constexpr int kLimit = 0x1450;

}  // namespace

// Twelve scan states retain the locale point, rollback cursor and digit limits.
int DecimalScanner::Scan(GuardedExtendedBinary* out, const char** stopped,
                         const char* text, int scale, int whole, int fraction, int signs) {
    const DecimalClassification classification{nullptr,
        [](void*, unsigned char c) { return runtime::LocaleCharacters::IsDigit(c) != 0; },
        runtime::LocaleConversionCategory::DecimalPointByte()};
    return ScanClassified(out, stopped, text, scale, whole, fraction, signs, classification);
}
int DecimalScanner::ScanClassified(GuardedExtendedBinary* out, const char** stopped,
                         const char* text, int scale, int whole, int fraction, int signs,
                         const DecimalClassification& classification) {
    const unsigned cookie = runtime::StackCookie::Capture();

    auto lexeme = ScanDecimalLexeme(text, signs, classification);
    signed char* const kept = lexeme.digits;
    signed char* cursor = kept + lexeme.count;
    unsigned short sign = lexeme.sign;
    unsigned count = lexeme.count;
    int adjust = lexeme.adjust;
    int exponent = lexeme.exponent;
    int expSign = lexeme.exponentSign;
    int sawDigits = lexeme.sawDigits;
    int sawPoint = lexeme.sawPoint;
    int sawExponent = lexeme.sawExponent;
    int overflow = 0;
    int underflow = 0;
    int flags = 0;
    GuardedExtendedBinary gatheredValue;
    unsigned short lowWord = 0;
    unsigned short highWord = 0;
    unsigned middleLow = 0;
    unsigned middleHigh = 0;

    *stopped = lexeme.end;

    if (sawDigits != 0 && overflow == 0 && underflow == 0) {
        if (count > 0x18u) {
            if (kept[23] >= 5) {
                ++kept[23];
            }
            count = 0x18u;
            --cursor;
            ++adjust;
        }
        if (count > 0u) {
            --cursor;
            while (*cursor == 0) {
                --count;
                ++adjust;
                --cursor;
            }
            GatherDigits(&gatheredValue, reinterpret_cast<const char*>(kept), count);
            if (expSign < 0) {
                exponent = -exponent;
            }
            exponent += adjust;
            if (sawExponent == 0) {
                exponent += whole;
            }
            if (sawPoint == 0) {
                exponent -= fraction;
            }
            if (exponent > kLimit) {
                overflow = 1;
            } else if (exponent < -kLimit) {
                underflow = 1;
            } else {
                GuardedExtendedBinary::ScaleByPowerOfTen(&gatheredValue, exponent, scale);
                lowWord = ReadWord16(&gatheredValue, 0);
                middleLow = ReadWord32(&gatheredValue, 2);
                middleHigh = ReadWord32(&gatheredValue, 6);
                highWord = ReadWord16(&gatheredValue, 0xa);
            }
        } else {
            lowWord = 0;
            highWord = 0;
            middleHigh = highWord;
            middleLow = middleHigh;
        }
    }

    if (sawDigits == 0) {
        lowWord = 0;
        highWord = 0;
        middleHigh = highWord;
        middleLow = middleHigh;
        flags |= 4;
    } else if (overflow != 0) {
        highWord = 0x7fff;
        middleHigh = 0x80000000u;
        middleLow = 0;
        lowWord = 0;
        flags |= 2;
    } else if (underflow != 0) {
        lowWord = 0;
        highWord = 0;
        middleHigh = highWord;
        middleLow = middleHigh;
        flags |= 1;
    }

    unsigned char* const block = reinterpret_cast<unsigned char*>(out);
    WriteWord16(block, 0, lowWord);
    ::nfs::StoreWord(block, 0x2, middleLow);
    ::nfs::StoreWord(block, 0x6, middleHigh);
    WriteWord16(block, 0xa, static_cast<unsigned short>(highWord | sign));

    return std::bit_cast<int>(runtime::StackCookie::PreserveReply(
        cookie, std::bit_cast<unsigned>(flags)));
}

// Accumulation is little-endian; zero/all-zero runs retain their native behavior.
void DecimalScanner::GatherDigits(GuardedExtendedBinary* out, const char* digits,
                                 unsigned count) {
    const unsigned cookie = runtime::StackCookie::Capture();
    unsigned short exponent = 0x404e;
    out->words.low = 0;
    out->words.middle = 0;
    out->words.high = 0;

    for (; count != 0; --count, ++digits) {
        BinaryWords96 scratch;
        scratch.low = out->words.low;
        scratch.middle = out->words.middle;
        scratch.high = out->words.high;
        out->words.ShiftLeftOne();
        out->words.ShiftLeftOne();
        out->words.Add(scratch);
        out->words.ShiftLeftOne();
        scratch.low = static_cast<unsigned>(
            static_cast<int>(static_cast<signed char>(*digits)));
        scratch.middle = 0;
        scratch.high = 0;
        out->words.Add(scratch);
    }

    while (out->words.high == 0) {
        out->words.high = out->words.middle >> 16;
        out->words.middle = (out->words.middle << 16) | (out->words.low >> 16);
        out->words.low = out->words.low << 16;
        exponent = static_cast<unsigned short>(exponent - 16);
    }
    while ((out->words.high & 0x8000u) == 0) {
        out->words.ShiftLeftOne();
        exponent = static_cast<unsigned short>(exponent - 1);
    }
    WriteWord16(out, 0xa, exponent);
    runtime::StackCookie::Check(cookie);
}
}  // namespace nfs::str::numbers
