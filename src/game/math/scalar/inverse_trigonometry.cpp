#if defined(__x86_64__)
#include "game/math/scalar/inverse_trigonometry.h"
#include <cmath>
#include <xmmintrin.h>
namespace nfs::math {
namespace {
template<bool cosine>
Calculation Inverse(Calculation value) {
    if (!(std::fabs(value) < 1.0)) return cosine ? std::acos(value) : std::asin(value);
    const unsigned saved = _mm_getcsr();
    _mm_setcsr((saved & ~0x6000u) | 0x1f80u);
    const Calculation result = WithPrecision([&]<class Real>() -> Calculation {
        // 0x007C4410/0x007C44E0 retain PC for the arithmetic and FSQRT,
        // while FPATAN itself returns its full transcendental precision.
        const Real sum = static_cast<Real>(1.0 + value);
        const Real difference = static_cast<Real>(1.0 - value);
        const Real root = std::sqrt(sum * difference);
        return cosine ? std::atan2(double(root), value) : std::atan2(value, double(root));
    });
    const unsigned status = _mm_getcsr() & 0x3fu;
    _mm_setcsr((saved & ~0x3fu) | status);
    return result;
}
}
Calculation ArcSine(Calculation value) {
    return Inverse<false>(value);
}
Calculation ArcCosine(Calculation value) {
    return Inverse<true>(value);
}
}

#else
#include "game/math/scalar/inverse_trigonometry.h"

#include "game/runtime/floating_point/exception_report.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"

#include <bit>
#include <cstdint>
#include <cstring>
#include <limits>

namespace nfs::math {
namespace {

enum class InverseFunction { Sine, Cosine };

constexpr unsigned short DefaultControl = 0x027f;
constexpr std::uint64_t Sign = UINT64_C(0x8000000000000000);
constexpr std::uint64_t Infinity = UINT64_C(0x7ff0000000000000);
constexpr std::uint64_t QuietBit = UINT64_C(0x0008000000000000);
constexpr std::uint64_t One = UINT64_C(0x3ff0000000000000);

void WriteControl(unsigned short word) {
    asm volatile("fldcw %0" : : "m"(word) : "memory");
}

template<InverseFunction function>
long double Interior(long double value) {
    // sqrt((1+x)*(1-x)), then fpatan with the operand order for the angle.
    // The precision in effect can differ from the caller's rounding mode.
    long double answer;
    if constexpr (function == InverseFunction::Cosine) {
        asm volatile("fld1\n\tfadd %%st(1),%%st\n\tfld1\n\t"
                     "fsub %%st(2),%%st\n\tfmulp %%st,%%st(1)\n\tfsqrt\n\t"
                     "fxch %%st(1)\n\tfpatan"
                     : "=t"(answer) : "0"(value) : "st(1)", "st(2)");
    } else {
        asm volatile("fld1\n\tfadd %%st(1),%%st\n\tfld1\n\t"
                     "fsub %%st(2),%%st\n\tfmulp %%st,%%st(1)\n\tfsqrt\n\tfpatan"
                     : "=t"(answer) : "0"(value) : "st(1)", "st(2)");
    }
    return answer;
}

template<InverseFunction function>
long double Endpoint(bool negative) {
    if constexpr (function == InverseFunction::Sine) {
        // Extended constant read by 0x007C455A, independent of the x87 mode.
        constexpr long double halfPi = 0xc.90fdaa22168c235p-3L;
        return negative ? -halfPi : halfPi;
    } else {
        if (!negative) return 0.0L;
        long double pi;
        asm volatile("fldpi" : "=t"(pi));
        return pi;
    }
}

template<InverseFunction function>
long double Compute(long double value) {
    // 0x007C4410 / 0x007C44E0 classify the double store, but calculate
    // with the original ST0. The store precedes saving the control word.
    double argument;
    unsigned short savedControl;
    asm volatile("fstl %0\n\tfstcw %1"
                 : "=m"(argument), "=m"(savedControl) : "t"(value) : "memory");
    const auto bits = std::bit_cast<std::uint64_t>(argument);
    const auto magnitude = bits & ~Sign;
    if (magnitude < Infinity && savedControl != DefaultControl) {
        WriteControl((savedControl & 0x0300u) | 0x007fu);
    }

    int reportType = 0;
    long double answer;
    if (magnitude < One) {
        answer = Interior<function>(value);
    } else if (magnitude == One) {
        answer = Endpoint<function>((bits & Sign) != 0);
    } else if (magnitude > Infinity) {
        answer = value;
        if ((magnitude & QuietBit) != 0) {
            reportType = 7;
        } else {
            // Match the addition of 1.0 used to quiet a signalling NaN.
            asm volatile("faddl %1" : "+t"(answer) : "m"(One));
            reportType = 1;
        }
    } else {
        answer = -std::numeric_limits<long double>::quiet_NaN();
        reportType = 1;
    }

    if (*::nfs::OpaqueAt<const volatile unsigned>(NFS_AT(bss_009BA9F0)) == 0u) {
        if (reportType == 0 && savedControl != DefaultControl &&
            (savedControl & 0x20u) != 0) {
            unsigned short status;
            asm volatile("fstsw %0" : "=m"(status) : "t"(answer) : "memory");
            if ((status & 0x20u) != 0) reportType = 8;
        }
        if (reportType != 0) {
            constexpr bool isSine = function == InverseFunction::Sine;
            runtime::FloatingPointReport report{
                reportType, isSine ? "asin" : "acos", 0.0, 0.0, 0.0};
            asm volatile("fstpl %0" : "=m"(report.answer) : "t"(answer) : "st");
            std::memcpy(&report.first, &argument, sizeof(argument));
            runtime::FloatingPointExceptionReport::ReportRecord(
                isSine ? 0x0e : 0x0d, &report, &savedControl);
            asm volatile("fldl %1" : "=t"(answer) : "m"(report.answer));
        }
    }
    if (savedControl != DefaultControl) WriteControl(savedControl);
    return answer;
}

} // namespace

long double ArcSine(long double value) {
    return Compute<InverseFunction::Sine>(value);
}

long double ArcCosine(long double value) {
    return Compute<InverseFunction::Cosine>(value);
}

} // namespace nfs::math

#endif
