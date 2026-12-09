#include "game/runtime/unsigned_division.h"
#include "game/runtime/locale/character_conversion.h"
#include "game/string/numbers/float_format_callbacks.h"
#include "game/string/formatting/formatter.h"
#include "game/string/formatting/guarded_format_scratch.h"
#include "game/string/formatting/null_argument_text.h"
#include "game/string/formatting/printf_parse_table.h"
#include "game/memory/runtime_memory.h"
#include "game/string/byte_string.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep50 {
}  // namespace nfs::sweep50



// FormatWide, EA library unit 28.

// The CRT's wide formatted-output engine, debug build (unassigned_26).

namespace nfs::str::format {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Flags of the conversion, as in the CRT's output.c.
constexpr int kSign = 0x1;
constexpr int kSignSpace = 0x2;
constexpr int kLeft = 0x4;
constexpr int kLeadZero = 0x8;
constexpr int kLong = 0x10;
constexpr int kShort = 0x20;
constexpr int kSigned = 0x40;
constexpr int kAlternate = 0x80;
constexpr int kNegative = 0x100;
constexpr int kForceOctal = 0x200;
constexpr int kWideChar = 0x800;
constexpr int kInt64 = 0x8000;

}  // namespace

// 0x0085F200, 3198 bytes. _woutput: walks the shared printf parse table
// and writes to `stream` through write_char/write_multi_char/write_string.
// Type letters: C/c, Z, S/s, n, E/G/e/f/g (through _cfltcvt, with a
// _malloc_dbg buffer above precision 0xA3), d/i/u/o/x/X/p (through
// _aullrem/_aulldiv on 64 bits); an unknown type letter still writes the
// previous text, which lives across iterations. Size prefixes I64, I32, h,
// l, w; an `I` not followed by 64, 32 or an integer letter is written as a
// plain character. Stops at the terminator or once the count goes negative
// and answers the count. The /GS check leaves the full result in EAX.
int WidePrintfFormatter::Write(file::Stream* stream, const unsigned short* format,
                      char* arguments) {
    union FormatBuffer {
        char narrow[0x200];
        unsigned short wide[0x200];
    };
    GuardedFormatScratch<FormatBuffer> scratch;
    auto& buffer = scratch.Buffer();
    int textLength = 0;
    int written = 0;
    int state = 0;
    void* heapBlock = nullptr;
    unsigned short ch = 0;
    int flags = 0;
    int fieldWidth = 0;
    int precision = 0;
    int prefixLength = 0;
    int noOutput = 0;
    int capitals = 0;
    int bufferIsWide = 0;
    int radix = 0;
    int hexAdd = 0;
    unsigned short prefix[2] = {0, 0};
    const void* text = nullptr;
    unsigned short wideChar = 0;

    const auto writeChar = [&](unsigned short value) {
        WideStreamTextWriter::Put(value, stream, &written);
    };
    const auto writeRepeat = [&](unsigned short value, int count) {
        WideStreamTextWriter::Repeat(value, count, stream,
                                                        &written);
    };
    const auto writeText = [&](const void* value, int count) {
        WideStreamTextWriter::Write(static_cast<const unsigned short*>(value), count, stream,
                                                      &written);
    };
    const auto nextWord = [&]() {
        return ArgumentWords::TakeWord(&arguments);
    };

    for (;;) {
        ch = *format;
        ++format;
        if (ch == 0 || written < 0) {
            break;
        }
        state = NextPrintfParseState(ch, state);
        const unsigned kind = static_cast<unsigned>(state);
        if (kind > 7u) {
            continue;
        }

        if (kind == 0u) {
            bufferIsWide = 1;
            writeChar(ch);
            continue;
        }
        if (kind == 1u) {
            capitals = 0;
            noOutput = 0;
            fieldWidth = 0;
            prefixLength = 0;
            flags = 0;
            precision = -1;
            bufferIsWide = 0;
            continue;
        }
        if (kind == 2u) {
            switch (ch) {
                case 0x20: flags |= kSignSpace; break;
                case 0x23: flags |= kAlternate; break;
                case 0x2b: flags |= kSign; break;
                case 0x2d: flags |= kLeft; break;
                case 0x30: flags |= kLeadZero; break;
                default: break;
            }
            continue;
        }
        if (kind == 3u) {
            if (ch == 0x2a) {
                fieldWidth = nextWord();
                if (fieldWidth < 0) {
                    flags |= kLeft;
                    fieldWidth = -fieldWidth;
                }
            } else {
                fieldWidth = fieldWidth * 10 + ch - 0x30;
            }
            continue;
        }
        if (kind == 4u) {
            precision = 0;
            continue;
        }
        if (kind == 5u) {
            if (ch == 0x2a) {
                precision = nextWord();
                if (precision < 0) {
                    precision = -1;
                }
            } else {
                precision = precision * 10 + ch - 0x30;
            }
            continue;
        }
        if (kind == 6u) {
            switch (ch) {
                case 0x49:  // 'I'
                    if (format[0] == 0x36 && format[1] == 0x34) {
                        format += 2;
                        flags |= kInt64;
                    } else if (format[0] == 0x33 && format[1] == 0x32) {
                        format += 2;
                        flags &= ~kInt64;
                    } else if (format[0] == 0x64 || format[0] == 0x69 ||
                               format[0] == 0x6f || format[0] == 0x75 ||
                               format[0] == 0x78 || format[0] == 0x58) {
                    } else {
                        // 0x0085F546: back to the plain-character state.
                        state = 0;
                        bufferIsWide = 1;
                        writeChar(ch);
                    }
                    break;
                case 0x68: flags |= kShort; break;
                case 0x6c: flags |= kLong; break;
                case 0x77: flags |= kWideChar; break;
                default: break;
            }
            continue;
        }

        // State 7: the type letter.
        bool integer = false;
        switch (ch) {
            case 0x43:  // 'C'
                if ((flags & (kShort | kLong | kWideChar)) == 0) {
                    flags |= kShort;
                }
                [[fallthrough]];
            case 0x63: {  // 'c'
                bufferIsWide = 1;
                const unsigned short value =
                    static_cast<unsigned short>(nextWord());
                if ((flags & kShort) != 0) {
                    char single[2];
                    single[0] = static_cast<char>(value & 0xff);
                    single[1] = 0;
                    if (::nfs::runtime::CharacterConversion::ToWide(
                            buffer.wide, single,
                            NFS_OBJ(data_00907258)) < 0) {
                        noOutput = 1;
                    }
                } else {
                    buffer.wide[0] = value;
                }
                text = buffer.wide;
                textLength = 1;
                break;
            }
            case 0x5a: {  // 'Z'
                const unsigned char* const counted =
                    reinterpret_cast<const unsigned char*>(nextWord());
                if (counted == nullptr ||
                    *reinterpret_cast<void* const*>(counted + 4) == nullptr) {
                    text = NarrowNullArgument();
                    textLength = ::nfs::str::bytes::Length(
                        static_cast<const char*>(text));
                } else if ((flags & kWideChar) != 0) {
                    text = *reinterpret_cast<void* const*>(counted + 4);
                    textLength =
                        *reinterpret_cast<const short*>(counted) / 2;
                    bufferIsWide = 1;
                } else {
                    bufferIsWide = 0;
                    text = *reinterpret_cast<void* const*>(counted + 4);
                    textLength = *reinterpret_cast<const short*>(counted);
                }
                break;
            }
            case 0x53:  // 'S'
                if ((flags & (kShort | kLong | kWideChar)) == 0) {
                    flags |= kShort;
                }
                [[fallthrough]];
            case 0x73: {  // 's'
                int limit = precision == -1 ? 0x7fffffff : precision;
                const void* value =
                    reinterpret_cast<const void*>(nextWord());
                if ((flags & kShort) != 0) {
                    if (value == nullptr) {
                        value = NarrowNullArgument();
                    }
                    text = value;
                    const unsigned char* cursor =
                        static_cast<const unsigned char*>(value);
                    const unsigned short* const types =
                        Global<const unsigned short*>(NFS_AT(data_00907294));
                    for (textLength = 0; textLength < limit &&
                                         static_cast<signed char>(*cursor) != 0;
                         ++textLength) {
                        if ((types[*cursor] & 0x8000) != 0) {
                            ++cursor;
                        }
                        ++cursor;
                    }
                } else {
                    if (value == nullptr) {
                        value = WideNullArgument();
                    }
                    text = value;
                    bufferIsWide = 1;
                    const unsigned short* cursor =
                        static_cast<const unsigned short*>(value);
                    while (limit-- != 0 && *cursor != 0) {
                        ++cursor;
                    }
                    textLength =
                        static_cast<int>(
                            reinterpret_cast<const char*>(cursor) -
                            static_cast<const char*>(value)) >> 1;
                }
                break;
            }
            case 0x6e: {  // 'n'
                void* const target = reinterpret_cast<void*>(nextWord());
                if ((flags & kShort) != 0) {
                    *static_cast<short*>(target) =
                        static_cast<short>(written);
                } else {
                    *static_cast<int*>(target) = written;
                }
                noOutput = 1;
                break;
            }
            case 0x45:  // 'E'
            case 0x47:  // 'G'
                capitals = 1;
                ch = static_cast<unsigned short>(ch + 0x20);
                [[fallthrough]];
            case 0x65:  // 'e'
            case 0x66:  // 'f'
            case 0x67: {  // 'g'
                flags |= kSigned;
                char* digits = buffer.narrow;
                if (precision < 0) {
                    precision = 6;
                } else if (precision == 0 && ch == 0x67) {
                    precision = 1;
                } else if (precision > 0x200) {
                    precision = 0x200;
                }
                if (precision > 0xa3) {
                    heapBlock = memory::runtime::Allocate(static_cast<unsigned>(precision + 0x15d));
                    if (heapBlock != nullptr) {
                        digits = static_cast<char*>(heapBlock);
                    } else {
                        precision = 0xa3;
                    }
                }
                const unsigned long long argument = ArgumentWords::TakePair(&arguments);
                unsigned value[2] = {
                    static_cast<unsigned>(argument),
                    static_cast<unsigned>(argument >> 32),
                };
                numbers::FormatterCallbacks().convert(
                    value, digits, static_cast<signed char>(ch), precision,
                    capitals);
                if ((flags & kAlternate) != 0 && precision == 0) {
                    numbers::FormatterCallbacks().ensureDecimalPoint(digits);
                }
                if (ch == 0x67 && (flags & kAlternate) == 0) {
                    numbers::FormatterCallbacks().stripTrailingZeros(digits);
                }
                if (*digits == 0x2d) {
                    flags |= kNegative;
                    ++digits;
                }
                text = digits;
                textLength =
                    ::nfs::str::bytes::Length(digits);
                break;
            }
            case 0x64:  // 'd'
            case 0x69:  // 'i'
                flags |= kSigned;
                radix = 10;
                integer = true;
                break;
            case 0x75:  // 'u'
                radix = 10;
                integer = true;
                break;
            case 0x70:  // 'p'
                precision = 8;
                [[fallthrough]];
            case 0x58:  // 'X'
            case 0x78:  // 'x'
                hexAdd = ch == 0x78 ? 0x27 : 7;
                radix = 16;
                if ((flags & kAlternate) != 0) {
                    prefix[0] = 0x30;
                    prefix[1] = static_cast<unsigned short>(hexAdd + 0x51);
                    prefixLength = 2;
                }
                integer = true;
                break;
            case 0x6f:  // 'o'
                radix = 8;
                if ((flags & kAlternate) != 0) {
                    flags |= kForceOctal;
                }
                integer = true;
                break;
            default:
                break;
        }

        if (integer) {
            long long number;
            if ((flags & kInt64) != 0) {
                number =
                    ArgumentWords::TakePair(&arguments);
            } else if ((flags & kShort) != 0) {
                if ((flags & kSigned) != 0) {
                    number = static_cast<short>(nextWord());
                } else {
                    number = static_cast<unsigned short>(nextWord());
                }
            } else if ((flags & kSigned) != 0) {
                number = nextWord();
            } else {
                number = static_cast<unsigned>(nextWord());
            }
            unsigned long long magnitude;
            if ((flags & kSigned) != 0 && number < 0) {
                magnitude = 0ull - static_cast<unsigned long long>(number);
                flags |= kNegative;
            } else {
                magnitude = static_cast<unsigned long long>(number);
            }
            if ((flags & kInt64) == 0) {
                magnitude &= 0xffffffffull;
            }
            if (precision < 0) {
                precision = 1;
            } else {
                flags &= ~kLeadZero;
                if (precision > 0x200) {
                    precision = 0x200;
                }
            }
            if (magnitude == 0) {
                prefixLength = 0;
            }
            char* const end = buffer.narrow + sizeof buffer.narrow;
            char* cursor = end;
            const unsigned long long divisor =
                static_cast<unsigned long long>(static_cast<long long>(radix));
            while (precision-- > 0 || magnitude != 0) {
                int digit = static_cast<int>(
                                ::nfs::runtime::UnsignedDivision::Remainder(
                                    magnitude, divisor)) +
                            0x30;
                magnitude = ::nfs::runtime::UnsignedDivision::Quotient(
                    magnitude, divisor);
                if (digit > 0x39) {
                    digit += hexAdd;
                }
                *--cursor = static_cast<char>(digit);
            }
            textLength = static_cast<int>(end - cursor);
            if ((flags & kForceOctal) != 0 &&
                (textLength == 0 || *cursor != 0x30)) {
                --cursor;
                *cursor = 0x30;
                ++textLength;
            }
            text = cursor;
        }

        // 0x0085FC9D: the output of one conversion.
        if (noOutput == 0) {
            if ((flags & kSigned) != 0) {
                if ((flags & kNegative) != 0) {
                    prefix[0] = 0x2d;
                    prefixLength = 1;
                } else if ((flags & kSign) != 0) {
                    prefix[0] = 0x2b;
                    prefixLength = 1;
                } else if ((flags & kSignSpace) != 0) {
                    prefix[0] = 0x20;
                    prefixLength = 1;
                }
            }
            const int padding = fieldWidth - textLength - prefixLength;
            if ((flags & (kLeft | kLeadZero)) == 0) {
                writeRepeat(0x20, padding);
            }
            writeText(prefix, prefixLength);
            if ((flags & kLeadZero) != 0 && (flags & kLeft) == 0) {
                writeRepeat(0x30, padding);
            }
            if (bufferIsWide == 0 && textLength > 0) {
                const char* cursor = static_cast<const char*>(text);
                int left = textLength;
                while (left-- > 0) {
                    const int used = ::nfs::runtime::CharacterConversion::ToWide(
                        &wideChar, cursor, NFS_OBJ(data_00907258));
                    if (used <= 0) {
                        break;
                    }
                    writeChar(wideChar);
                    cursor += used;
                }
            } else {
                writeText(text, textLength);
            }
            if ((flags & kLeft) != 0) {
                writeRepeat(0x20, padding);
            }
        }
        if (heapBlock != nullptr) {
            ::nfs::memory::runtime::Release(heapBlock);
            heapBlock = nullptr;
        }
    }
    return scratch.PreserveResult(written);
}

}  // namespace nfs::str::format


NFS_BIND_CODE(0x0085f200, nfs::str::format::WidePrintfFormatter::Write);
NFS_DIAGNOSTIC_CODE(0x0085f200, nfs::str::format::WidePrintfFormatter::Write);
