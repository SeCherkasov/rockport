#if defined(__x86_64__)
#include "game/math/scalar/power.h"
namespace nfs::math {
double PowerSse2(const double& base, const double& exponent);
Calculation Power(Calculation base, Calculation exponent) {
    // The original binary64 SSE2 kernel needs no width conversion on AMD64.
    return PowerSse2(base, exponent);
}
Calculation PowerOfFloats(const float& base, const float& exponent) {
    return Power(base, exponent);
}
}
extern "C" double RaceRampPower(double base, double exponent) {
    return nfs::math::Power(base, exponent);
}

#else
#include "game/math/scalar/power.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/runtime/floating_point/exception_report.h"
#include "game/runtime/power_special_values.h"
#include "game/runtime/original_data/objects.h"

#include <bit>
#include <cstdint>
#include <limits>

namespace nfs::math {

double PowerSse2(const double& base, const double& exponent);

namespace {

constexpr std::uint64_t Sign = UINT64_C(0x8000000000000000);
constexpr std::uint64_t Exponent = UINT64_C(0x7ff0000000000000);
constexpr std::uint64_t Mantissa = UINT64_C(0x000fffffffffffff);
constexpr std::uint64_t QuietBit = UINT64_C(0x0008000000000000);
constexpr unsigned short DefaultControl = 0x027f;
constexpr long double Infinity = std::numeric_limits<long double>::infinity();

enum class ReportType { None = 0, Domain = 1, Pole = 2, Overflow = 3,
                        Underflow = 4, QuietNaN = 7, Precision = 8 };
enum class Parity { Fraction, Odd, Even };

struct Inputs {
    double base;
    double exponent;
};

Inputs RoundInputs(const long double& base, const long double& exponent) {
    Inputs inputs;
    // 0x007C462B and 0x007CE700 narrow in this order under the incoming control word.
    asm volatile("fldt %[base]\n\t"
                 "fldt %[exponent]\n\t"
                 "fxch %%st(1)\n\t"
                 "fstpl %[baseSlot]\n\t"
                 "fstpl %[exponentSlot]"
                 : [baseSlot] "=m"(inputs.base), [exponentSlot] "=m"(inputs.exponent)
                 : [base] "m"(base), [exponent] "m"(exponent)
                 : "st", "st(1)", "memory");
    return inputs;
}

long double LoadBase(const double& input, std::uint64_t bits) {
    long double value;
    if ((bits & Exponent) == Exponent) {
        // 0x007CE405 widens NaNs without FLDL quieting a signalling operand.
        const std::uint64_t mantissa = ((bits & Mantissa) << 11) | Sign;
        const auto signAndExponent = static_cast<std::uint16_t>((bits >> 48) | 0x7fffu);
        unsigned char slot[10];
        __builtin_memcpy(slot, &mantissa, sizeof(mantissa));
        __builtin_memcpy(slot + 8, &signAndExponent, sizeof(signAndExponent));
        asm volatile("fldt %1" : "=t"(value) : "m"(slot));
    } else {
        asm volatile("fldl %1" : "=t"(value) : "m"(input));
    }
    return value;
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

void WriteControl(unsigned short control) {
    asm volatile("fldcw %0" : : "m"(control) : "memory");
}

unsigned short ReadControl() {
    unsigned short control;
    asm volatile("fstcw %0" : "=m"(control) : : "memory");
    return control;
}

long double Absolute(long double value) {
    asm volatile("fabs" : "+t"(value));
    return value;
}

long double Scale(long double value, long double exponent) {
    long double answer;
    asm volatile("fscale\n\tfstp %%st(1)" : "=t"(answer)
                 : "0"(value), "u"(exponent) : "st(1)");
    return answer;
}

long double AddOperands(long double base, long double exponent) {
    long double answer;
    asm volatile("faddp %%st,%%st(1)" : "=t"(answer)
                 : "0"(base), "u"(exponent) : "st(1)");
    return answer;
}

Parity IntegerParity(long double value) {
    long double rounded;
    asm volatile("frndint" : "=t"(rounded) : "0"(value));
    if (value != rounded) return Parity::Fraction;
    value *= 0.5L;
    asm volatile("frndint" : "=t"(rounded) : "0"(value));
    return value == rounded ? Parity::Even : Parity::Odd;
}

long double FinitePower(long double magnitude, long double exponent) {
    long double answer;
    // 0x007C469A / 0x007CE3C0 keep the product and split in the active x87 width.
    asm volatile("fyl2x\n\t"
                 "fld %%st(0)\n\t"
                 "frndint\n\t"
                 "fsubr %%st(1),%%st\n\t"
                 "fxch %%st(1)\n\t"
                 "fchs\n\t"
                 "f2xm1\n\t"
                 "fld1\n\t"
                 "faddp %%st,%%st(1)\n\t"
                 "fscale\n\t"
                 "fstp %%st(1)"
                 : "=t"(answer) : "0"(magnitude), "u"(exponent) : "st(1)", "st(2)");
    return answer;
}

struct Outcome {
    long double value;
    ReportType report;
    bool checkRange = false;
};

__attribute__((noipa))
Outcome InfiniteOperands(long double base, long double exponent) {
    Inputs rounded;
    asm volatile("fstpl %0\n\tfstpl %1"
                 : "=m"(rounded.base), "=m"(rounded.exponent)
                 : "t"(base), "u"(exponent) : "st", "st(1)", "memory");
    // 0x007C475C resets the x87 while the infinity helper runs, then restores it.
    unsigned char state[108];
    asm volatile("fsave %0" : "=m"(state) : : "memory", "st", "st(1)", "st(2)",
                 "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    double answer;
    const int error = runtime::PowerSpecialValues::Evaluate(rounded.base, rounded.exponent, &answer);
    asm volatile("frstor %0" : : "m"(state) : "memory");
    return {answer, error == 0 ? ReportType::None : ReportType::Domain};
}

__attribute__((noipa))
Outcome Evaluate(const Inputs& inputs, long double exponent) {
    const auto baseBits = std::bit_cast<std::uint64_t>(inputs.base);
    const auto exponentBits = std::bit_cast<std::uint64_t>(inputs.exponent);
    const auto base = LoadBase(inputs.base, baseBits);
    const bool baseSpecial = (baseBits & Exponent) == Exponent;
    const bool exponentSpecial = (exponentBits & Exponent) == Exponent;
    if (baseSpecial || exponentSpecial) {
        const bool baseNaN = baseSpecial && (baseBits & Mantissa) != 0;
        const bool exponentNaN = exponentSpecial && (exponentBits & Mantissa) != 0;
        if (baseNaN || exponentNaN) {
            // Preserve the report branches at 0x007C46ED and 0x007C4700.
            const bool domain = (exponentNaN && (exponentBits & QuietBit) != 0) ||
                                (baseNaN && (baseBits & QuietBit) != 0);
            return {AddOperands(base, exponent), domain ? ReportType::Domain : ReportType::QuietNaN};
        }
        return InfiniteOperands(base, exponent);
    }

    const bool baseNegative = (baseBits & Sign) != 0;
    if ((baseBits & ~Sign) == 0) {
        if ((exponentBits & ~Sign) == 0) return {1.0L, ReportType::None};
        const bool negative = IntegerParity(exponent) == Parity::Odd && baseNegative;
        if ((exponentBits & Sign) != 0) {
            return {negative ? -Infinity : Infinity, ReportType::Pole};
        }
        return {negative ? -0.0L : 0.0L, ReportType::None};
    }

    const auto parity = baseNegative ? IntegerParity(exponent) : Parity::Even;
    if (parity == Parity::Fraction) {
        return {*::nfs::OpaqueAt<const long double>(NFS_AT(data_009068F0)), ReportType::Domain};
    }
    const auto magnitude = baseNegative ? -base : base;
    const auto answer = FinitePower(magnitude, exponent);
    return {parity == Parity::Odd ? -answer : answer, ReportType::None, true};
}

__attribute__((noipa))
long double Finish(const Inputs& inputs, Outcome outcome, unsigned short saved) {
    if (*::nfs::OpaqueAt<const volatile unsigned>(NFS_AT(bss_009BA9F0)) == 0u) {
        if (outcome.checkRange) {
            // 0x007CE4A9 tests a double copy and leaves the answer wide if no report is due.
            double probe;
            asm volatile("fstl %0" : "=m"(probe) : "t"(outcome.value) : "memory");
            const auto exponent = std::bit_cast<std::uint64_t>(probe) & Exponent;
            if (exponent == 0) {
                outcome.report = ReportType::Underflow;
                outcome.value = Scale(outcome.value, 1536.0L);
                if (Absolute(outcome.value) < std::numeric_limits<double>::min()) {
                    constexpr double zero = 0.0;
                    asm volatile("fmull %1" : "+t"(outcome.value) : "m"(zero));
                }
            } else if (exponent == Exponent) {
                outcome.report = ReportType::Overflow;
                outcome.value = Scale(outcome.value, -1536.0L);
                if (Absolute(outcome.value) > std::numeric_limits<double>::max()) {
                    constexpr double infinity = std::numeric_limits<double>::infinity();
                    asm volatile("fmull %1" : "+t"(outcome.value) : "m"(infinity));
                }
            } else if (saved != DefaultControl && (saved & 0x20u) == 0) {
                unsigned short status;
                asm volatile("fstsw %0" : "=m"(status) : "t"(outcome.value) : "memory");
                if ((status & 0x20u) != 0) outcome.report = ReportType::Precision;
            }
        }
        if (outcome.report != ReportType::None) {
            runtime::FloatingPointReport record{static_cast<int>(outcome.report), "pow", 0, 0, 0};
            __builtin_memcpy(&record.first, &inputs.base, sizeof(double));
            __builtin_memcpy(&record.second, &inputs.exponent, sizeof(double));
            asm volatile("fstpl %0" : "=m"(record.answer) : "t"(outcome.value) : "st");
            runtime::FloatingPointExceptionReport::ReportRecord(0x1d, &record, &saved);
            asm volatile("fldl %1" : "=t"(outcome.value) : "m"(record.answer));
        }
    }
    if (saved != DefaultControl) {
        asm volatile("fldcw %0" : : "m"(saved), "t"(outcome.value) : "memory");
    }
    return outcome.value;
}

}  // namespace

long double Power(long double base, long double exponent) {
    const bool sse2 = UseSse2();
    const auto inputs = RoundInputs(base, exponent);
    if (sse2) return PowerSse2(inputs.base, inputs.exponent);

    const auto saved = ReadControl();
    if (saved != DefaultControl) WriteControl(static_cast<unsigned short>((saved & 0x300u) | 0x7fu));
    return Finish(inputs, Evaluate(inputs, exponent), saved);
}

long double PowerOfFloats(const float& base, const float& exponent) {
    long double wideBase, wideExponent;
    asm volatile("flds %2\n\tflds %3" : "=u"(wideBase), "=t"(wideExponent)
                 : "m"(base), "m"(exponent));
    return Power(wideBase, wideExponent);
}

}  // namespace nfs::math

// The race ramp still has both inputs on the x87 stack. Its caller supplies
// two explicit 12-byte extended slots; this is otherwise the typed route.
static_assert(sizeof(long double) == 12);
extern "C" long double RaceRampPower(long double base, long double exponent)
    __asm__("nfs_race_ramp_power");
__attribute__((force_align_arg_pointer))
long double RaceRampPower(long double base, long double exponent) {
    return nfs::math::Power(base, exponent);
}

#endif
