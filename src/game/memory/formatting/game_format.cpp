#pragma GCC optimize ("rounding-math", "fp-contract=off")
#include "game/memory/formatting/game_format.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/runtime/integer_shifts.h"
#include <cstring>
#include <vector>
#include <algorithm>

namespace nfs::memory {
namespace {
unsigned short Locale(const GameFormatEnvironment& e) {
    return unsigned(e.separator) | (unsigned(static_cast<unsigned char>(e.groupSize)) << 8);
}
void Stuff(GameFormatSink* sink, const unsigned char* text, int size, int* position, const GameFormatEnvironment& environment) {
    if (!sink->console) {
        const int room = static_cast<int>(unsigned(sink->limit) - unsigned(*position) - 1u);
        int fits = size > room ? room : size;
        *position = static_cast<int>(unsigned(*position) + unsigned(fits));
        if (!sink->buffer || fits <= 0) return;
        do { *sink->buffer++ = static_cast<char>(*text++); } while (--fits);
        return;
    }
    if (!size) return;
    do {
        const unsigned char ch = *text++;
        if (sink->console) environment.console->Append(static_cast<char>(ch));
        else if (*position < static_cast<int>(unsigned(sink->limit) - 1u)) {
            if (sink->buffer) *sink->buffer++ = static_cast<char>(ch);
        } else continue;
        *position = static_cast<int>(unsigned(*position) + 1u);
    } while (--size);
}
// 0x00462F68..0x00462F76: replace the value with its unsigned quotient
// and return the low word of its remainder. The former __aulldvrm call
// sign-extended the 32-bit radix into the unsigned 64-bit divisor.
inline unsigned DivideRemainder(unsigned long long& value, int radix) {
    const unsigned long long dividend = value;
    const unsigned long long divisor =
        static_cast<unsigned long long>(static_cast<long long>(radix));
    const unsigned long long quotient = dividend / divisor;
    const unsigned remainder = static_cast<unsigned>(dividend % divisor);
    value = quotient;
    return remainder;
}

// Send a padding character to the console or, while there is room, to the
// destination. Only the bounded destination can reject a character.
__attribute__((always_inline)) inline void PutPad(GameFormatSink* sink, char ch,
                                                  int& count, const GameFormatEnvironment& environment) {
    if (sink->console != 0) {
        environment.console->Append(ch);
        ++count;
        return;
    }
    if (count < static_cast<int>(static_cast<unsigned>(sink->limit) - 1u)) {
        if (sink->buffer != nullptr) {
            *sink->buffer = ch;
            ++sink->buffer;
        }
        ++count;
    }
}

// State for the conversion in progress. The parser resets only the fields
// the original '%' transition resets: unknown conversions reuse prior text.
enum class ParseState : int {
    Literal = 0, ConversionStart = 1, Flags = 2, Width = 3,
    PrecisionStart = 4, Precision = 5, Length = 6, Value = 7
};

// 0x00894160: low nibble classifies printable bytes; high nibble gives
// the next state for each (character class, current state) pair.
constexpr signed char kFormatParserTable[] = {
    0x06, 0x00, 0x00, 0x06, 0x06, 0x01, 0x00, 0x00, 0x10, 0x00, 0x03, 0x06, 0x00, 0x06, 0x02, 0x10,
    0x04, 0x45, 0x45, 0x45, 0x05, 0x05, 0x05, 0x05, 0x05, 0x35, 0x30, 0x00, 0x50, 0x00, 0x00, 0x00,
    0x00, 0x20, 0x28, 0x38, 0x50, 0x58, 0x07, 0x08, 0x00, 0x37, 0x30, 0x30, 0x57, 0x50, 0x07, 0x00,
    0x00, 0x20, 0x20, 0x08, 0x00, 0x00, 0x00, 0x00, 0x08, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x00,
    0x00, 0x70, 0x78, 0x78, 0x78, 0x78, 0x78, 0x08, 0x07, 0x08, 0x00, 0x00, 0x07, 0x00, 0x08, 0x08,
    0x08, 0x00, 0x00, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x00,
};
constexpr int kFirstClassifiedCharacter = 0x20;
constexpr int kLastClassifiedCharacter = 0x7a;
constexpr int kParserStateCount = 8;
static_assert(sizeof(kFormatParserTable) == 92);
static_assert(kLastClassifiedCharacter - kFirstClassifiedCharacter <
              static_cast<int>(sizeof(kFormatParserTable)));
static_assert(9 * kParserStateCount <= sizeof(kFormatParserTable));

struct Conversion {
    unsigned flags = 0u;
    int width = 0;
    int precision = 0;
    const char* text = nullptr;
    int textLength = 0;
    int prefixLength = 0;
    int hexAdd = 0;
    int radix = 0;
    char prefix[2];
};

// One invocation owns its scratch and count; the sink and argument storage
// remain borrowed. All emission callbacks receive this same count address.
class FormatOperation final {
public:
    FormatOperation(GameFormatSink& output, const char* formatText, GameFormatArguments& arguments,
                    const GameFormatEnvironment& environment, GameFormatTiming* accounting)
        : sink(&output), format(formatText), args(arguments), environment(environment), timing(accounting) {
        buffer[0x3f] = '\0';
    }
    int Execute();

private:
    void Consume(char ch);
    void BeginConversion();
    void ReadFlags(char ch);
    void ReadWidth(char ch);
    void ReadPrecision(char ch);
    void ReadLength(char ch);
    void Convert(char ch);
    void ConvertHexadecimal();
    void ConvertInteger();
    void ConvertFloating();
    void ConvertFixed();
    void ConvertVector();
    void ConvertString();
    void EmitLiteral(char ch);
    void EmitConversion();
    int Finish();

    GameFormatSink* const sink;
    const char* format;
    GameFormatArguments& args;
    const GameFormatEnvironment& environment;
    GameFormatTiming* timing;
    Conversion conversion;
    ParseState state = ParseState::Literal;
    int count = 0;
    char bufferStorage[0x41];
    char* const buffer = bufferStorage + 1;
    std::vector<char> floating;
    std::vector<char> fixed;
};

// Keep the existing loop policy on all extracted stages. Numeric expressions,
// x87 stack operations and native helper calls are retained from 462A80.
int FormatOperation::Execute() {
    if (sink->console != 0) {
        environment.console->SetLevel(sink->level);
    }
    char ch = *format;
    while (ch != '\0') {
        ++format;
        if (count < 0) {
            break;
        }
        Consume(ch);
        ch = *format;
    }
    return Finish();
}

void FormatOperation::Consume(char ch) {
    int kind = 0;
    if (ch >= kFirstClassifiedCharacter && ch <= kLastClassifiedCharacter) {
        kind = kFormatParserTable[ch - kFirstClassifiedCharacter] & 0xf;
    }
    const int transition = kind * kParserStateCount + static_cast<int>(state);
    state = static_cast<ParseState>(kFormatParserTable[transition] >> 4);
    switch (state) {
    case ParseState::Literal: EmitLiteral(ch); break;
    case ParseState::ConversionStart: BeginConversion(); break;
    case ParseState::Flags: ReadFlags(ch); break;
    case ParseState::Width: ReadWidth(ch); break;
    case ParseState::PrecisionStart: conversion.precision = 0; break;
    case ParseState::Precision: ReadPrecision(ch); break;
    case ParseState::Length: ReadLength(ch); break;
    case ParseState::Value:
        Convert(ch);
        EmitConversion();
        break;
    default: break;
    }
}

void FormatOperation::BeginConversion() {
    auto& flags = conversion.flags;
    auto& width = conversion.width;
    auto& prefixLength = conversion.prefixLength;
    auto& text = conversion.text;
    auto& precision = conversion.precision;
    flags = 0u;
    width = 0;
    prefixLength = 0;
    text = buffer;
    precision = -1;
}

void FormatOperation::ReadFlags(char ch) {
    auto& flags = conversion.flags;
    switch (ch) {
    case ' ': flags |= 0x2u; break;
    case '#': flags |= 0x80u; break;
    case '$': flags |= 0x2000u; break;
    case '+': flags |= 0x1u; break;
    case '-': flags |= 0x4u; break;
    case '0': flags |= 0x8u; break;
    default: break;
    }
}

void FormatOperation::ReadWidth(char ch) {
    auto& width = conversion.width;
    auto& flags = conversion.flags;
    if (ch == '*') {
        width = static_cast<int>(args.Word());
        if (width < 0) {
            flags |= 0x4u;
            width = static_cast<int>(0u -
                                     static_cast<unsigned>(width));
        }
    } else {
        width = static_cast<int>(static_cast<unsigned>(width) * 10u +
                                 static_cast<unsigned>(ch) - 0x30u);
    }
}

void FormatOperation::ReadPrecision(char ch) {
    auto& precision = conversion.precision;
    if (ch == '*') {
        precision = static_cast<int>(args.Word());
        if (precision < 0) {
            precision = -1;
        }
    } else {
        precision = static_cast<int>(
            static_cast<unsigned>(precision) * 10u +
            static_cast<unsigned>(ch) - 0x30u);
    }
}

void FormatOperation::ReadLength(char ch) {
    auto& flags = conversion.flags;
    switch (ch) {
    case 'I':
    case 'i':
        if (format[0] == '6' && format[1] == '4') {
            flags |= 0x4000u;
            format += 2;
        }
        break;
    case 'h': flags |= 0x20u; break;
    case 'l': flags |= 0x10u; break;
    default: break;
    }
}

void FormatOperation::Convert(char ch) {
    auto& hexAdd = conversion.hexAdd;
    auto& precision = conversion.precision;
    auto& textLength = conversion.textLength;
    auto& radix = conversion.radix;
    auto& flags = conversion.flags;
    auto& prefix = conversion.prefix;
    hexAdd = 0;
    switch (ch) {
    case 'c':
        buffer[0] = static_cast<char>(args.Word());
        textLength = 1;
        return;
    case 'x':
        hexAdd = 0x27;
        ConvertHexadecimal();
        return;
    case 'p':
        precision = 8;
        hexAdd = 7;
        ConvertHexadecimal();
        return;
    case 'X':
        hexAdd = 7;
        ConvertHexadecimal();
        return;
    case 'b':
        radix = 2;
        ConvertInteger();
        return;
    case 'o':
        radix = 8;
        if ((flags & 0x80u) != 0u) flags |= 0x200u;
        ConvertInteger();
        return;
    case 'u':
        radix = 10;
        ConvertInteger();
        return;
    case 'd':
    case 'i':
        flags |= 0x400u;
        radix = 10;
        ConvertInteger();
        return;
    case 'e':
    case 'g':
        prefix[0] = 'e';
        flags |= 0x800u;
        ConvertFloating();
        return;
    case 'E':
    case 'G':
        prefix[0] = 'E';
        flags |= 0x800u;
        ConvertFloating();
        return;
    case 'f': ConvertFloating(); return;
    case 'z': ConvertFixed(); return;
    case 'v': ConvertVector(); return;
    case 's': ConvertString(); return;
    case 'n':
        *static_cast<int*>(const_cast<void*>(args.Pointer())) = count;
        flags |= 0x1000u;
        return;
    default:
        // Unknown conversions emit the text retained by the state machine.
        return;
    }
}

void FormatOperation::ConvertHexadecimal() {
    auto& flags = conversion.flags;
    auto& prefix = conversion.prefix;
    auto& prefixLength = conversion.prefixLength;
    auto& hexAdd = conversion.hexAdd;
    auto& radix = conversion.radix;
    if ((flags & 0x80u) != 0u) {
        prefix[0] = '0';
        prefix[1] = static_cast<char>(hexAdd + 0x51);
        prefixLength = 2;
    }
    radix = 16;
    ConvertInteger();
}

void FormatOperation::ConvertInteger() {
    auto& flags = conversion.flags;
    auto& width = conversion.width;
    auto& precision = conversion.precision;
    auto& text = conversion.text;
    auto& textLength = conversion.textLength;
    auto& prefixLength = conversion.prefixLength;
    auto& radix = conversion.radix;
    auto& hexAdd = conversion.hexAdd;
    char* cursor = buffer + 0x3e;
    text = cursor;
    unsigned long long value;
    unsigned bits;
    if ((flags & 0x20u) != 0u) {
        const unsigned word = args.Word();
        bits = 16;
        value = (flags & 0x400u) ? static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<short>(word))) : static_cast<unsigned short>(word);
    } else if ((flags & 0x4000u) != 0u) {
        value = args.Integer64(); bits = 64;
    } else {
        const unsigned word = args.Word();
        bits = 32;
        value = (flags & 0x400u) ? static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<int>(word))) : word;
    }

    // 0x00462E70..0x00462EC8: a hexadecimal with a width keeps only
    // that many digits of a value that is all ones above them.
    if (radix == 16 && width != 0) {
        const unsigned spare = 0x40u - bits;
        const unsigned long long raised =
            ::nfs::runtime::ShiftLeft64(
                static_cast<unsigned>(value),
                static_cast<unsigned>(value >> 32), spare);
        const long long back =
            ::nfs::runtime::ShiftRightSigned64(
                static_cast<unsigned>(raised),
                __builtin_bit_cast(int, static_cast<unsigned>(raised >> 32)),
                spare);
        const unsigned long long top =
            static_cast<unsigned long long>(
                ::nfs::runtime::ShiftRightSigned64(
                    static_cast<unsigned>(back),
                    __builtin_bit_cast(int, static_cast<unsigned>(
                        static_cast<unsigned long long>(back) >> 32)),
                    static_cast<unsigned>(width) << 2));
        if ((static_cast<unsigned>(top) &
             static_cast<unsigned>(top >> 32)) == 0xffffffffu) {
            const unsigned long long mask =
                ::nfs::runtime::ShiftLeft64(
                    1u, 0u, static_cast<unsigned>(width) << 2) -
                1u;
            value &= mask;
        }
    }

    if ((flags & 0x400u) != 0u && static_cast<long long>(value) < 0) {
        value = 0u - value;
        flags |= 0x100u;
    }
    int left = precision;
    if (left < 0) {
        left = 1;
    } else {
        flags &= ~0x8u;
    }
    if (value == 0u) {
        prefixLength = 0;
    }

    // 0x00462F13..0x00462F97: the digits, right to left, with the
    // locale's separator every group size digits under '$'.
    const unsigned short locale =
        Locale(environment);
    const bool grouping = (flags & 0x2000u) != 0u &&
                          static_cast<signed char>(locale >> 8) > 0;
    int grouped = 0;
    for (;;) {
        const int before = left;
        left = before - 1;
        if (before <= 0 && value == 0u) {
            break;
        }
        if (grouping) {
            const unsigned short now =
                Locale(environment);
            ++grouped;
            if (grouped > static_cast<signed char>(now >> 8)) {
                *cursor = static_cast<char>(now);
                --cursor;
                grouped = 1;
            }
        }
        char digit = static_cast<char>(
            DivideRemainder(value, radix) + 0x30u);
        if (digit > '9') {
            digit = static_cast<char>(digit + hexAdd);
        }
        *cursor = digit;
        --cursor;
    }
    precision = left;

    textLength = static_cast<int>(buffer + 0x3e - cursor);
    if ((flags & 0x200u) != 0u &&
        (textLength == 0 || cursor[1] != '0')) {
        *cursor = '0';
        --cursor;
        ++textLength;
    }
    text = cursor + 1;
    return;
}

void FormatOperation::ConvertFloating() {
    auto& flags = conversion.flags;
    auto& precision = conversion.precision;
    auto& text = conversion.text;
    auto& textLength = conversion.textLength;
    auto& prefix = conversion.prefix;
    auto& prefixLength = conversion.prefixLength;
    const double input = args.Number();
    // FLD quiets a signalling NaN before the original nonpopping QWORD FST.
    std::uint64_t bits = __builtin_bit_cast(std::uint64_t, input);
    if ((bits & 0x7ff0000000000000ULL) == 0x7ff0000000000000ULL &&
        (bits & 0xfffffffffffffULL)) bits |= 0x8000000000000ULL;
    flags |= 0x400u;
    const unsigned high = static_cast<unsigned>(bits >> 32);
    if ((high & 0x7ff00000u) == 0x7ff00000u) {
        // The original classifies the high word alone, even for tiny payloads.
        text = high == 0xfff00000u ? environment.negativeInfinity :
               high == 0x7ff00000u ? environment.positiveInfinity : environment.nan;
        if (text) { textLength = 7; return; }
    }
    floating.resize(static_cast<std::size_t>(precision < 0 ? 3 : precision) + 768u);
    char* const buffer = floating.data();
    math::WithPrecision([&]<class Real>() {
        const auto R = [](math::Calculation x) {
#if defined(__i386__)
            // PC24/53 changes the precision of long-double operations too.
            // An extended store/reload keeps GCC from proving loop bounds
            // using the type's nominal 64-bit significand at -O3.
            volatile math::Calculation rounded = x;
            return rounded;
#else
            return math::RoundCalculation<Real>(x);
#endif
        };
        math::Calculation value = input;
        math::Calculation scale = 1;
        int exponent = 0;
        buffer[0] = '0';
        text = buffer + 1;
        char* cursor = buffer + 1;
        if (value < 0) { value = -value; flags |= 0x100u; }
        if (precision == -1) precision = 3;
        const bool exponential = (flags & 0x800u) != 0;
        if (exponential && value != 0) {
            if (value >= 1) {
                do { value = R(value * math::Calculation(0.1)); ++exponent; } while (value >= 1);
                do { value = R(value * 10); --exponent; } while (value < 1);
            } else if (value < 1) {
                do { value = R(value * 10); --exponent; } while (value < 1);
            }
        } else {
            if (1 < value) {
                // The x87 scale can briefly exceed DBL_MAX before the
                // following tenth brings it back. Keep that power of two
                // outside the binary64 significand for this one step.
                int scaleShift = 0;
                do {
#if defined(__x86_64__)
                    if (scale > 0x1.9999999999999p1020) {
                        scale *= 0.125;
                        scaleShift = 3;
                    }
#endif
                    scale = R(scale * 10);
                    ++exponent;
                } while (!scaleShift && scale < value);
                if (scaleShift) {
                    scale = R(scale * math::Calculation(0.1));
                    scale = math::NativeLdexp(scale, scaleShift);
                    --exponent;
                    scaleShift = 0;
                    // The ordinary adjustment below has already happened.
                    goto scaled;
                }
            }
            if (scale > value) { scale = R(scale * math::Calculation(0.1)); --exponent; }
        }
scaled:
        int place = exponent + 1;
        const bool grouping = (flags & 0x2000u) && environment.groupSize > 0;
        const char point = (flags & 0x2000u) ? static_cast<char>(environment.decimalPoint) : '.';
        if (scale < 1) *cursor++ = '0';
        else {
            do {
                if (grouping) {
                    const auto size = environment.groupSize;
                    if (place % size == 0 && place != exponent + 1)
                        *cursor++ = static_cast<char>(environment.separator);
                    --place;
                }
                const auto quotient = R(value / scale);
                const signed char digit = static_cast<signed char>(math::IntegerConversion::ToInt64(quotient));
                *cursor++ = static_cast<char>(static_cast<unsigned char>(digit) + 0x30u);
                value = R(value - R(math::Calculation(digit) * scale));
                scale = R(scale * math::Calculation(0.1));
            } while (scale >= 1);
            if (cursor == text) *cursor++ = '0';
        }
        const int digits = precision;
        if (digits != 0 || (flags & 0x80u)) *cursor++ = point;
        if (digits != 0) {
            precision = 0;
            int left = digits;
            do {
                value = R(value * 10);
                const signed char digit = static_cast<signed char>(math::IntegerConversion::ToInt64(value));
                *cursor++ = static_cast<char>(static_cast<unsigned char>(digit) + 0x30u);
                value = R(value - math::Calculation(digit));
            } while (--left);
        }
        precision = static_cast<int>(unsigned(precision) - 1u);
        if (R(value * 10) >= 5) {
            const char separator = static_cast<char>(environment.separator);
            char* digit = cursor - 1;
            for (;;) {
                const char at = *digit;
                if (at == '9') { *digit-- = '0'; continue; }
                if (at == point || (grouping && at == separator)) { --digit; continue; }
                break;
            }
            *digit = static_cast<char>(*digit + 1);
            if (digit < buffer + 1) text = buffer;
        }
        if (exponential) {
            *cursor++ = prefix[0];
            if (exponent < 0) { exponent = -exponent; *cursor = '-'; }
            else *cursor = '+';
            const int hundreds = exponent / 100;
            cursor[1] = static_cast<char>(hundreds + 0x30);
            ++cursor;
            exponent += static_cast<signed char>(hundreds) * -100;
            const int tens = exponent / 10;
            ++cursor;
            const int units = exponent - static_cast<signed char>(tens) * 10;
            *cursor++ = static_cast<char>(tens + 0x30);
            prefixLength = 0;
            *cursor++ = static_cast<char>(units % 10 + 0x30);
        }
        textLength = static_cast<int>(cursor - text);
    });
    std::memcpy(this->buffer, buffer, 0x40);
}

void FormatOperation::ConvertFixed() {
    auto& flags = conversion.flags;
    auto& precision = conversion.precision;
    auto& text = conversion.text;
    auto& textLength = conversion.textLength;
    // Preserve the backward 16.16 algorithm while providing enough scratch
    // for the requested precision in the native argument interface.
    fixed.resize(static_cast<std::size_t>(precision < 0 ? 2 : precision) + 64u);
    char* const buffer = fixed.data();
    const std::size_t endOffset = fixed.size() - 2;
    unsigned number = args.Word();
    flags |= 0x400u;
    char* cursor = buffer + endOffset;
    if (number >= 0x7fffffffu) {
        number = ~number + 1u;
        flags |= 0x100u;
    }
    unsigned whole = number >> 16;
    unsigned fraction = number & 0xffffu;
    if (precision < 0) {
        precision = 2;
    }
    const int digits = precision;
    if (fraction != 0u || digits != 0) {
        cursor = buffer + endOffset + 1 - digits;
        if (digits > 0) {
            int left = digits;
            precision = 0;
            do {
                if (fraction < 0x10000u) {
                    fraction *= 10u;
                }
                unsigned digit = 0u;
                unsigned step = 0u;
                do {
                    step += 0x10000u;
                    ++digit;
                } while (step <= fraction);
                --digit;
                *cursor = static_cast<char>(digit + 0x30u);
                fraction += (0u - digit) << 16;
                ++cursor;
            } while (--left != 0);
        }
        // 0x00463427..0x00463452 pads the rest with '0' when the
        // fraction ran out early, but its count is zero on every
        // path that reaches it (0x004633E8 clears it before the
        // loop, the loop is skipped only when it is not positive).
        *cursor = '\0';
        cursor += -1 - digits;
        *cursor = '.';
        --cursor;
        if (fraction != 0u) {  // 0x00463467: round on the next digit
            if (fraction < 0x10000u) {
                fraction *= 10u;
            }
            int next = 0;
            unsigned step = 0u;
            do {
                step += 0x10000u;
                ++next;
            } while (step <= fraction);
            --next;
            if (next >= 5) {
                char* last = buffer + endOffset;
                if (*last == '9') {
                    for (;;) {
                        const bool atPoint = last[-1] == '.';
                        *last = '0';
                        if (atPoint) {
                            ++whole;  // 0x004634EE
                            goto wholePart;
                        }
                        const char before = last[-1];
                        --last;
                        if (before != '9') {
                            break;
                        }
                    }
                }
                *last = static_cast<char>(*last + 1);
            }
        }
    }
wholePart:  // 0x004634B4
    if (whole != 0u) {
        do {
            *cursor = static_cast<char>(whole % 10u + 0x30u);
            whole /= 10u;
            --cursor;
        } while (whole != 0u);
    } else {
        *cursor = '0';
        --cursor;
    }
    textLength = static_cast<int>(buffer + endOffset - cursor);
    text = cursor + 1;
    return;
}

void FormatOperation::ConvertVector() {
    auto& precision = conversion.precision;
    auto& width = conversion.width;
    auto& flags = conversion.flags;
    if (precision < 0 && width == 0) {
        precision = 2;
        width = 8;
    }
    const int arity = static_cast<signed char>(*format) - 0x30;
    const std::size_t component = std::max<std::size_t>(
        static_cast<unsigned>(width), static_cast<unsigned>(precision < 0 ? 3 : precision) + 50u);
    std::vector<char> vectorStorage(arity >= 2 && arity <= 4 ? (component + 1u) * arity + 3u : 64u);
    char* const vector = vectorStorage.data();
    if (arity >= 2 && arity <= 4) {
        const float* values = static_cast<const float*>(args.Pointer());
        if (!environment.readable(values)) {
            const char* from = environment.badPointer;
            char* out = vector;
            do { *out++ = *from; } while (*from++);
        } else {
            GameFormatArgument elements[12];
            for (int i = 0; i < arity; ++i) {
                elements[i * 3] = GameFormatArgument::Word(width);
                elements[i * 3 + 1] = GameFormatArgument::Word(precision);
                elements[i * 3 + 2] = GameFormatArgument::Number(values[i]);
            }
            GameFormatArguments nested(elements);
            const char* pattern = arity == 2 ? "[%*.*f,%*.*f]" : arity == 3 ? "[%*.*f,%*.*f,%*.*f]" : "[%*.*f,%*.*f,%*.*f,%*.*f]";
            if (timing) FormatGameString(vector, pattern, nested, environment, *timing);
            else {
                GameFormatSink output{vector, 0x7fffffff, 0, {}, 0};
                FormatGameText(output, pattern, nested, environment);
            }
        }
    }
    const int length =
        static_cast<int>(std::strlen(vector));
    Stuff(
        sink, reinterpret_cast<const unsigned char*>(vector),
        length, &count, environment);
    flags |= 0x1000u;
    ++format;
    return;
}

void FormatOperation::ConvertString() {
    auto& precision = conversion.precision;
    auto& text = conversion.text;
    auto& textLength = conversion.textLength;
    const char* word = static_cast<const char*>(args.Pointer());
    text = word;
    if (word == nullptr) {
        text = environment.nullString;
        word = text;
    } else if (!environment.readable(word)) {
        text = environment.badPointer;
        word = text;
    }
    int left = precision;
    if (left < 0) {
        left = 0x7fffffff;
    }
    const char* end = word;
    for (;;) {

        const char at = *end;
        ++end;
        if (at == '\0') {
            break;
        }
        const int before = left;
        --left;
        if (before == 0) {
            break;
        }
    }
    if (end != word) {
        textLength = static_cast<int>(end - text) - 1;
    }
    return;
}

void FormatOperation::EmitLiteral(char ch) {
    if (sink->console != 0) {
        environment.console->Append(ch);
        ++count;
    } else if (count < static_cast<int>(
                           static_cast<unsigned>(sink->limit) - 1u)) {
        if (sink->buffer != nullptr) {
            *sink->buffer = ch;
            ++sink->buffer;
        }
        ++count;
    }
}

void FormatOperation::EmitConversion() {
    auto& flags = conversion.flags;
    auto& prefix = conversion.prefix;
    auto& prefixLength = conversion.prefixLength;
    auto& width = conversion.width;
    auto& text = conversion.text;
    auto& textLength = conversion.textLength;
    if ((flags & 0x1000u) != 0u) {
        return;
    }
    if ((flags & 0x400u) != 0u) {
        if ((flags & 0x100u) != 0u) {
            prefix[0] = '-';
            prefixLength = 1;
        } else if ((flags & 0x1u) != 0u) {
            prefix[0] = '+';
            prefixLength = 1;
        } else if ((flags & 0x2u) != 0u) {
            prefix[0] = ' ';
            prefixLength = 1;
        }
    }
    int pad = static_cast<int>(static_cast<unsigned>(width) -
                               static_cast<unsigned>(prefixLength) -
                               static_cast<unsigned>(textLength));
    if (pad < 0) {
        pad = 0;
    } else if (pad != 0 && (flags & 0xcu) == 0u) {
        do {
            PutPad(sink, ' ', count, environment);
        } while (--pad != 0);
        pad = -1;
    }
    if (prefixLength != 0) {
        Stuff(
            sink, reinterpret_cast<const unsigned char*>(prefix),
            prefixLength, &count, environment);
    }
    if (pad > 0 && (flags & 0x4u) == 0u) {
        do {
            PutPad(sink, '0', count, environment);
        } while (--pad != 0);
        pad = -1;
    }
    Stuff(
        sink, reinterpret_cast<const unsigned char*>(text),
        textLength, &count, environment);
    if (pad > 0) {
        do {
            PutPad(sink, ' ', count, environment);
        } while (--pad != 0);
    }
}

int FormatOperation::Finish() {
    // 0x00462B57..0x00462BA3: flush what the console ring holds, terminate.
    if (sink->console != 0) {
        environment.console->FlushPending();
    }
    if (sink->buffer != nullptr && count != -1) {
        *sink->buffer = '\0';
    }
    return count;
}


} // namespace
int FormatGameText(GameFormatSink& sink, const char* format, GameFormatArguments& arguments,
                   const GameFormatEnvironment& environment, GameFormatTiming* timing) {
    return FormatOperation(sink, format, arguments, environment, timing).Execute();
}
} // namespace nfs::memory
