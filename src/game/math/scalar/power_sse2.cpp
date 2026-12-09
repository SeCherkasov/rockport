#include "game/math/scalar/power_sse2_tables.h"

#include <emmintrin.h>

#if defined(__i386__)
#include "game/runtime/diagnostics/math_errors.h"
#endif

// The CRT's power of two doubles in its SSE2 form (the __libm_sse2 pow of
// MSVC 2005). Continues msvc/crtsse2.cpp (round up, round down, exp).
//
// Called from the typed dispatcher after both operands have been rounded to
// double, as in the original 0x007CE700.
//
// The body is transcribed operation by operation: every SSE2 operation
// the original runs on a path is run here on the same path, in the same
// width (packed where it is packed), so the answer and the MXCSR flags
// agree. Values that a path computes and then drops still raise their
// flags in the original; `Executed` keeps them alive here. The upper
// lanes the original leaves unset (movlpd, movsd between registers) only
// ever meet bitwise operations and are overwritten before any packed
// arithmetic, so they are not reproduced.
//
// Error codes to the math error report 0x007D7CB0 (runtime/diagnostics/MathErrors):
// 0x18 overflow, 0x19 underflow, 0x1A pow(0, 0), 0x1B zero to a negative
// power, 0x1C a negative base to a fraction or one to an infinity or a
// NaN, 0x1D a NaN to the power zero, 0x3EE a NaN argument. The report
// gets the two argument slots and a local answer, which is the answer.

namespace nfs::math {
namespace {

using namespace power_sse2;

// `movlpd xmm, [addr]`: one double into the low lane, as a quadword --
// never through the coprocessor, which quiets a signalling NaN and flags
// a denormal. The upper lane the original keeps is never read.
__attribute__((target("sse2"))) inline __m128d Slot(const double* slot) {
    return _mm_castsi128_pd(
        _mm_loadl_epi64(reinterpret_cast<const __m128i*>(slot)));
}

__attribute__((target("sse2"))) inline __m128d Single(const double& value) {
    return Slot(&value);
}

// `movapd xmm, [addr]` and the 16-byte memory operands.
__attribute__((target("sse2"))) inline __m128d Pair(const Lanes& lanes) {
    return _mm_load_pd(lanes.values);
}

// `pextrw r, xmm, n`.
template <int N>
__attribute__((target("sse2"))) inline unsigned Halfword(__m128d lanes) {
    return static_cast<unsigned>(
        _mm_extract_epi16(_mm_castpd_si128(lanes), N));
}

// `movd r, xmm`: the low word.
__attribute__((target("sse2"))) inline unsigned LowWord(__m128d lanes) {
    return static_cast<unsigned>(
        _mm_cvtsi128_si32(_mm_castpd_si128(lanes)));
}

// `psrlq` / `psllq` by a constant.
template <int N>
__attribute__((target("sse2"))) inline __m128d ShiftRight(__m128d lanes) {
    return _mm_castsi128_pd(_mm_srli_epi64(_mm_castpd_si128(lanes), N));
}

template <int N>
__attribute__((target("sse2"))) inline __m128d ShiftLeft(__m128d lanes) {
    return _mm_castsi128_pd(_mm_slli_epi64(_mm_castpd_si128(lanes), N));
}

// `psllq xmm, xmm`: by the low quadword of the count.
__attribute__((target("sse2"))) inline __m128d ShiftLeftBy(__m128d lanes,
                                                           __m128d count) {
    return _mm_castsi128_pd(_mm_sll_epi64(_mm_castpd_si128(lanes),
                                          _mm_castpd_si128(count)));
}

// `movd xmm, r`.
__attribute__((target("sse2"))) inline __m128d FromWord(unsigned word) {
    return _mm_castsi128_pd(_mm_cvtsi32_si128(static_cast<int>(word)));
}

// `pshufd xmm, xmm, 0xEE` (both lanes the high one) and `0x44` (both
// lanes the low one).
__attribute__((target("sse2"))) inline __m128d HighTwice(__m128d lanes) {
    return _mm_castsi128_pd(
        _mm_shuffle_epi32(_mm_castpd_si128(lanes), 0xee));
}

__attribute__((target("sse2"))) inline __m128d LowTwice(__m128d lanes) {
    return _mm_castsi128_pd(
        _mm_shuffle_epi32(_mm_castpd_si128(lanes), 0x44));
}

// `xorpd xmm, xmm; pinsrw xmm, r, 3`: a double from its top halfword.
__attribute__((target("sse2"))) inline __m128d FromTop(unsigned halfword) {
    return _mm_castsi128_pd(_mm_insert_epi16(
        _mm_setzero_si128(), static_cast<int>(halfword), 3));
}

// `pcmpeqd xmm, xmm; pmovmskb r, xmm`.
__attribute__((target("sse2"))) inline unsigned EqualMask(__m128d left,
                                                          __m128d right) {
    return static_cast<unsigned>(_mm_movemask_epi8(_mm_cmpeq_epi32(
        _mm_castpd_si128(left), _mm_castpd_si128(right))));
}

// A value the original computes and then drops still raised its flags in
// MXCSR; this keeps the operation in the code.
inline void Executed() {}

template <class... T>
__attribute__((target("sse2"))) inline void Executed(__m128d& value,
                                                     T&... rest) {
    __asm__ volatile("" : "+x"(value));
    Executed(rest...);
}

// One of the two words of an argument slot, as `mov r, [esp+N]` reads it.
inline unsigned WordOf(const double* slot, unsigned index) {
    unsigned word;
    __builtin_memcpy(&word, reinterpret_cast<const char*>(slot) + 4 * index,
                     4);
    return word;
}

// `movlpd [esp+4], xmm0; fld qword [esp+4]`. Pinned where the original
// loads it: a load hoisted above the last test would flag a denormal
// on the way to the report.
__attribute__((target("sse2"))) inline double LowLane(__m128d lanes) {
    Executed(lanes);
    double answer;
    _mm_storel_pd(&answer, lanes);
    return answer;
}

// 0x007CEF21 -- the local answer and the code to the report, whose answer
// slot is then loaded. One block, as in the original: every error path
// comes here.
__attribute__((target("sse2"), noinline)) double Report_7ce719(
    double* x, double* y, __m128d answer, int code) {
    // Straight from the register: a copy through the x87 would flag a
    // denormal before the report does.
    Executed(answer);
    double slot;
    _mm_storel_pd(&slot, answer);
#if defined(__i386__)
    ::nfs::runtime::MathErrors::Report(x, y, &slot, code);
#else
    // The native math module returns the algorithm's numerical answer. The
    // historical CRT callback packet remains part of the i686 runtime ABI.
    (void)x; (void)y; (void)code;
#endif
    return slot;
}

// The registers the log's table walk starts from (0x007CE719..0x007CE76B
// and again 0x007CEBE8..0x007CEC27 for a scaled denormal base).
struct Walk7ce719 {
    __m128d shifted;  // xmm0: the base shifted right by 0x2C
    __m128d base;     // xmm4
    __m128d first;    // xmm5: the first reciprocal
    __m128d sums;     // xmm6: the first pair of log terms
    __m128d reduced;  // xmm7: the mantissa times the first reciprocal
};

// The mantissa as 1.m (mask 0x008BCAD0, 1.0 at 0x008BCAE0); its top eight
// bits, rounded to even, pick the reciprocal at 0x008B9240 and the log
// pair at 0x008B9650. `magnitude` drops the sign first (0x007CEBF0).
__attribute__((target("sse2"))) Walk7ce719 StartWalk_7ce719(__m128d value,
                                                            bool magnitude) {
    Walk7ce719 walk;
    __m128d mantissa = _mm_and_pd(Single(MantissaMask.values[0]), value);
    walk.base = value;
    walk.shifted =
        magnitude ? ShiftRight<0x2c>(_mm_and_pd(value, Pair(MagnitudeMask)))
                  : ShiftRight<0x2c>(value);
    unsigned row = Halfword<0>(walk.shifted);
    mantissa = _mm_or_pd(mantissa, Single(UnitLanes.values[0]));
    row = ((row & 0xffu) + 1u) & 0x1feu;
    walk.reduced = _mm_mul_sd(mantissa, Single(CoarseReciprocals[row >> 1]));
    walk.first = Single(CoarseReciprocals[row >> 1]);
    walk.sums = Pair(CoarseLogTerms[row >> 1]);
    return walk;
}

// 0x007CEF21 with code 0x18: the overflow, signed by `sign`
// (0x007CF19D).
__attribute__((target("sse2"))) double Overflow_7ce719(double* x, double* y,
                                                       unsigned sign) {
    const __m128d answer =
        sign != 0 ? Single(NegativeInfinity) : Single(PositiveInfinity);
    return Report_7ce719(x, y, answer, 0x18);
}

// 0x007CF17A: the smallest normal squared, the sign or-ed in, code 0x19.
__attribute__((target("sse2"))) double Underflow_7ce719(double* x,
                                                        double* y,
                                                        unsigned sign) {
    __m128d answer = Single(SmallestNormal);
    answer = _mm_mul_sd(answer, answer);
    answer = _mm_or_pd(answer, ShiftLeft<0x2d>(FromWord(sign)));
    return Report_7ce719(x, y, answer, 0x19);
}

// 0x007CEE2C: the exponent is an infinity or a NaN. `low` and `high` are
// edx and ecx as the two ways in leave them: they only take the
// one-to-an-infinity exit (0x007CEF0A) when they are the words of -1.0.
__attribute__((target("sse2"))) double InfiniteExponent_7ce719(
    double* x, double* y, unsigned low, unsigned high) {
    const __m128d exponent = Slot(y);
    const __m128d fraction = _mm_and_pd(Single(MantissaMask.values[0]), exponent);
    if ((EqualMask(_mm_setzero_pd(), fraction) & 0xffu) != 0xffu) {
        // 0x007CEEA5: a NaN exponent.
        return Report_7ce719(x, y, _mm_add_sd(exponent, exponent), 0x3ee);
    }
    const unsigned negative = Halfword<3>(exponent) & 0x8000u;
    const __m128d base = Slot(x);
    if ((low | (high ^ 0xbff00000u)) == 0) {
        // 0x007CEF0A: -1.0 to an infinity, the NaN at 0x008BCB60.
        return Report_7ce719(
            x, y, _mm_add_sd(Slot(y), Single(InvalidPower.values[0])), 0x1c);
    }
    const bool large = (Halfword<3>(base) & 0x7ff0u) >= 0x3ff0u;
    if (negative == 0) {
        return large ? PositiveInfinity : 0.0;
    }
    return large ? 0.0 : PositiveInfinity;
}

// 0x007CEC47: the base is a zero. `high` is eax (the base's high word,
// or zero from 0x007CED91), `odd` ecx (0x40000 for an odd integer
// exponent).
__attribute__((target("sse2"))) double ZeroBase_7ce719(double* x, double* y,
                                                       unsigned high,
                                                       unsigned odd) {
    const unsigned sign = high & (odd << 0xd);
    if ((WordOf(y, 1) & 0x80000000u) != 0) {
        // 0x007CEC56: an infinity, and 1.0 / base for its flag only.
        const __m128d answer =
            ShiftLeft<0x20>(FromWord(0x7ff00000u | sign));
        __m128d reciprocal =
            _mm_div_sd(Single(UnitLanes.values[0]), Slot(x));
        Executed(reciprocal);
        return Report_7ce719(x, y, answer, 0x1b);
    }
    if (sign != 0) {
        return NegativeZero;
    }
    return 0.0;
}

// 0x007CE796..0x007CF241: the log of the base in pieces, times the
// exponent, and two to that power. `walk` as StartWalk_7ce719 leaves it,
// `sign` 0x40000 for a negative base to an odd power, `bias` the exponent
// bias the walk subtracts (0x3FE7F, 0xBFE7F with the sign, 0x43E7F for a
// base scaled by 2^64).
__attribute__((target("sse2"))) double PowerOf_7ce719(double* x, double* y,
                                                      Walk7ce719 walk,
                                                      unsigned sign,
                                                      unsigned bias) {
    __m128d r0 = _mm_castsi128_pd(_mm_srli_epi64(
        _mm_sub_epi64(_mm_castpd_si128(walk.shifted),
                      _mm_cvtsi32_si128(static_cast<int>(bias))),
        8));
    r0 = _mm_cvtepi32_pd(_mm_castpd_si128(r0));
    __m128d r1 = Single(HighPartMask);
    __m128d r3 = walk.reduced;
    __m128d r7 = ShiftRight<0x26>(walk.reduced);
    unsigned row = Halfword<0>(r7);
    __m128d r4 = _mm_and_pd(walk.base, Pair(MantissaMask));
    __m128d r5 = walk.first;
    __m128d r6 = walk.sums;
    row = ((row & 0xffu) + 1u) & 0x1feu;
    r3 = _mm_mul_sd(r3, Single(FineReciprocals[row >> 1]));
    r5 = _mm_mul_sd(r5, Single(FineReciprocals[row >> 1]));
    r6 = _mm_add_pd(r6, Pair(FineLogTerms[row >> 1]));
    r4 = _mm_or_pd(r4, Pair(UnitLanes));
    r6 = _mm_add_sd(r6, r0);
    r1 = _mm_and_pd(r1, r4);
    __m128d r2 = r3;
    row = Halfword<0>(ShiftRight<0x1f>(r3));
    r0 = Single(HighPartMask);
    r4 = _mm_sub_sd(r4, r1);
    r7 = Single(NegativeLogCorrection);
    row = ((row & 0x1ffu) + 1u) & 0x3feu;
    r5 = _mm_mul_sd(r5, Single(ResidualReciprocals[row >> 1]));
    r2 = _mm_mul_sd(r2, Single(ResidualReciprocals[row >> 1]));
    r6 = _mm_add_pd(r6, Pair(ResidualLogTerms[row >> 1]));
    r0 = _mm_and_pd(r0, r5);
    r5 = _mm_sub_sd(r5, r0);
    r7 = _mm_add_sd(r7, r2);
    r3 = _mm_move_sd(r3, r0);
    r0 = _mm_mul_sd(r0, r1);
    r1 = _mm_mul_sd(r1, r5);
    r3 = _mm_mul_sd(r3, r4);
    r2 = _mm_sub_sd(r2, r0);
    r4 = _mm_mul_sd(r4, r5);
    r0 = _mm_move_sd(r0, r6);
    r2 = _mm_sub_sd(r2, r1);
    r6 = _mm_add_sd(r6, r7);
    r1 = Slot(y);
    unsigned top = Halfword<3>(r1);
    r2 = _mm_sub_sd(r2, r3);
    r0 = _mm_sub_sd(r0, r6);
    r3 = Single(HighPartMask);
    unsigned logTop = Halfword<3>(r6);
    r2 = _mm_sub_sd(r2, r4);
    r4 = _mm_move_sd(r4, r6);
    r0 = _mm_add_sd(r0, r7);
    r7 = _mm_sub_sd(r7, r2);
    r6 = _mm_sub_sd(r6, r2);
    r7 = _mm_unpacklo_pd(r7, r7);
    top &= 0x7ff0u;
    if (top >= 0x7ff0u) {
        Executed(r0, r2, r4, r6, r7);
        // 0x007CEDD8. The base is positive and normal on every way in
        // (0x007CE780), so its high word is never 0xBFF00000 and the
        // branch to 0x007CEE0A cannot be taken; it is not written.
        const unsigned low = WordOf(x, 0);
        if (low != 0) {
            return InfiniteExponent_7ce719(x, y, logTop, sign);
        }
        const unsigned high = WordOf(x, 1);
        if (high == 0x3ff00000u) {
            // 0x007CEF0A: one to an infinity or a NaN.
            return Report_7ce719(
                x, y, _mm_add_sd(Slot(y), Single(InvalidPower.values[0])),
                0x1c);
        }
        return InfiniteExponent_7ce719(x, y, high, sign);
    }
    unsigned scale = top - 0x3ff0u + (logTop & 0x7ff0u);
    unsigned range = (0x40a0u - scale) | (scale - 0x3c70u);
    if (range >= 0x80000000u) {
        // 0x007CF1C1: the exponents' sum was out of range; the product
        // itself decides.
        r4 = _mm_mul_pd(LowTwice(r1), r6);
        Executed(r0, r2, r4, r6, r7);
        scale = Halfword<3>(r4) & 0x7ff0u;
        range = (0x40a0u - scale) | (scale - 0x3c70u);
        if (range >= 0x80000000u) {
            if (scale - 0x3c70u >= 0x80000000u) {
                // A tiny product: +-1.0.
                return LowLane(ShiftLeft<0x2d>(FromWord(sign | 0x1ff80u)));
            }
            // 0x007CF215: large; the log's sign against the exponent's.
            const unsigned logSign =
                (Halfword<3>(Slot(x)) & 0x7ff0u) - 0x3ff0u;
            if (((Halfword<3>(r1) ^ logSign) & 0x8000u) != 0) {
                return Underflow_7ce719(x, y, sign);
            }
            return Overflow_7ce719(x, y, sign);
        }
    }
    // 0x007CE8E8: the log times the exponent, split in halves.
    r4 = _mm_sub_sd(r4, r6);
    r2 = _mm_sub_sd(r2, r4);
    r4 = Single(HighPartMask);
    r3 = _mm_and_pd(r3, r1);
    r4 = _mm_and_pd(r4, r6);
    r0 = _mm_sub_sd(r0, r2);
    r2 = FromTop(0x4060u);
    r5 = _mm_move_sd(r5, r3);
    r3 = _mm_mul_sd(r3, r4);
    r6 = _mm_sub_sd(r6, r4);
    r1 = _mm_sub_sd(r1, r5);
    r3 = _mm_mul_sd(r3, r2);
    r5 = _mm_mul_sd(r5, r6);
    r2 = Pair(LogPolynomialFirst);
    r4 = _mm_mul_sd(r4, r1);
    const unsigned n = static_cast<unsigned>(_mm_cvtsd_si32(r3));
    r6 = _mm_mul_sd(r6, r1);
    r1 = Pair(LogPolynomialSecond);
    r5 = _mm_add_sd(r5, r4);
    r4 = HighTwice(r6);
    r5 = _mm_add_sd(r5, r6);
    const unsigned bounds = (0x1ff7fu - n) | (n + 0x1e1ffu);
    unsigned word = sign;
    unsigned edi = 0;
    unsigned shift = 0;
    const bool scaled = static_cast<int>(bounds) <= 0;
    unsigned index;
    if (!scaled) {
        word = ((word + n) & 0xffffff80u) + 0x1ff80u;
        index = n & 0x7fu;
    } else {
        Executed(r0, r1, r2, r3, r4, r5, r7);
        // 0x007CEF51: the power of two leaves the normal range.
        if (static_cast<int>(n) > 0) {
            if (n >= 0x40000u) {
                return Overflow_7ce719(x, y, sign);
            }
            index = n & 0x7fu;
            word += 0x3ff00u;
            shift = (n - 0x80u) & 0xffffff80u;
            edi = 0x3ff0u;
        } else {
            if (static_cast<int>(n) <= static_cast<int>(0xfffc0200u)) {
                return Underflow_7ce719(x, y, sign);
            }
            index = n & 0x7fu;
            word += 0x80u;
            shift = (n & 0xffffff80u) + 0x3fe80u;
            edi = 0;
        }
    }
    // 0x007CE97D / 0x007CEFA4: two to the fraction by the table at
    // 0x008BC2C0 and the polynomial at 0x008BCB00 / 0x008BCB10.
    r4 = _mm_add_sd(r4, r0);
    r0 = _mm_move_sd(r0, r3);
    r3 = _mm_add_sd(r3, Single(RoundingBias.values[0]));
    r2 = _mm_mul_pd(r2, r7);
    r3 = _mm_sub_sd(r3, Single(RoundingBias.values[0]));
    r7 = _mm_mul_pd(r7, r7);
    r0 = _mm_sub_sd(r0, r3);
    r3 = Pair(FractionalPowersOfTwo[index]);
    r6 = Pair(ExpPolynomialFirst);
    r1 = _mm_mul_pd(r1, r7);
    r2 = _mm_add_pd(r2, r1);
    r1 = HighTwice(r2);
    r2 = _mm_mul_sd(r2, r7);
    r7 = FromTop(0x3f80u);
    r2 = _mm_add_sd(r2, r1);
    r2 = _mm_add_sd(r2, r4);
    r4 = Single(NaturalLogOfTwo);
    r1 = FromWord(scaled ? shift : word);
    r2 = _mm_mul_sd(r2, Slot(y));
    r0 = _mm_mul_sd(r0, r7);
    r1 = LowTwice(ShiftLeft<0x2d>(r1));
    r7 = Pair(ExpPolynomialSecond);
    r5 = _mm_add_sd(r5, r2);
    r3 = _mm_mul_pd(r3, r1);
    r0 = _mm_add_sd(r0, r5);
    r0 = _mm_unpacklo_pd(r0, r0);
    r6 = _mm_mul_pd(r6, r0);
    r4 = _mm_mul_sd(r4, r0);
    r0 = _mm_mul_pd(r0, r0);
    r7 = _mm_add_pd(r7, r6);
    r7 = _mm_mul_pd(r7, r0);
    r0 = _mm_mul_sd(r0, r3);
    r6 = HighTwice(r7);
    r0 = _mm_mul_sd(r0, r7);
    r5 = HighTwice(r3);
    r6 = _mm_mul_sd(r6, r3);
    r4 = _mm_mul_sd(r4, r3);
    if (!scaled) {
        r0 = _mm_add_sd(r0, r5);
        r0 = _mm_add_sd(r0, r6);
        r0 = _mm_add_sd(r0, r4);
        r0 = _mm_add_sd(r0, r3);
        return LowLane(r0);
    }
    // 0x007CF00D..0x007CF179: the sum rounded at the bit the final scale
    // keeps, then scaled by two steps.
    const unsigned remainder = shift - 0x1ff80u;
    unsigned count =
        static_cast<unsigned>(-static_cast<int>(shift - 0x1ff80u) >> 7) + 2u;
    count += count & 0x20u;
    r7 = ShiftLeft<0x2d>(FromWord(word));
    r2 = FromWord(count);
    r1 = ShiftLeftBy(_mm_castsi128_pd(_mm_set1_epi32(-1)), r2);
    r0 = _mm_add_sd(r0, r5);
    r0 = _mm_add_sd(r0, r6);
    r1 = _mm_and_pd(r1, r3);
    r0 = _mm_add_sd(r0, r4);
    r4 = ShiftLeftBy(_mm_castsi128_pd(_mm_set1_epi32(-1)), r2);
    r3 = _mm_sub_sd(r3, r1);
    r2 = _mm_move_sd(r2, r1);
    r1 = _mm_add_sd(r1, r0);
    r1 = _mm_and_pd(r1, r4);
    r6 = FromTop(edi);
    r2 = _mm_sub_sd(r2, r1);
    r0 = _mm_add_sd(r0, r2);
    r0 = _mm_add_sd(r0, r3);
    if (static_cast<int>(remainder) > 0) {
        // 0x007CF130.
        r0 = _mm_add_sd(r0, r1);
        r0 = _mm_mul_sd(r0, r7);
    } else {
        r0 = _mm_mul_sd(r0, r7);
        r1 = _mm_mul_sd(r1, r7);
        r0 = _mm_add_sd(r0, r1);
    }
    r6 = _mm_mul_sd(r6, r0);
    r0 = _mm_add_sd(r0, r6);
    const unsigned exponent = Halfword<3>(r0) & 0x7ff0u;
    if (exponent == 0x7ff0u) {
        return Report_7ce719(x, y, r0, 0x18);
    }
    if (exponent == 0) {
        return Report_7ce719(x, y, r0, 0x19);
    }
    return LowLane(r0);
}

// 0x007CEBB4: a zero or denormal base (sign dropped), scaled by 2^64.
__attribute__((target("sse2"))) double SmallBase_7ce719(double* x,
                                                        double* y,
                                                        unsigned odd) {
    __m128d scaled = _mm_mul_sd(FromTop(0x43f0u), Slot(x));
    const unsigned low = WordOf(x, 0);
    const unsigned high = WordOf(x, 1);
    if (low == 0 && (high & 0x7fffffffu) == 0) {
        Executed(scaled);
        return ZeroBase_7ce719(x, y, high, odd);
    }
    // 0x007CEBE8.
    return PowerOf_7ce719(x, y, StartWalk_7ce719(scaled, true), odd,
                          0x43e7fu);
}

}  // namespace

// 0x007CE719, 2861 bytes. pow(x, y), the SSE2 form: log2 of the base by
// three table walks (reciprocals 0x008B9240 / 0x008B9E60 / 0x008BAA80, log
// pairs 0x008B9650 / 0x008BA270 / 0x008BB290) and a correction polynomial
// (0x008BC2A0), times the exponent in split halves, then two to that by
// 0x008BC2C0 and 0x008BCB00. A base whose top halfword lies outside
// 0x10..0x7FEF (0x007CE780) goes the special way at 0x007CEA67: an
// exponent that is an infinity or a NaN, a zero exponent, a negative base
// (integer exponent: its parity at 0x007CEB05, sign bias 0xBFE7F), an
// infinite or NaN base (0x007CEC98), a zero or denormal base (0x007CEBB4).
// Cdecl, bare `ret`; the answer in st(0) from `fld qword`.
__attribute__((target("sse2"))) double PowerSse2(const double& baseSlot, const double& exponentSlot) {
    double x, y;
    __builtin_memcpy(&x, &baseSlot, sizeof(x));
    __builtin_memcpy(&y, &exponentSlot, sizeof(y));
    const Walk7ce719 walk = StartWalk_7ce719(Slot(&x), false);
    __m128d reduced = walk.reduced;
    const unsigned top = Halfword<3>(walk.base);
    const unsigned below = 0x7fefu - top;
    if ((((top - 0x10u) | below) & 0x80000000u) == 0) {
        return PowerOf_7ce719(&x, &y, walk, 0, 0x3fe7fu);
    }
    Executed(reduced);
    // 0x007CEA67.
    const __m128d exponent = Slot(&y);
    const unsigned exponentLow = LowWord(exponent);
    const unsigned exponentHigh =
        LowWord(ShiftRight<0x20>(_mm_and_pd(exponent, Single(MagnitudeMask.values[0]))));
    if (exponentHigh >= 0x7ff00000u) {
        // 0x007CEB70: the exponent is an infinity or a NaN.
        const unsigned low = WordOf(&x, 0);
        const unsigned high = WordOf(&x, 1);
        const unsigned magnitude = high & 0x7fffffffu;
        if (magnitude > 0x7ff00000u ||
            (magnitude == 0x7ff00000u && low != 0)) {
            // 0x007CED7F.
            const __m128d base = Slot(&x);
            return Report_7ce719(&x, &y, _mm_add_sd(base, base), 0x3ee);
        }
        return InfiniteExponent_7ce719(&x, &y, low, high);
    }
    if ((exponentLow | exponentHigh) == 0) {
        // 0x007CEEB4: a zero exponent.
        const unsigned low = WordOf(&x, 0);
        const unsigned high =
            WordOf(&x, 1) & 0x7fffffffu;
        const __m128d one = Single(UnitLanes.values[0]);
        if ((low | high) == 0) {
            return Report_7ce719(&x, &y, one, 0x1a);
        }
        if (high > 0x7ff00000u || (high == 0x7ff00000u && low != 0)) {
            return Report_7ce719(&x, &y, one, 0x1d);
        }
        return LowLane(one);
    }
    if (static_cast<int>(below) >= 0) {
        // 0x007CEBAF: a positive zero or denormal.
        return SmallBase_7ce719(&x, &y, 0);
    }
    // A negative base, or an infinity or a NaN. Whether the exponent is an
    // integer: its fraction bits shifted out past the sign
    // (0x007CEAAA..0x007CEADD).
    const __m128d exponentBits = _mm_castsi128_pd(_mm_srli_epi64(
        _mm_castpd_si128(ShiftRight<0x20>(
            _mm_and_pd(exponent, Single(MagnitudeMask.values[0])))),
        0x14));
    const __m128d fractionCount = _mm_castsi128_pd(_mm_max_epi16(
        _mm_sub_epi32(_mm_castpd_si128(exponentBits),
                      _mm_cvtsi32_si128(0x3f3)),
        _mm_setzero_si128()));
    const __m128d fraction = ShiftLeftBy(
        _mm_or_pd(exponent, ShiftLeft<0x34>(Single(MagnitudeMask.values[0]))),
        fractionCount);
    const unsigned integer = EqualMask(fraction, _mm_setzero_pd()) & 0xffu;
    const unsigned magnitude = top & 0x7fffu;
    if (magnitude >= 0x7ff0u) {
        // 0x007CEC98: an infinite or NaN base.
        const __m128d base = Slot(&x);
        const __m128d baseFraction = _mm_and_pd(Single(MantissaMask.values[0]), base);
        if ((EqualMask(_mm_setzero_pd(), baseFraction) & 0xffu) != 0xffu) {
            return Report_7ce719(&x, &y, _mm_add_sd(base, base), 0x3ee);
        }
        const unsigned negativeExponent =
            Halfword<3>(Slot(&y)) & 0x8000u;
        if ((Halfword<3>(base) & 0x8000u) != 0 && integer == 0xffu) {
            // 0x007CECE2: -inf to an integer; odd when the units bit
            // shifted to the top is the only one left.
            const __m128d count = _mm_castsi128_pd(_mm_sub_epi32(
                _mm_srli_epi64(
                    _mm_castpd_si128(_mm_and_pd(Slot(&y),
                                                Pair(MagnitudeMask))),
                    0x34),
                _mm_cvtsi32_si128(0x3f4)));
            const __m128d units = ShiftLeftBy(Slot(&y), count);
            if ((EqualMask(units, _mm_setzero_pd()) & 0xffu) != 0xffu) {
                if (negativeExponent == 0) {
                    return NegativeInfinity;
                }
                return NegativeZero;
            }
        }
        // 0x007CED47 / 0x007CED63.
        if (negativeExponent != 0) {
            return 0.0;
        }
        return PositiveInfinity;
    }
    if (integer != 0xffu) {
        // 0x007CED91: a negative base to a fraction.
        const unsigned low = WordOf(&x, 0);
        const unsigned high = WordOf(&x, 1);
        if ((low | (high & 0x7fffffffu)) == 0) {
            return ZeroBase_7ce719(&x, &y, 0, 0);
        }
        __m128d invalid = Single(SignallingNan);
        invalid = _mm_mul_sd(invalid, invalid);
        Executed(invalid);
        return Report_7ce719(&x, &y, Single(InvalidPower.values[0]), 0x1c);
    }
    // 0x007CEB05: a negative base to an integer; odd when the units bit
    // shifted to the top equals 0x008BCB50.
    const __m128d count = _mm_castsi128_pd(_mm_sub_epi32(
        _mm_srli_epi64(_mm_castpd_si128(_mm_and_pd(Slot(&y),
                                                   Pair(MagnitudeMask))),
                       0x34),
        _mm_cvtsi32_si128(0x3f4)));
    const __m128d units = ShiftLeftBy(Slot(&y), count);
    const unsigned odd =
        ((EqualMask(units, Single(NegativeZero)) & 0xffu) + 0x3ff01u) &
        0x40000u;
    if (magnitude < 0x10u) {
        return SmallBase_7ce719(&x, &y, odd);
    }
    return PowerOf_7ce719(&x, &y, walk, odd, 0xbfe7fu);
}

}  // namespace nfs::math
