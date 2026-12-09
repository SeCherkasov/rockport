#include "game/string/numbers/native_decimal_parser.h"
#include "game/string/numbers/decimal_lexeme.h"
#include <bit>
#include <cerrno>
#include <charconv>
#include <cstdint>
#include <system_error>
#include <xmmintrin.h>

namespace nfs::str::numbers {
bool DecimalWhitespace(const DecimalRuntime& runtime, unsigned char c) {
    return runtime.whitespace ? runtime.whitespace(runtime.context, c) :
        c == ' ' || (c >= '\t' && c <= '\r');
}
namespace {
struct DecimalToken {
    const char* end;
    unsigned __int128 coefficient;
    std::int64_t exponent;
    bool negative;
    bool digits;
};
// Only the original lexical state machine is retained. The bounded integer
// coefficient normalizes classified bytes (including non-ASCII digit hooks);
// it is never an extended floating-point value. from_chars owns conversion.
DecimalToken Scan(const char* text, const DecimalRuntime& runtime) {
    const DecimalClassification classification{runtime.context, runtime.digit ? runtime.digit :
        [](void*, unsigned char c) { return c >= '0' && c <= '9'; }, runtime.point};
    auto lexeme = ScanDecimalLexeme(text, 0, classification);
    signed char* const kept = lexeme.digits;
    unsigned count = lexeme.count;
    int adjust = lexeme.adjust;
    if (count > 24) {
        // The CRT tests the retained 24th digit, not the discarded 25th.
        if (kept[23] >= 5) ++kept[23];
        count = 24;
        ++adjust;
    }
    while (count && kept[count - 1] == 0) { --count; ++adjust; }
    unsigned __int128 coefficient = 0;
    // GatherDigits overwrites the accumulator's upper 16 bits with its
    // exponent after normalization. Classified non-ASCII bytes can overflow
    // the 80-bit integer coefficient; preserve that bounded wrap as well.
    constexpr unsigned __int128 mask = (static_cast<unsigned __int128>(1) << 80) - 1;
    for (unsigned i = 0; i != count; ++i) {
        const unsigned digit = static_cast<unsigned>(static_cast<int>(kept[i]));
        coefficient = (coefficient * 10 + digit) & mask;
    }
    return {lexeme.end, coefficient, std::int64_t(lexeme.exponentSign) * lexeme.exponent + adjust,
            lexeme.sign != 0, lexeme.sawDigits};
}
void RangeError(const DecimalRuntime& runtime) {
    if (runtime.rangeError) runtime.rangeError(runtime.context);
    else errno = ERANGE;
}
}
double ParseDecimalDouble(const char* text, const char** stopped,
                          const DecimalRuntime& runtime) {
    const char* start = text;
    while (DecimalWhitespace(runtime, static_cast<unsigned char>(*start))) ++start;
    const auto token = Scan(start, runtime);
    if (stopped) *stopped = token.end;
    if (!token.digits) {
        if (stopped) *stopped = text;
        return 0;
    }
    if (!token.coefficient)
        return std::bit_cast<double>(token.negative ? UINT64_C(0x8000000000000000) : UINT64_C(0));

    // A maximum of 25 coefficient digits and a signed exponent fit without
    // allocation, independently of the original string's length.
    char normalized[64];
    char* end = normalized + 32;
    char* first = end;
    auto coefficient = token.coefficient;
    // ScaleByPowerOfTen(keepGuard=0) discards coefficient bits below the
    // leading 64 before any nonzero decimal scale is applied (0x7E6E60).
    if (token.exponent != 0) {
        auto high = coefficient >> 64;
        unsigned drop = 0;
        while (high) { ++drop; high >>= 1; }
        coefficient = (coefficient >> drop) << drop;
    }
    const auto normalizedCoefficient = coefficient;
    do { *--first = char('0' + coefficient % 10); coefficient /= 10; } while (coefficient);
    const unsigned coefficientDigits = unsigned(end - first);
    const auto order = token.exponent + coefficientDigits - 1;
    *end++ = 'e';
    end = std::to_chars(end, normalized + sizeof(normalized), token.exponent).ptr;
    double value = 0;
    // Native from_chars may use SSE arithmetic on its short-input path.
    // The CRT conversion is integer-only: suppress its newly introduced
    // exceptions and restore the caller's exact MXCSR control/status word.
    const unsigned savedMxcsr = _mm_getcsr();
    _mm_setcsr((savedMxcsr | _MM_MASK_MASK) & ~_MM_EXCEPT_MASK);
    const auto parsed = std::from_chars(first, end, value, std::chars_format::scientific);
    _mm_setcsr(savedMxcsr);
    if (parsed.ec == std::errc::result_out_of_range) {
        const double answer = order >= 0 ?
            std::bit_cast<double>(*start == '-' ? UINT64_C(0xfff0000000000000) : UINT64_C(0x7ff0000000000000)) : 0.0;
        RangeError(runtime);
        if (order >= 0) return answer;
        // TextDoubleParser flushes all underflows, including negative ones,
        // to positive zero. A parsed negative zero above retains its sign.
        return 0;
    }
    auto bits = std::bit_cast<std::uint64_t>(value);
    // 0x7DE3F0 rounds exact binary midpoints toward zero. Test only exact
    // dyadic midpoints with a bounded integer factorization; conversion of
    // all other values remains the native binary64 from_chars operation.
    auto odd = normalizedCoefficient;
    while ((odd & 1) == 0) odd >>= 1;
    if (token.exponent >= 0 && token.exponent <= 24) {
        for (int i = 0; i != token.exponent && odd < (static_cast<unsigned __int128>(1) << 54); ++i) odd *= 5;
    } else if (token.exponent < 0 && token.exponent >= -42) {
        for (int i = 0; i != -token.exponent; ++i) {
            if (odd % 5) { odd = 0; break; }
            odd /= 5;
        }
    } else odd = 0;
    if (odd >= (static_cast<unsigned __int128>(1) << 53) &&
        odd < (static_cast<unsigned __int128>(1) << 54) && (odd & 2)) {
        --bits;
        value = std::bit_cast<double>(bits);
    }
    // CRT detects underflow after a 53-bit normal-significand rounding,
    // before producing a binary64 subnormal. Its lower normal boundary is
    // (2^54 - 1) * 2^-1076, rather than binary64's half-subnormal boundary.
    // At most 25 coefficient digits exist; the remaining boundary digits
    // are nonzero, so equality with this prefix is still below the boundary.
    constexpr char normalBoundary[] = "22250738585072012595738212570";
    bool belowNormal = order < -308;
    if (order == -308 && bits == UINT64_C(0x0010000000000000)) {
        belowNormal = true;
        for (unsigned i = 0; i != coefficientDigits; ++i) {
            if (first[i] != normalBoundary[i]) {
                belowNormal = first[i] < normalBoundary[i];
                break;
            }
        }
    }
    if ((bits & UINT64_C(0x7ff0000000000000)) == 0 || belowNormal) {
        RangeError(runtime);
        return 0;
    }
    return token.negative ? -value : value;
}
} // namespace nfs::str::numbers
