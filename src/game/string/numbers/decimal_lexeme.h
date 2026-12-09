#pragma once
#include <bit>

namespace nfs::str::numbers {
struct DecimalClassification {
    void* context;
    bool (*digit)(void*, unsigned char);
    char point;
};
// Lexical output only: no conversion, cursor publication, or floating state.
// Both CRT/i686 and native binary64 retain this same rollback state machine.
struct DecimalLexeme {
    signed char digits[25];
    const char* end;
    unsigned count;
    int adjust;
    int exponent;
    int exponentSign;
    unsigned short sign;
    bool sawDigits;
    bool sawPoint;
    bool sawExponent;
};
inline DecimalLexeme ScanDecimalLexeme(const char* text, int signs,
                                       const DecimalClassification& classification) {
    constexpr int kLimit = 0x1450;
    DecimalLexeme result{};
    signed char* const kept = result.digits;
    signed char* cursor = kept;
    unsigned short sign = 0;
    int expSign = 1;
    unsigned count = 0;
    int adjust = 0;
    int sawDigits = 0;
    int sawPoint = 0;
    int sawExponent = 0;
    int exponent = 0;
    int state = 0;

    const char* p = text;
    const char* mark = p;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') {
        ++p;
    }

    const char point = classification.point;
    const auto IsDigit = [&](char c) { return classification.digit(classification.context, static_cast<unsigned char>(c)); };
    char ch = '\0';

    for (;;) {
        if (state == 10) {
            break;
        }
        ch = *p;
        ++p;
        if (static_cast<unsigned>(state) > 11u) {
            continue;
        }

        switch (state) {
        case 0:
            if (ch >= '1' && ch <= '9') {
                state = 3;
                --p;
            } else if (ch == point) {
                state = 5;
            } else if (ch == '+') {
                state = 2;
                sign = 0;
            } else if (ch == '-') {
                state = 2;
                sign = 0x8000;
            } else if (ch == '0') {
                state = 1;
            } else {
                state = 10;
                --p;
            }
            break;

        case 1:
            sawDigits = 1;
            if (ch >= '1' && ch <= '9') {
                state = 3;
                --p;
            } else if (ch == point) {
                state = 4;
            } else if (ch == '+' || ch == '-') {
                --p;
                state = 11;
            } else if (ch == '0') {
                state = 1;
            } else if (ch == 'D' || ch == 'E' || ch == 'd' || ch == 'e') {
                state = 6;
            } else {
                state = 10;
                --p;
            }
            break;

        case 2:
            if (ch >= '1' && ch <= '9') {
                state = 3;
                --p;
            } else if (ch == point) {
                state = 5;
            } else if (ch == '0') {
                state = 1;
            } else {
                state = 10;
                p = mark;
            }
            break;

        case 3:
            sawDigits = 1;
            while (IsDigit(ch)) {
                if (count < 0x19u) {
                    ++count;
                    *cursor = static_cast<signed char>(ch - '0');
                    ++cursor;
                } else {
                    ++adjust;
                }
                ch = *p;
                ++p;
            }
            if (ch == point) {
                state = 4;
            } else if (ch == '+' || ch == '-') {
                --p;
                state = 11;
            } else if (ch == 'D' || ch == 'E' || ch == 'd' || ch == 'e') {
                state = 6;
            } else {
                state = 10;
                --p;
            }
            break;

        case 4:
            sawDigits = 1;
            sawPoint = 1;
            if (count == 0u) {
                while (ch == '0') {
                    --adjust;
                    ch = *p;
                    ++p;
                }
            }
            while (IsDigit(ch)) {
                if (count < 0x19u) {
                    ++count;
                    *cursor = static_cast<signed char>(ch - '0');
                    ++cursor;
                    --adjust;
                }
                ch = *p;
                ++p;
            }
            if (ch == '+' || ch == '-') {
                --p;
                state = 11;
            } else if (ch == 'D' || ch == 'E' || ch == 'd' || ch == 'e') {
                state = 6;
            } else {
                state = 10;
                --p;
            }
            break;

        case 5:
            sawPoint = 1;
            if (IsDigit(ch)) {
                state = 4;
                --p;
            } else {
                state = 10;
                p = mark;
            }
            break;

        case 6:
            mark = p - 2;
            if (ch >= '1' && ch <= '9') {
                state = 9;
                --p;
            } else if (ch == '+') {
                state = 7;
            } else if (ch == '-') {
                state = 7;
                expSign = -1;
            } else if (ch == '0') {
                state = 8;
            } else {
                state = 10;
                p = mark;
            }
            break;

        case 7:
            if (ch >= '1' && ch <= '9') {
                state = 9;
                --p;
            } else if (ch == '0') {
                state = 8;
            } else {
                state = 10;
                p = mark;
            }
            break;

        case 8:
            sawExponent = 1;
            while (ch == '0') {
                ch = *p;
                ++p;
            }
            if (ch >= '1' && ch <= '9') {
                state = 9;
                --p;
            } else {
                state = 10;
                --p;
            }
            break;

        case 9: {
            sawExponent = 1;
            int value = 0;
            while (IsDigit(ch)) {
                value = std::bit_cast<int>(static_cast<unsigned>(value) * 10u +
                                           static_cast<unsigned>(int(ch) - '0'));
                if (value > kLimit) {
                    value = kLimit + 1;
                    break;
                }
                ch = *p;
                ++p;
            }
            exponent = value;
            while (IsDigit(ch)) {
                ch = *p;
                ++p;
            }
            state = 10;
            --p;
            break;
        }

        case 11:
            if (signs == 0) {
                state = 10;
                --p;
            } else {
                mark = p - 1;
                if (ch == '+') {
                    state = 7;
                } else if (ch == '-') {
                    state = 7;
                    expSign = -1;
                } else {
                    state = 10;
                    p = mark;
                }
            }
            break;

        default:
            break;
        }
    }


    result.end = p;
    result.count = count;
    result.adjust = adjust;
    result.exponent = exponent;
    result.exponentSign = expSign;
    result.sign = sign;
    result.sawDigits = sawDigits != 0;
    result.sawPoint = sawPoint != 0;
    result.sawExponent = sawExponent != 0;
    return result;
}
} // namespace nfs::str::numbers
