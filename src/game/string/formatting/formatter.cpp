#include "game/runtime/diagnostics/diagnostic_report.h"
#include "game/runtime/unsigned_division.h"
#include "game/runtime/locale/character_conversion.h"
#include "game/string/numbers/float_format_callbacks.h"
#include "game/string/formatting/formatter.h"
#include "game/string/formatting/guarded_format_scratch.h"
#include "game/string/formatting/null_argument_text.h"
#include "game/string/formatting/printf_parse_table.h"
#include "game/string/byte_string.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The CRT's formatter behind printf and its kin (debug build of output.c).

namespace nfs::str::format {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

enum FormatFlags : unsigned {
    ShowSign = 0x1, SignSpace = 0x2, LeftAligned = 0x4, ZeroPadded = 0x8,
    LongArgument = 0x10, ShortArgument = 0x20, SignedNumber = 0x40,
    AlternateForm = 0x80, Negative = 0x100, OctalPrefix = 0x200,
    WideArgument = 0x800, Integer64 = 0x8000,
};
enum ParseState : int {
    Literal = 0, StartSpecifier = 1, Flags = 2, Width = 3,
    StartPrecision = 4, Precision = 5, ArgumentSize = 6, Conversion = 7,
};

// 0x007D1390, 3272 bytes. Walks the format through the state machine of
// the shared printf parse table and writes to the stream; answers the
// number of characters written. Looks like the CRT's _output. Cdecl, bare
// `ret`. Locals the original keeps across specifiers (text, textlen,
// radix, hexadd, capexp) are kept across them here too.
int PrintfFormatter::Write(file::Stream* stream, const char* format, char* args) {
    GuardedFormatScratch<char[0x200]> scratch;
    auto& buffer = scratch.Buffer();
    int charsout = 0;
    int state = Literal;
    void* heapbuf = nullptr;
    int textlen = 0;
    char* text = nullptr;
    int textiswide = 0;
    int capexp = 0;
    int no_output = 0;
    int fldwidth = 0;
    int prefixlen = 0;
    unsigned flags = 0;
    int precision = 0;
    int radix = 0;
    int hexadd = 0;
    char prefix[2];
    char narrow[8];
    unsigned value[2];
    prefix[0] = 0;
    prefix[1] = 0;
    signed char ch;

    for (;;) {
        // 0x007D13C3..0x007D1476: next character, class, state.
        ch = static_cast<signed char>(*format);
        ++format;
        if (ch == 0 || charsout < 0) {
            break;
        }
        state = NextPrintfParseState(ch, state);

        switch (state) {
        case Literal:
        normal:
            // 0x007D147D: a plain character; a lead byte takes the next
            // one with it (asserted not to be the terminator).
            textiswide = 0;
            if ((Global<const unsigned short*>(NFS_AT(data_00907294))
                     [static_cast<unsigned char>(ch)] & 0x8000u) != 0) {
                StreamTextWriter::Put(
                    static_cast<char>(ch), stream, &charsout);
                ch = static_cast<signed char>(*format);
                ++format;
                if (ch == 0) {
                    if (::nfs::runtime::DiagnosticReport::Report(
                            2, reinterpret_cast<const char*>(NFS_AT(rdata_008BCCBC)),
                            0x192, nullptr,
                            reinterpret_cast<const char*>(NFS_AT(rdata_008BCCC8))) ==
                        1) {
                        __asm__ volatile("int3");
                    }
                }
            }
            StreamTextWriter::Put(
                static_cast<char>(ch), stream, &charsout);
            break;

        case StartSpecifier:
            // 0x007D1515: '%' starts a specifier.
            capexp = 0;
            no_output = 0;
            fldwidth = 0;
            prefixlen = 0;
            flags = 0;
            precision = -1;
            textiswide = 0;
            break;

        case Flags:
            // 0x007D1548: flag characters, table 0x007D2078.
            switch (ch) {
            case '-':
                flags |= LeftAligned;
                break;
            case '+':
                flags |= ShowSign;
                break;
            case ' ':
                flags |= SignSpace;
                break;
            case '#':
                flags |= AlternateForm;
                break;
            case '0':
                flags |= ZeroPadded;
                break;
            default:
                break;
            }
            break;

        case Width:
            // 0x007D15BE: the field width, '*' from the arguments.
            if (ch == '*') {
                fldwidth = ArgumentWords::TakeWord(&args);
                if (fldwidth < 0) {
                    flags |= LeftAligned;
                    fldwidth = static_cast<int>(
                        0u - static_cast<unsigned>(fldwidth));
                }
            } else {
                fldwidth = static_cast<int>(
                    static_cast<unsigned>(fldwidth) * 10u +
                    static_cast<unsigned>(static_cast<int>(ch)) - 0x30u);
            }
            break;

        case StartPrecision:
            // 0x007D160B: '.'
            precision = 0;
            break;

        case Precision:
            // 0x007D1617: the precision, '*' from the arguments.
            if (ch == '*') {
                precision =
                    ArgumentWords::TakeWord(&args);
                if (precision < 0) {
                    precision = -1;
                }
            } else {
                precision = static_cast<int>(
                    static_cast<unsigned>(precision) * 10u +
                    static_cast<unsigned>(static_cast<int>(ch)) - 0x30u);
            }
            break;

        case ArgumentSize:
            // 0x007D165A: size prefixes, table 0x007D20A1.
            switch (ch) {
            case 'l':
                flags |= LongArgument;
                break;
            case 'I':
                // 0x007D16A5..0x007D1752: I64, I32, or a bare I before
                // d/i/o/u/x/X; anything else prints the I as text.
                if (format[0] == '6' && format[1] == '4') {
                    format += 2;
                    flags |= Integer64;
                } else if (format[0] == '3' && format[1] == '2') {
                    format += 2;
                    flags &= ~Integer64;
                } else if (format[0] == 'd' || format[0] == 'i' ||
                           format[0] == 'o' || format[0] == 'u' ||
                           format[0] == 'x' || format[0] == 'X') {
                } else {
                    state = Literal;
                    goto normal;
                }
                break;
            case 'h':
                flags |= ShortArgument;
                break;
            case 'w':
                flags |= WideArgument;
                break;
            default:
                break;
            }
            break;

        case Conversion:
            // 0x007D1775: the conversion, table 0x007D20E4.
            switch (ch) {
            case 'C':
                if ((flags & (WideArgument | ShortArgument | LongArgument)) == 0) {
                    flags |= WideArgument;
                }
                [[fallthrough]];
            case 'c':
                // 0x007D17C8: one character, wide ones narrowed.
                if ((flags & (WideArgument | LongArgument)) != 0) {
                    const unsigned short wide =
                        ArgumentWords::TakeHalf(&args);
                    textlen = runtime::CharacterConversion::ToNarrow(
                        buffer, wide);
                    if (textlen < 0) {
                        no_output = 1;
                    }
                } else {
                    buffer[0] = static_cast<char>(
                        ArgumentWords::TakeWord(&args));
                    textlen = 1;
                }
                text = buffer;
                break;

            case 'Z': {
                // 0x007D1843: a counted string (length word at +0, buffer
                // at +4); a missing one prints the narrow null spelling.
                void* counted = reinterpret_cast<void*>(
                    ArgumentWords::TakeWord(&args));
                if (counted == nullptr || At<char*>(counted, 0x4) == nullptr) {
                    text = const_cast<char*>(NarrowNullArgument());
                    textlen =
                        ::nfs::str::bytes::Length(text);
                } else if ((flags & WideArgument) != 0) {
                    text = At<char*>(counted, 0x4);
                    textlen = static_cast<int>(At<short>(counted, 0x0)) / 2;
                    textiswide = 1;
                } else {
                    textiswide = 0;
                    text = At<char*>(counted, 0x4);
                    textlen = static_cast<int>(At<short>(counted, 0x0));
                }
                break;
            }

            case 'S':
                if ((flags & (WideArgument | ShortArgument | LongArgument)) == 0) {
                    flags |= WideArgument;
                }
                [[fallthrough]];
            case 's': {
                // 0x007D18EF: a string up to the precision, with a null
                // spelling in the selected character width.
                int left = precision == -1 ? 0x7fffffff : precision;
                text = reinterpret_cast<char*>(
                    ArgumentWords::TakeWord(&args));
                if ((flags & (WideArgument | LongArgument)) != 0) {
                    if (text == nullptr) {
                        text = reinterpret_cast<char*>(
                            const_cast<unsigned short*>(WideNullArgument()));
                    }
                    textiswide = 1;
                    const unsigned short* walk =
                        reinterpret_cast<const unsigned short*>(text);
                    while (left-- != 0 && *walk != 0) {
                        ++walk;
                    }
                    textlen = static_cast<int>(
                                  reinterpret_cast<const char*>(walk) -
                                  text) >> 1;
                } else {
                    if (text == nullptr) {
                        text = const_cast<char*>(NarrowNullArgument());
                    }
                    const char* walk = text;
                    while (left-- != 0 && *walk != 0) {
                        ++walk;
                    }
                    textlen = static_cast<int>(walk - text);
                }
                break;
            }

            case 'n': {
                // 0x007D19F5: store the count so far, a short under 'h'.
                void* where = reinterpret_cast<void*>(
                    ArgumentWords::TakeWord(&args));
                if ((flags & ShortArgument) != 0) {
                    *static_cast<short*>(where) =
                        static_cast<short>(charsout);
                } else {
                    *static_cast<int*>(where) = charsout;
                }
                no_output = 1;
                break;
            }

            case 'E':
            case 'G':
                capexp = 1;
                ch = static_cast<signed char>(ch + 0x20);
                [[fallthrough]];
            case 'e':
            case 'f':
            case 'g': {
                // 0x007D1A52..0x007D1B90: floating point through the
                // converter cells; a precision over 0xA3 asks the debug
                // heap for room ("output.c", line 0x300).
                flags |= SignedNumber;
                text = buffer;
                if (precision < 0) {
                    precision = 6;
                } else if (precision == 0 && ch == 'g') {
                    precision = 1;
                } else if (precision > 0x200) {
                    precision = 0x200;
                }
                if (precision > 0xa3) {
                    heapbuf = ::nfs::memory::runtime::Allocate(static_cast<unsigned>(precision + 0x15d));
                    if (heapbuf != nullptr) {
                        text = static_cast<char*>(heapbuf);
                    } else {
                        precision = 0xa3;
                    }
                }
                const unsigned long long argument = ArgumentWords::TakePair(&args);
                value[0] = static_cast<unsigned>(argument);
                value[1] = static_cast<unsigned>(argument >> 32);
                numbers::FormatterCallbacks().convert(
                    value, text, static_cast<int>(ch), precision, capexp);
                if ((flags & AlternateForm) != 0 && precision == 0) {
                    numbers::FormatterCallbacks().ensureDecimalPoint(text);
                }
                if (ch == 'g' && (flags & AlternateForm) == 0) {
                    numbers::FormatterCallbacks().stripTrailingZeros(text);
                }
                if (*text == '-') {
                    flags |= Negative;
                    ++text;
                }
                textlen = ::nfs::str::bytes::Length(text);
                break;
            }

            case 'd':
            case 'i':
                flags |= SignedNumber;
                radix = 10;
                goto integer;
            case 'u':
                radix = 10;
                goto integer;
            case 'p':
                precision = 8;
                [[fallthrough]];
            case 'X':
                hexadd = 7;
                goto hex;
            case 'x':
                hexadd = 0x27;
            hex:
                // 0x007D1BCD: radix 16, "0x"/"0X" under '#'.
                radix = 16;
                if ((flags & AlternateForm) != 0) {
                    prefix[0] = '0';
                    prefix[1] = static_cast<char>(hexadd + 0x51);
                    prefixlen = 2;
                }
                goto integer;
            case 'o':
                radix = 8;
                if ((flags & AlternateForm) != 0) {
                    flags |= OctalPrefix;
                }
            integer: {
                // 0x007D1C14..0x007D1CC5: fetch the argument by size.
                unsigned long long fetched;
                if ((flags & Integer64) != 0) {
                    fetched =
                        ArgumentWords::TakePair(&args);
                } else if ((flags & ShortArgument) != 0) {
                    if ((flags & SignedNumber) != 0) {
                        fetched = static_cast<unsigned long long>(
                            static_cast<long long>(static_cast<short>(
                                ArgumentWords::TakeWord(
                                    &args))));
                    } else {
                        fetched = static_cast<unsigned short>(
                            ArgumentWords::TakeWord(
                                &args));
                    }
                } else if ((flags & SignedNumber) != 0) {
                    fetched = static_cast<unsigned long long>(
                        static_cast<long long>(
                            ArgumentWords::TakeWord(
                                &args)));
                } else {
                    fetched = static_cast<unsigned>(
                        ArgumentWords::TakeWord(&args));
                }
                // 0x007D1CC5..0x007D1D8C: sign, width of the number, the
                // precision, and the digits backwards from buffer[0x1FF].
                unsigned long long number;
                if ((flags & SignedNumber) != 0 &&
                    static_cast<long long>(fetched) < 0) {
                    number = 0ull - fetched;
                    flags |= Negative;
                } else {
                    number = fetched;
                }
                if ((flags & Integer64) == 0) {
                    number &= 0xffffffffull;
                }
                if (precision < 0) {
                    precision = 1;
                } else {
                    flags &= ~ZeroPadded;
                    if (precision > 0x200) {
                        precision = 0x200;
                    }
                }
                if (number == 0) {
                    prefixlen = 0;
                }
                char* const end = buffer + sizeof buffer;
                text = end;
                const unsigned long long by =
                    static_cast<unsigned long long>(
                        static_cast<long long>(radix));
                while (precision-- > 0 || number != 0) {
                    int digit = static_cast<int>(
                                    ::nfs::runtime::UnsignedDivision::Remainder(number, by)) +
                                0x30;
                    number =
                        ::nfs::runtime::UnsignedDivision::Quotient(number, by);
                    if (digit > 0x39) {
                        digit += hexadd;
                    }
                    *--text = static_cast<char>(digit);
                }
                // 0x007D1E28: the length, and the leading '0' of '#o'.
                textlen = static_cast<int>(end - text);
                if ((flags & OctalPrefix) != 0 &&
                    (textlen == 0 || *text != '0')) {
                    --text;
                    *text = '0';
                    ++textlen;
                }
                break;
            }

            default:
                break;
            }

            // 0x007D1E6D..0x007D2023: sign prefix, padding, the text.
            if (no_output == 0) {
                if ((flags & SignedNumber) != 0) {
                    if ((flags & Negative) != 0) {
                        prefix[0] = '-';
                        prefixlen = 1;
                    } else if ((flags & ShowSign) != 0) {
                        prefix[0] = '+';
                        prefixlen = 1;
                    } else if ((flags & SignSpace) != 0) {
                        prefix[0] = ' ';
                        prefixlen = 1;
                    }
                }
                const int padding = static_cast<int>(
                    static_cast<unsigned>(fldwidth) -
                    static_cast<unsigned>(textlen) -
                    static_cast<unsigned>(prefixlen));
                if ((flags & (LeftAligned | ZeroPadded)) == 0) {
                    StreamTextWriter::Repeat(
                        ' ', padding, stream, &charsout);
                }
                StreamTextWriter::Write(
                    prefix, prefixlen, stream, &charsout);
                if ((flags & ZeroPadded) != 0 && (flags & LeftAligned) == 0) {
                    StreamTextWriter::Repeat(
                        '0', padding, stream, &charsout);
                }
                if (textiswide != 0 && textlen > 0) {
                    // 0x007D1F4D..0x007D1FE0: wide text, one character at
                    // a time; a failed or empty narrowing stops.
                    const unsigned short* walk =
                        reinterpret_cast<const unsigned short*>(text);
                    int count = textlen;
                    while (count-- != 0) {
                        const unsigned short wide = *walk;
                        const int length =
                            runtime::CharacterConversion::ToNarrow(
                                narrow, wide);
                        ++walk;
                        if (length <= 0) {
                            break;
                        }
                        StreamTextWriter::Write(
                            narrow, length, stream, &charsout);
                    }
                } else {
                    StreamTextWriter::Write(
                        text, textlen, stream, &charsout);
                }
                if ((flags & LeftAligned) != 0) {
                    StreamTextWriter::Repeat(
                        ' ', padding, stream, &charsout);
                }
            }
            // 0x007D2026: the heap buffer of a long float goes back.
            if (heapbuf != nullptr) {
                ::nfs::memory::runtime::Release(heapbuf);
                heapbuf = nullptr;
            }
            break;

        default:
            break;
        }
    }

    return scratch.PreserveResult(charsout);
}

}  // namespace nfs::str::format

NFS_BIND_CODE(0x007d1390, nfs::str::format::PrintfFormatter::Write);
NFS_DIAGNOSTIC_CODE(0x007d1390, nfs::str::format::PrintfFormatter::Write);
