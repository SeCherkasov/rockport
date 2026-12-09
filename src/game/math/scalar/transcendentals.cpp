#if defined(__x86_64__)
#include "game/math/scalar/transcendentals.h"
#include <cmath>
namespace nfs::math {
Calculation Exponential(Calculation value) {
    return std::exp(value);
}
Calculation HyperbolicSine(const float& value) {
    return std::sinh(double(value));
}
Calculation HyperbolicCosine(const float& value) {
    return std::cosh(double(value));
}
Calculation HyperbolicTangent(const float& value) {
    // Exact saturation gate used at 0x007D8819; preserve its boundary.
    constexpr double limit = 0x9.87e0c9996699000p+1;
    if (std::fabs(double(value)) >= limit) return std::copysign(1.0, value);
    return std::tanh(double(value));
}
}
#else
#include "game/math/scalar/transcendentals.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/runtime/floating_point/exception_report.h"
#include "game/runtime/original_data/objects.h"

#include <bit>
#include <cstdint>
#include <limits>

namespace nfs::math {

double ExponentialSse2(const double& argument);

namespace {

enum class Function { Exp, Sinh, Cosh, Tanh };
enum class ReportType {
    None = 0, Domain = 1, Overflow = 3, Underflow = 4,
    QuietNaN = 7, Precision = 8, CheckRange = 0xfe, CheckOverflow = 0xff
};

struct Routine {
    const char* name;
    int code;
};

Routine Identify(Function function) {
    switch (function) {
        case Function::Exp: return {"exp", 0x14};
        case Function::Sinh: return {"sinh", 0x1f};
        case Function::Cosh: return {"cosh", 0x13};
        case Function::Tanh: return {"tanh", 0x21};
    }
    __builtin_unreachable();
}

struct ExtendedBits {
    std::uint64_t mantissa;
    std::uint16_t signAndExponent;
};

ExtendedBits Inspect(const long double& value) {
    ExtendedBits bits;
    const auto* raw = reinterpret_cast<const unsigned char*>(&value);
    __builtin_memcpy(&bits.mantissa, raw, sizeof(bits.mantissa));
    __builtin_memcpy(&bits.signAndExponent, raw + 8, sizeof(bits.signAndExponent));
    return bits;
}

constexpr long double Infinity = std::numeric_limits<long double>::infinity();
constexpr unsigned short WorkingControl = 0x133f;

long double LoadFloat(const float& value) {
    long double result;
    asm volatile("flds %1" : "=t"(result) : "m"(value));
    return result;
}

void SaveDouble(long double value, double& storage) {
    asm volatile("fstl %0" : "=m"(storage) : "t"(value) : "memory");
}

long double Scale(long double value, long double exponent) {
    long double result;
    asm volatile("fscale\n\tfstp %%st(1)" : "=t"(result)
                 : "0"(value), "u"(exponent) : "st(1)");
    return result;
}

long double Absolute(long double value) {
    long double result;
    asm volatile("fabs" : "=t"(result) : "0"(value));
    return result;
}

struct Exponent {
    long double whole;
    long double fractionMagnitudePowerMinusOne;
    bool fractionNegative;
    bool outsideRange;
};

Exponent SplitExponent(long double value) {
    // 0x007CF3AE: e^x becomes 2^(n+f), with |f| <= 0.5.
    long double binary;
    asm volatile("fldl2e\n\tfmulp %%st,%%st(1)" : "=t"(binary)
                 : "0"(value) : "st(1)");
    if (!(Absolute(binary) < 32767.5L)) return {0, 0, false, true};

    long double whole;
    asm volatile("frndint" : "=t"(whole) : "0"(binary));
    const long double fraction = binary - whole;
    long double powerMinusOne;
    asm volatile("fabs\n\tf2xm1" : "=t"(powerMinusOne) : "0"(fraction));
    return {whole, powerMinusOne, fraction < 0.0L, false};
}

long double Reciprocal(long double power, bool minusOneForm) {
    // 0x007D88EB: use -t/(1+t) rather than subtracting 1 from 1/(1+t).
    if (minusOneForm) return power / -(1.0L + power);
    return 1.0L / power;
}

struct Answer {
    long double value;
    ReportType type;
};

Answer ExponentialWide(long double value) {
    // 0x007CF261: apply the reciprocal before scaling by the integral part.
    const auto exponent = SplitExponent(value);
    if (exponent.outsideRange) {
        if (value < 0.0L) return {0, ReportType::Underflow};
        return {Infinity, ReportType::CheckRange};
    }
    long double result = 1.0L + exponent.fractionMagnitudePowerMinusOne;
    if (exponent.fractionNegative) result = 1.0L / result;
    if (exponent.whole != 0.0L) result = Scale(result, exponent.whole);
    return {result, ReportType::CheckRange};
}

Answer HyperbolicWide(Function function, long double value, bool negative) {
    // 0x007D8819 tests this exact extended threshold before computing tanh.
    constexpr long double tanhBound = 0x9.87e0c9996699000p+1L;
    if (function == Function::Tanh && !(Absolute(value) < tanhBound)) {
        return {negative ? -1.0L : 1.0L, ReportType::Precision};
    }

    const auto exponent = SplitExponent(value);
    if (exponent.outsideRange) {
        if (function == Function::Tanh) {
            return {negative ? -1.0L : 1.0L, ReportType::Precision};
        }
        return {function == Function::Sinh && negative ? -Infinity : Infinity,
                ReportType::Overflow};
    }

    // 0x007D88A8 leaves the two powers in the minus-one form near zero.
    // The difference cancels the missing ones; the sum adds them back.
    long double power = exponent.fractionMagnitudePowerMinusOne;
    if (exponent.fractionNegative) power = Reciprocal(power, true);
    const bool minusOneForm = exponent.whole == 0.0L;
    if (!minusOneForm) power = Scale(power + 1.0L, exponent.whole);
    const long double inverse = Reciprocal(power, minusOneForm);

    if (function == Function::Sinh) {
        return {Scale(power - inverse, -1.0L), ReportType::CheckOverflow};
    }
    long double sum = power + inverse;
    if (minusOneForm) sum = (sum + 1.0L) + 1.0L;
    if (function == Function::Cosh) {
        return {Scale(sum, -1.0L), ReportType::CheckOverflow};
    }
    return {(power - inverse) / sum, ReportType::None};
}

__attribute__((noipa))
Answer Evaluate(Function function, long double value) {
    const auto bits = Inspect(value);
    const unsigned exponent = bits.signAndExponent & 0x7fffu;
    const bool negative = (bits.signAndExponent & 0x8000u) != 0;
    // The old FXAM table treats extended subnormals like zero.
    if (exponent == 0) {
        return {function == Function::Exp || function == Function::Cosh
                    ? 1.0L : value, ReportType::None};
    }
    if (exponent == 0x7fffu) {
        if (bits.mantissa != UINT64_C(0x8000000000000000)) {
            if ((bits.mantissa & UINT64_C(0x4000000000000000)) != 0) {
                return {value, ReportType::QuietNaN};
            }
            const double one = 1.0;
            asm volatile("faddl %1" : "+t"(value) : "m"(one));
            return {value, ReportType::Domain};
        }
        switch (function) {
            case Function::Exp: return {negative ? 0.0L : Infinity, ReportType::None};
            case Function::Sinh: return {value, ReportType::None};
            case Function::Cosh: return {Infinity, ReportType::None};
            case Function::Tanh: return {negative ? -1.0L : 1.0L, ReportType::None};
        }
    }
    return function == Function::Exp ? ExponentialWide(value)
                                     : HyperbolicWide(function, value, negative);
}

__attribute__((noipa))
long double Finish(Function function, Answer answer, long double value,
                   double& argument, bool copiedArgument, unsigned short saved) {
    if (*::nfs::OpaqueAt<const volatile unsigned>(NFS_AT(bss_009BA9F0)) == 0u) {
        // 0x007D89CA examines the answer rounded to double for the range
        // cases, but leaves the wide result untouched until a report is due.
        double rounded;
        SaveDouble(answer.value, rounded);
        const auto exponent = std::bit_cast<std::uint64_t>(rounded) & UINT64_C(0x7ff0000000000000);
        if (answer.type == ReportType::CheckRange && exponent == 0) {
            answer.type = ReportType::Underflow;
            answer.value = Scale(answer.value, 1536.0L);
            if (Absolute(answer.value) < std::numeric_limits<double>::min()) {
                constexpr double zero = 0.0;
                asm volatile("fmull %1" : "+t"(answer.value) : "m"(zero));
            }
        } else if ((answer.type == ReportType::CheckRange || answer.type == ReportType::CheckOverflow) &&
                   exponent == UINT64_C(0x7ff0000000000000)) {
            answer.type = ReportType::Overflow;
            answer.value = Scale(answer.value, -1536.0L);
            if (Absolute(answer.value) > std::numeric_limits<double>::max()) {
                constexpr double infinity = std::numeric_limits<double>::infinity();
                asm volatile("fmull %1" : "+t"(answer.value) : "m"(infinity));
            }
        } else if (answer.type == ReportType::CheckRange || answer.type == ReportType::CheckOverflow) {
            answer.type = ReportType::None;
        }
        if (answer.type == ReportType::None && (saved & 0x20u) == 0) {
            unsigned short status;
            asm volatile("fstsw %0" : "=m"(status) : "t"(answer.value) : "memory");
            if ((status & 0x20u) != 0) answer.type = ReportType::Precision;
        }
        if (answer.type != ReportType::None) {
            const auto routine = Identify(function);
            runtime::FloatingPointReport report{static_cast<int>(answer.type), routine.name, 0, 0, 0};
            if (!copiedArgument) SaveDouble(value, argument);
            __builtin_memcpy(&report.first, &argument, sizeof(argument));
            asm volatile("fstpl %0" : "=m"(report.answer) : "t"(answer.value) : "st");
            runtime::FloatingPointExceptionReport::ReportRecord(routine.code, &report, &saved);
            asm volatile("fldl %1" : "=t"(answer.value) : "m"(report.answer));
        }
    }
    asm volatile("fldcw %0\n\tfwait" : : "m"(saved), "t"(answer.value) : "memory");
    return answer.value;
}

long double EvaluateX87(Function function, long double value) {
    unsigned short saved;
    asm volatile("fstcw %0" : "=m"(saved) : "t"(value) : "memory");
    double argument{};
    const bool copyArgument = *::nfs::OpaqueAt<const volatile unsigned>(NFS_AT(data_00907390)) == 0u;
    if (copyArgument) SaveDouble(value, argument);
    asm volatile("fldcw %0" : : "m"(WorkingControl) : "memory");
    return Finish(function, Evaluate(function, value), value, argument, copyArgument, saved);
}

bool UseSse2() {
    if (*::nfs::OpaqueAt<const volatile unsigned>(NFS_AT(bss_009C5310)) == 0u) return false;
    unsigned mxcsr;
    asm volatile("stmxcsr %0" : "=m"(mxcsr));
    if ((mxcsr & 0x1f80u) != 0x1f80u) return false;
    unsigned short control;
    asm volatile("fnstcw %0" : "=m"(control));
    return (control & 0x7fu) == 0x7fu;
}

}  // namespace

long double Exponential(long double value) {
    if (!UseSse2()) return EvaluateX87(Function::Exp, value);
    // 0x00860670 narrows once, then transfers the double as raw bits to SSE2.
    double argument;
    asm volatile("fstpl %0" : "=m"(argument) : "t"(value) : "st");
    return ExponentialSse2(argument);
}

long double HyperbolicSine(const float& value) {
    return EvaluateX87(Function::Sinh, LoadFloat(value));
}

long double HyperbolicCosine(const float& value) {
    return EvaluateX87(Function::Cosh, LoadFloat(value));
}

long double HyperbolicTangent(const float& value) {
    return EvaluateX87(Function::Tanh, LoadFloat(value));
}

}  // namespace nfs::math

#endif
