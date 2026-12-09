#if defined(__x86_64__)
#include "game/math/scalar/remainder.h"
#include <bit>
#include <cmath>
#include <limits>

// GCC may expand its fmod builtin to an inline x87 FPREM loop even on
// AMD64. Name the CRT entry independently so native code uses its ABI.
extern "C" double NativeScalarRemainder(double, double) asm("fmod");

namespace nfs::math {
Calculation TruncatedRemainder(const float& dividend, const float& divisor) {
    const auto left = std::bit_cast<unsigned>(dividend) & 0x7fffffffu;
    const auto right = std::bit_cast<unsigned>(divisor) & 0x7fffffffu;
    // 0x007C9B0A rejects either infinity, including an infinite divisor;
    // its zero-dividend branch returns positive zero.
    if (left > 0x7f800000u) return double(dividend) + double(divisor);
    if (right > 0x7f800000u) return double(divisor) + double(dividend);
    if (left == 0x7f800000u || right == 0x7f800000u || right == 0) {
        return NativeScalarRemainder(std::numeric_limits<double>::infinity(), 0.0);
    }
    if (left == 0) return 0.0;
    return NativeScalarRemainder(double(dividend), double(divisor));
}
}
#else
#include "game/math/scalar/remainder.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/runtime/floating_point/exception_report.h"
#include "game/runtime/original_data/objects.h"

#include <bit>
#include <cstdint>
#include <limits>

namespace nfs::math {
namespace {

constexpr std::uint32_t Infinity = 0x7f800000u;

std::uint32_t MagnitudeBits(float value) {
    return std::bit_cast<std::uint32_t>(value) & 0x7fffffffu;
}

long double Remainder(long double dividend, long double divisor) {
    // 0x007C9B14: FPREM reduces the partial remainder until C2 clears.
    long double result;
    asm volatile("1:\n\tfprem\n\tfstsw %%ax\n\t"
                 "test $0x400, %%ax\n\tjnz 1b\n\tfstp %%st(1)"
                 : "=t"(result) : "0"(dividend), "u"(divisor)
                 : "ax", "cc", "st(1)");
    return result;
}

long double AddNaN(long double top, long double bottom) {
    long double result;
    asm volatile("faddp %%st, %%st(1)" : "=t"(result)
                 : "0"(top), "u"(bottom) : "st(1)");
    return result;
}

}  // namespace

long double TruncatedRemainder(const float& dividend, const float& divisor) {
    // Both callers of 0x007C9B0A load these binary32 operands in this order.
    // FLDS widens subnormals and raises invalid for a signalling NaN under
    // the caller's control word. The routine then works in extended precision.
    unsigned short savedControl;
    constexpr unsigned short workingControl = 0x133f;
    long double left, right;
    asm volatile("flds %3\n\tflds %4\n\tfstcw %2\n\tfldcw %5"
                 : "=t"(right), "=u"(left), "=m"(savedControl)
                 : "m"(dividend), "m"(divisor), "m"(workingControl) : "memory");

    const auto leftBits = MagnitudeBits(dividend);
    const auto rightBits = MagnitudeBits(divisor);
    int type = 0;
    long double answer;
    // Match 0x009065B0, including +0 for a zero dividend and a domain
    // error for an infinite divisor. The latter differs from std::fmod.
    if (leftBits > Infinity) {
        answer = AddNaN(left, right);
        type = 7;
    } else if (rightBits > Infinity) {
        answer = AddNaN(right, left);
        type = 7;
    } else if (leftBits == Infinity || rightBits == Infinity || rightBits == 0) {
        answer = -std::numeric_limits<long double>::quiet_NaN();
        type = 1;
    } else if (leftBits == 0) {
        answer = 0.0L;
    } else {
        answer = Remainder(left, right);
    }

    if (*::nfs::OpaqueAt<const volatile unsigned>(NFS_AT(bss_009BA9F0)) == 0u) {
        // 0x007D89CA probes the double result before checking for an
        // unmasked precision exception.
        double rounded;
        unsigned short status;
        asm volatile("fstl %0\n\tfstsw %1"
                     : "=m"(rounded), "=m"(status) : "t"(answer) : "memory");
        if (type == 0 && (savedControl & 0x20u) == 0 && (status & 0x20u) != 0) {
            type = 8;
        }
        if (type != 0) {
            runtime::FloatingPointReport report{type, "fmod", 0.0, 0.0, 0.0};
            asm volatile("fstpl %0" : "=m"(report.answer) : "t"(answer) : "st");
            asm volatile("fldt %2\n\tfstpl %0\n\tfldt %3\n\tfstpl %1"
                         : "=m"(report.first), "=m"(report.second)
                         : "m"(left), "m"(right) : "memory");
            runtime::FloatingPointExceptionReport::ReportRecord(
                0x16, &report, &savedControl);
            asm volatile("fldl %1" : "=t"(answer) : "m"(report.answer));
        }
    }
    asm volatile("fldcw %0\n\tfwait" : : "m"(savedControl), "t"(answer) : "memory");
    return answer;
}

}  // namespace nfs::math

#endif
