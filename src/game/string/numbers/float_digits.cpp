#include "game/runtime/diagnostics/stack_cookie.h"
#include "core/hook.h"
#include "game/string/numbers/extended_arithmetic.h"
#include "game/string/numbers/float_text.h"
#include "game/memory/byte_memory.h"
#include "game/string/byte_string.h"

#include <bit>

namespace nfs::str::numbers {
namespace {
struct DecimalSpecialSpellings {
    char quietNaN[8];
    char infinity[8];
    char indefinite[8];
    char signalingNaN[8];
};
alignas(4) constexpr DecimalSpecialSpellings kSpecialSpellings{
    "1#QNAN", "1#INF", "1#IND", "1#SNAN"
};
static_assert(sizeof(kSpecialSpellings) == 0x20);
}  // namespace

void DecimalDigits::Round(char* buffer, int remaining) {
    char* out = buffer;
    const signed char* mantissa = reinterpret_cast<const signed char*>(this->digits);
    *out++ = '0';
    while (remaining > 0) {
        if (*mantissa != 0) {
            *out++ = static_cast<char>(*mantissa++);
        } else {
            *out++ = '0';
        }
        --remaining;
    }
    *out = '\0';
    if (remaining >= 0 && *mantissa >= '5') {
        --out;
        while (*out == '9') {
            *out = '0';
            --out;
        }
        *out = static_cast<char>(static_cast<signed char>(*out) + 1);
    }
    if (*buffer == '1') {
        exponent += 1;
    } else {
        ::nfs::memory::Copy(
            buffer, buffer + 1,
            ::nfs::str::bytes::Length(buffer + 1) + 1);
    }
}

DecimalDigits* DecimalDigits::Split(unsigned low, unsigned high, DecimalDigits* record, char* buffer) {
    const unsigned rawDouble[2] = {low, high};
    ExtendedBinary wide;
    ExtendedBinary::Expand(&wide, rawDouble);
    DecimalSequence out;
    const int flag = out.Generate(wide.low, wide.high, wide.signExponent, 0x11, 0);
    record->status = flag;
    record->sign = out.sign;
    record->exponent = out.exponent;
    ::nfs::str::bytes::Copy(buffer, reinterpret_cast<const char*>(out.digits));
    record->digits = buffer;
    return record;
}

void DecimalSequence::SetZero() {
    exponent = 0;
    sign = 0x20;
    count = 1;
    digits[0] = 0x30;
    digits[1] = 0;
}

int DecimalSequence::Generate(unsigned low, unsigned high, unsigned top, int digits, unsigned flags) {
    const unsigned cookie = runtime::StackCookie::Capture();
    GuardedExtendedBinary tenth{{0xccccccccu, 0xccccccccu, 0x3ffbccccu}};
    int answer = 1;
    const unsigned signBit = top & 0x8000u;
    const unsigned binaryExponent = top & 0x7fffu;
    sign = signBit != 0 ? 0x2d : 0x20;
    if (binaryExponent == 0 && high == 0 && low == 0) {
        SetZero();
        return std::bit_cast<int>(runtime::StackCookie::PreserveReply(
            cookie, 1u));
    }
    if (binaryExponent == 0x7fff) {
        // 0x007E5F97..0x007E6070: the specials.
        exponent = 1;
        if (!(high == 0x80000000u && low == 0) &&
            (high & 0x40000000u) == 0) {
            ::nfs::str::bytes::Copy(
                reinterpret_cast<char*>(this->digits), kSpecialSpellings.signalingNaN);
            count = 6;
        } else if (signBit != 0 && high == 0xc0000000u && low == 0) {
            ::nfs::str::bytes::Copy(
                reinterpret_cast<char*>(this->digits), kSpecialSpellings.indefinite);
            count = 5;
        } else if (high == 0x80000000u && low == 0) {
            ::nfs::str::bytes::Copy(
                reinterpret_cast<char*>(this->digits), kSpecialSpellings.infinity);
            count = 5;
        } else {
            ::nfs::str::bytes::Copy(
                reinterpret_cast<char*>(this->digits), kSpecialSpellings.quietNaN);
            count = 6;
        }
        answer = 0;
        return std::bit_cast<int>(runtime::StackCookie::PreserveReply(
            cookie, std::bit_cast<unsigned>(answer)));
    }

    // 0x007E6075..0x007E6123: the decimal exponent and the scaled value.
    const unsigned estimate = 0x4d10u * binaryExponent + 0x4du * (binaryExponent >> 8) +
                              0x9au * (high >> 24) - 0x134312f4u;
    short power = static_cast<short>(static_cast<int>(estimate) >> 16);
    GuardedExtendedBinary value;
    value.words.low = low << 16;
    value.words.middle = (low >> 16) | (high << 16);
    value.words.high = (high >> 16) | (binaryExponent << 16);
    GuardedExtendedBinary::ScaleByPowerOfTen(&value, -power, 1);
    if ((value.words.high >> 16) >= 0x3fffu) {
        power = static_cast<short>(power + 1);
        value.Multiply(tenth);
    }
    exponent = power;
    if ((flags & 1u) != 0) {
        digits += power;
        if (digits <= 0) {
            SetZero();
            return std::bit_cast<int>(runtime::StackCookie::PreserveReply(
                cookie, 1u));
        }
    }
    if (digits > 0x15) {
        digits = 0x15;
    }

    // 0x007E6180..0x007E61EA: to a fixed point with the binary point under
    // the top byte.
    const int shift = static_cast<int>(value.words.high >> 16) - 0x3ffe;
    value.words.high &= 0xffffu;
    for (int step = 0; step < 8; ++step) {
        value.words.ShiftLeftOne();
    }
    if (shift < 0) {
        for (int left = -shift & 0xff; left > 0; --left) {
            value.words.ShiftRightOne();
        }
    }

    // 0x007E61EC..0x007E626E: the digits.
    unsigned char* const first = this->digits;
    unsigned char* at = first;
    for (int left = digits + 1; left > 0; --left) {
        BinaryWords96 copy;
        copy.low = value.words.low;
        copy.middle = value.words.middle;
        copy.high = value.words.high;
        value.words.ShiftLeftOne();
        value.words.ShiftLeftOne();
        value.words.Add(copy);
        value.words.ShiftLeftOne();
        *at = static_cast<unsigned char>((value.words.high >> 24) + 0x30u);
        ++at;
        value.words.high &= 0x00ffffffu;
    }

    // 0x007E6270..0x007E6366: rounding on the last digit.
    --at;
    const signed char last = static_cast<signed char>(*at);
    --at;
    if (last >= 0x35) {
        while (at >= first && static_cast<signed char>(*at) == 0x39) {
            *at = 0x30;
            --at;
        }
        if (at < first) {
            ++at;
            exponent = static_cast<short>(exponent + 1);
        }
        *at = static_cast<unsigned char>(*at + 1);
    } else {
        while (at >= first && static_cast<signed char>(*at) == 0x30) {
            --at;
        }
        if (at < first) {
            SetZero();
            return std::bit_cast<int>(runtime::StackCookie::PreserveReply(
                cookie, 1u));
        }
    }
    count = static_cast<unsigned char>(at - first + 1);
    this->digits[static_cast<signed char>(count)] = 0;
    return std::bit_cast<int>(runtime::StackCookie::PreserveReply(
        cookie, std::bit_cast<unsigned>(answer)));
}
}  // namespace nfs::str::numbers

NFS_DIAGNOSTIC_CODE(0x007deba0, nfs::str::numbers::DecimalDigits::Split);
