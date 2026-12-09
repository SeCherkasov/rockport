#if defined(__x86_64__)
#include <cmath>
namespace nfs::math {
double RoundUpSse2(const double& value) {
    return std::ceil(value);
}
double RoundDownSse2(const double& value) {
    return std::floor(value);
}
double ExponentialSse2(const double& value) {
    return std::exp(value);
}
}

#else
#include <emmintrin.h>

#include "game/math/scalar/sse2_math_tables.h"
#include "game/runtime/diagnostics/math_errors.h"

// SSE2 kernels behind the typed rounding and exponential functions.
// Keep the arithmetic and status-flag order of the original instructions.

namespace nfs::math {
namespace {

// Load through an opaque address so the compiler cannot fold the SSE2
// arithmetic. In particular, the extreme-value products set MXCSR flags.
template <class T>
inline const T* OperandAddress(const T* address) {
    __asm__("" : "+r"(address));
    return address;
}

__attribute__((target("sse2"))) inline __m128d LoadPair(
    const sse2_tables::DoubleLanes& lanes) {
    return _mm_load_pd(OperandAddress(lanes.values));
}

__attribute__((target("sse2"))) inline __m128d LoadSingle(const double& value) {
    return _mm_load_sd(OperandAddress(&value));
}

__attribute__((target("sse2"))) inline __m128i LoadWords(
    const sse2_tables::WordLanes& lanes) {
    return _mm_load_si128(
        reinterpret_cast<const __m128i*>(OperandAddress(lanes.values)));
}

// `movq [esp+4], xmm; fld qword [esp+4]`: the low lane is the answer.
__attribute__((target("sse2"))) inline double LowLane(__m128d lanes) {
    double answer;
    _mm_storel_pd(&answer, lanes);
    return answer;
}

// The argument's own slot as `movq xmm0, [esp+4]` reads it.
__attribute__((target("sse2"))) inline __m128i LoadArgument(
    const double* slot) {
    return _mm_loadl_epi64(reinterpret_cast<const __m128i*>(slot));
}

}  // namespace

// 0x007C9880, after the control checks in RoundUp:
//   0x007C98C0..0x007C98EF -- eax = sign and biased exponent (bits 52..63),
//     count = 0x433 (0x008B8B90) - exponent (mask 0x008B8BB0), `psubd`;
//     the argument shifted right by it.
//   negative (0x800 set): exponent < 0xBFF -> -0.0 (0x008B8BC0); shifted
//     back left, the truncation, when exponent <= 0xC32; else 0x007C9913.
//   positive (0x007C9942): `cmpnlepd` argument against its truncation;
//     exponent < 0x3FF -> `cmpnlepd` argument against 0.0 (0x008B8BA0)
//     masked with 1.0 (0x008B8B80); exponent > 0x432 -> 0x007C9913; else
//     truncation + (1.0 where the argument is above it).
//   0x007C9913: `ucomisd` the argument with itself; a NaN goes to the
//     report with code 0x3EC and all three pointers on the argument slot;
//     the slot is the answer.
// Cdecl, bare `ret`; the answer in st(0) from `fld qword`.
__attribute__((target("sse2"))) double RoundUpSse2(const double& input) {
    const auto& operands = sse2_tables::kRoundingOperands;
    double value;
    __builtin_memcpy(&value, &input, sizeof(value));
    const __m128i argument = LoadArgument(&value);
    const __m128i high = _mm_srli_epi64(argument, 0x34);
    const int exponent = _mm_cvtsi128_si32(high);
    const __m128i count = _mm_sub_epi32(
        LoadWords(operands.upShiftBias),
        _mm_and_si128(high, LoadWords(operands.upExponentMask)));
    const __m128i shifted = _mm_srl_epi64(argument, count);
    if ((exponent & 0x800) != 0) {
        if (exponent < 0xbff) {
            return operands.upSmallNegativeResult;
        }
        const __m128i truncated = _mm_sll_epi64(shifted, count);
        if (exponent <= 0xc32) {
            return LowLane(_mm_castsi128_pd(truncated));
        }
    } else {
        const __m128d again = _mm_castsi128_pd(LoadArgument(&value));
        const __m128d truncated =
            _mm_castsi128_pd(_mm_sll_epi64(shifted, count));
        __m128d above = _mm_cmpnle_pd(again, truncated);
        // The compare runs before the exponent tests, as in the original
        // (it may raise the invalid flag in MXCSR).
        __asm__ volatile("" : "+x"(above));
        if (exponent < 0x3ff) {
            return LowLane(
                _mm_and_pd(_mm_cmpnle_pd(again, LoadPair(operands.upComparisonZero)),
                           LoadPair(operands.upStep)));
        }
        if (exponent <= 0x432) {
            return LowLane(_mm_add_sd(
                truncated, _mm_and_pd(above, LoadPair(operands.upStep))));
        }
    }
    // 0x007C9913.
    const __m128d kept = _mm_castsi128_pd(argument);
    if (!_mm_ucomieq_sd(kept, kept)) {
        ::nfs::runtime::MathErrors::Report(&value, &value, &value, 0x3ec);
    }
    return value;
}

// 0x007C99D0, 289 bytes. Round down, the mirror of 0x007C9880 with the
// x87 form at 0x007D8B80 and the constants at 0x008B8BD0..0x008B8C10:
//   positive (0x800 clear): exponent < 0x3FF -> +0.0 (`fldz`); exponent
//     > 0x432 -> 0x007C9A63; else the truncation.
//   negative (0x007C9A92): `cmpltpd` argument against its truncation;
//     exponent < 0xBFF -> ((argument < -0.0) | -0.0) & -1.0, from
//     0x008B8C00 and 0x008B8BF0, so -0.0 stays -0.0; exponent > 0xC32 ->
//     0x007C9A63; else truncation - (1.0 where the argument is below).
//   0x007C9A63: as 0x007C9913, with code 0x3ED.
// Cdecl, bare `ret`; the answer in st(0).
__attribute__((target("sse2"))) double RoundDownSse2(const double& input) {
    const auto& operands = sse2_tables::kRoundingOperands;
    double value;
    __builtin_memcpy(&value, &input, sizeof(value));
    const __m128i argument = LoadArgument(&value);
    const __m128i high = _mm_srli_epi64(argument, 0x34);
    const int exponent = _mm_cvtsi128_si32(high);
    const __m128i count = _mm_sub_epi32(
        LoadWords(operands.downShiftBias),
        _mm_and_si128(high, LoadWords(operands.downExponentMask)));
    const __m128i shifted = _mm_srl_epi64(argument, count);
    if ((exponent & 0x800) == 0) {
        if (exponent < 0x3ff) {
            return 0.0;
        }
        const __m128i truncated = _mm_sll_epi64(shifted, count);
        if (exponent <= 0x432) {
            return LowLane(_mm_castsi128_pd(truncated));
        }
    } else {
        const __m128d again = _mm_castsi128_pd(LoadArgument(&value));
        const __m128d truncated =
            _mm_castsi128_pd(_mm_sll_epi64(shifted, count));
        __m128d below = _mm_cmplt_pd(again, truncated);
        // The compare runs before the exponent tests, as in the original.
        __asm__ volatile("" : "+x"(below));
        if (exponent < 0xbff) {
            const __m128d negativeZero = LoadPair(operands.downComparisonZero);
            return LowLane(_mm_and_pd(
                _mm_or_pd(_mm_cmplt_pd(again, negativeZero), negativeZero),
                LoadPair(operands.downSmallNegativeMask)));
        }
        if (exponent <= 0xc32) {
            return LowLane(_mm_sub_sd(
                truncated, _mm_and_pd(below, LoadPair(operands.downStep))));
        }
    }
    // 0x007C9A63.
    const __m128d kept = _mm_castsi128_pd(argument);
    if (!_mm_ucomieq_sd(kept, kept)) {
        ::nfs::runtime::MathErrors::Report(&value, &value, &value, 0x3ed);
    }
    return value;
}


namespace {

// `pextrw r, xmm, 3`: the top sixteen bits of the low lane.
__attribute__((target("sse2"))) inline unsigned TopHalfword(__m128d lanes) {
    return static_cast<unsigned>(
        _mm_extract_epi16(_mm_castpd_si128(lanes), 3));
}

// `movd xmm, r; psllq xmm, 0x34`: a biased exponent as a power of two.
__attribute__((target("sse2"))) inline __m128d PowerOfTwo(int biased) {
    return _mm_castsi128_pd(_mm_slli_epi64(_mm_cvtsi32_si128(biased), 0x34));
}

inline unsigned HighWordOf(const double& value) {
    unsigned word;
    __builtin_memcpy(&word, reinterpret_cast<const char*>(&value) + 4, 4);
    return word;
}

inline unsigned LowWordOf(const double& value) {
    unsigned word;
    __builtin_memcpy(&word, &value, 4);
    return word;
}

}  // namespace

// 0x0086068E, 674 bytes. e to the power of the argument, the SSE2 form.
// Its only caller, 0x00860670, stores the argument (`fstp qword [esp]`)
// and loads xmm0 from that same slot before the call, so the xmm0 the
// original reads on entry is the stack argument this body reads; the
// original reads the stack copy itself on its slow paths (0x008608FE).
//
//   0x0086068E..0x008606D0 -- both lanes the argument; its top halfword
//     without the sign outside 0x3C90..0x408F -> 0x008608FE.
//   0x008606D6..0x00860778 -- n = x * 64/ln2 (0x008C7C50) rounded by the
//     shifter 0x008C7C30; r = x - n * hi (0x008C7C60) - n * lo
//     (0x008C7C70); the table pair at 0x008C7CA0 + 16 * (n & 63); the
//     polynomial with 0x008C7C80 / 0x008C7C90 over both lanes; the scale
//     2^(n >> 6) built in the exponent field (mask 0x008C7C10, bias
//     0x008C7C20, `psllq 0x2e`) and or-ed into the table's high double.
//   k = n >> 6 with k + 0x37E <= 0x77C (unsigned): sum * scale + scale.
//   0x00860793.. -- otherwise on the x87 at 64-bit precision (`or 0x300`
//     on the caller's word): (sum * s1 + s1) * s2 with k split in halves,
//     s1 the table value with the exponent 0x3FF + (k >> 1), s2 = 2^(k -
//     (k >> 1)), stored as a double (`fstp qword`); an exponent field of
//     0x7FF -> report 0xE, of 0 -> report 0xF, else the answer.
//   0x008608FE -- |high word| < 0x40900000: x + 1.0 (0x008C80A0).
//     Finite beyond it: DBL_MAX squared and report 0xE (positive), the
//     smallest normal squared and report 0xF (negative). An infinity
//     answers +Inf (0x008C80C0) or 0.0 (0x008C80C8); a NaN goes to the
//     report with code 0x3EA and itself as the answer.
//   0x00860854 -- the report 0x007D7CB0 with the argument slot twice and
//     a local answer, which is then the answer.
// Cdecl, bare `ret`; the answer in st(0) from `fld qword`.
__attribute__((target("sse2"))) static double ExpSse2(const double& argument) {
    const auto& coefficients = sse2_tables::kCoefficients;
    double value;
    __builtin_memcpy(&value, &argument, sizeof(value));
    const __m128d single = _mm_load_sd(&value);
    const __m128d x = _mm_unpacklo_pd(single, single);
    const unsigned top = TopHalfword(x) & 0x7fffu;
    __m128d outcome;
    int code;
    if ((((0x408fu - top) | (top - 0x3c90u)) & 0x80000000u) == 0) {
        const __m128d shifter = LoadPair(coefficients.roundingBias);
        const __m128d kept =
            _mm_add_pd(_mm_mul_pd(LoadPair(coefficients.inverseStep), x), shifter);
        const __m128d n = _mm_sub_pd(kept, shifter);
        const __m128d high = _mm_mul_pd(LoadPair(coefficients.stepHigh), n);
        const __m128d low = _mm_mul_pd(LoadPair(coefficients.stepLow), n);
        const int bits = _mm_cvtsi128_si32(_mm_castpd_si128(kept));
        const unsigned row = static_cast<unsigned>(bits & 0x3f);
        const int k = bits >> 6;
        const __m128d r = _mm_sub_pd(_mm_sub_pd(x, high), low);
        const __m128d table = LoadPair(coefficients.powers[row]);
        const __m128d odd =
            _mm_add_pd(LoadPair(coefficients.polynomialConstant),
                       _mm_mul_pd(LoadPair(coefficients.polynomialLinear), r));
        __m128d square = _mm_mul_pd(r, r);
        square = _mm_mul_sd(square, square);
        const __m128d head = _mm_add_sd(r, table);
        const __m128i field = _mm_slli_epi64(
            _mm_add_epi64(
                _mm_and_si128(_mm_castpd_si128(kept),
                              LoadWords(coefficients.reductionIndexMask)),
                LoadWords(coefficients.biasedExponent)),
            0x2e);
        const __m128d terms = _mm_mul_pd(square, odd);
        const __m128d partial = _mm_add_sd(head, terms);
        const __m128d scale =
            _mm_or_pd(_mm_unpackhi_pd(table, table),
                      _mm_castsi128_pd(field));
        const __m128d sum =
            _mm_add_sd(_mm_unpackhi_pd(terms, terms), partial);
        if (static_cast<unsigned>(k + 0x37e) <= 0x77cu) {
            return LowLane(_mm_add_sd(_mm_mul_sd(sum, scale), scale));
        }
        // 0x00860793: the scale split in two, applied on the x87.
        const int half = k >> 1;
        const __m128d first = _mm_or_pd(
            _mm_castsi128_pd(_mm_andnot_si128(LoadWords(coefficients.exponentMask),
                                              _mm_castpd_si128(scale))),
            PowerOfTwo(half + 0x3ff));
        const __m128d second = PowerOfTwo(k - half + 0x3ff);
        volatile double sumSlot;
        volatile double firstSlot;
        volatile double secondSlot;
        _mm_storel_pd(const_cast<double*>(&sumSlot), sum);
        _mm_storel_pd(const_cast<double*>(&firstSlot), first);
        _mm_storel_pd(const_cast<double*>(&secondSlot), second);
        unsigned short saved;
        __asm__ volatile("fnstcw %0" : "=m"(saved));
        const unsigned short wide = static_cast<unsigned short>(saved | 0x300);
        __asm__ volatile("fldcw %0" : : "m"(wide) : "memory");
        // Two registers deep, as the original: its callers' callers may
        // keep the rest of the x87 stack.
        const long double firstWide = firstSlot;
        volatile double scaled =
            (sumSlot * firstWide + firstWide) * secondSlot;
        __asm__ volatile("fldcw %0" : : "m"(saved) : "memory");
        // : the stored double, not through the x87.
        outcome = _mm_load_sd(const_cast<const double*>(&scaled));
        // Keep it in an xmm register: a copy through the x87 would raise
        // the denormal flag where the original's  does not.
        __asm__("" : "+x"(outcome));
        const unsigned exponent = TopHalfword(outcome) & 0x7ff0u;
        if (exponent >= 0x7ff0u) {
            code = 0xe;
        } else if (exponent == 0) {
            code = 0xf;
        } else {
            return LowLane(outcome);
        }
    } else {
        // 0x008608FE.
        const unsigned magnitude = HighWordOf(value) & 0x7fffffffu;
        if (magnitude < 0x40900000u) {
            return LowLane(_mm_add_sd(single, LoadSingle(coefficients.one)));
        }
        if (magnitude < 0x7ff00000u) {
            if (HighWordOf(value) < 0x80000000u) {
                const __m128d big = LoadSingle(coefficients.largestNormal);
                outcome = _mm_mul_sd(big, big);
                code = 0xe;
            } else {
                const __m128d tiny = LoadSingle(coefficients.smallestNormal);
                outcome = _mm_mul_sd(tiny, tiny);
                code = 0xf;
            }
        } else if (magnitude > 0x7ff00000u || LowWordOf(value) != 0) {
            outcome = x;
            code = 0x3ea;
        } else if (HighWordOf(value) != 0x7ff00000u) {
            return coefficients.zero;
        } else {
            return coefficients.infinity;
        }
    }
    // : never through the x87, which would quiet
    // a signalling NaN on its way to the report.
    __asm__("" : "+x"(outcome));
    double answer;
    _mm_storel_pd(&answer, outcome);
    ::nfs::runtime::MathErrors::Report(&value, &value, &answer, code);
    return answer;
}

double ExponentialSse2(const double& argument) {
    return ExpSse2(argument);
}

}  // namespace nfs::math

#endif
