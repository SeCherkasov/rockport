#if defined(__x86_64__)
#include "game/math/scalar/rounding.h"
#include <cmath>
namespace nfs::math {
double RoundUp(const double& value) {
    return std::ceil(value);
}
double RoundDown(const double& value) {
    return std::floor(value);
}
double RoundToCurrentMode(double value) {
    return std::rint(value);
}
}
#else
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/math/scalar/rounding.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/runtime/floating_point/double_exponent.h"
#include "game/runtime/floating_point/exception_policy.h"
#include "game/runtime/floating_point/exception_report.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {

double RoundUpSse2(const double& value);
double RoundDownSse2(const double& value);

namespace {

using runtime::DoubleExponent;
using runtime::FloatingPointExceptionPolicy;
using runtime::FloatingPointExceptionReport;

bool UseSse2() {
    if (*::nfs::OpaqueAt<const volatile unsigned>(NFS_AT(bss_009C5310)) == 0u) return false;
    unsigned mxcsr;
    asm volatile("stmxcsr %0" : "=m"(mxcsr));
    if ((mxcsr & 0x1f80u) != 0x1f80u) return false;
    unsigned short control;
    asm volatile("fnstcw %0" : "=m"(control));
    return (control & 0x7fu) == 0x7fu;
}

struct DoubleWords {
    unsigned low;
    unsigned high;
};

DoubleWords Inspect(const double& value) {
    DoubleWords words;
    __builtin_memcpy(&words, &value, sizeof(words));
    return words;
}

void CopyThroughX87(const double& value, double& copy) {
    asm volatile("fldl %1\n\tfstpl %0"
                 : "=m"(copy) : "m"(value) : "st", "memory");
}

double RoundX87(const double& value, int control, int routine) {
    // 0x007D86C0 and 0x007D8B80 read the original stack bits first.
    // The classification call then receives a distinct load/store copy,
    // which can quiet a signalling operand under the selected control word.
    const int saved = FloatingPointExceptionPolicy::ExchangeControl(control, 0xffff);
    if ((Inspect(value).high & 0x7ff00000u) == 0x7ff00000u) {
        double argument;
        CopyThroughX87(value, argument);
        const auto candidate = Inspect(argument);
        const int kind = DoubleExponent::ClassifyBits(candidate.low, candidate.high);
        if (kind == 1 || kind == 2) {
            FloatingPointExceptionPolicy::ExchangeControl(saved, 0xffff);
            return value;
        }
        if (kind == 3) {
            CopyThroughX87(value, argument);
            return FloatingPointExceptionPolicy::ReportDomain(routine, argument, saved);
        }
        double sum;
        const double& one = *::nfs::OpaqueAt<const double>(NFS_AT(sharedDoubleOne));
        asm volatile("fldl %1\n\tfaddl %2\n\tfstpl %0"
                     : "=m"(sum) : "m"(value), "m"(one) : "st", "memory");
        CopyThroughX87(value, argument);
        return FloatingPointExceptionReport::ReportTwo(8, routine, argument, sum, saved);
    }
    double argument;
    CopyThroughX87(value, argument);
    const volatile double rounded = RoundToCurrentMode(argument);
    if (value == rounded || (saved & 0x20) != 0) {
        FloatingPointExceptionPolicy::ExchangeControl(saved, 0xffff);
        return rounded;
    }
    double answer;
    asm volatile("fldl %2\n\tfstpl %0\n\tfldl %3\n\tfstpl %1"
                 : "=m"(answer), "=m"(argument) : "m"(rounded), "m"(value) : "st", "memory");
    return FloatingPointExceptionReport::ReportTwo(0x10, routine, argument, answer, saved);
}

}  // namespace

double RoundUp(const double& value) {
    if (UseSse2()) return RoundUpSse2(value);
    return RoundX87(value, *::nfs::OpaqueAt<const int>(NFS_AT(data_00906CD4)), 0xc);
}

double RoundDown(const double& value) {
    if (UseSse2()) return RoundDownSse2(value);
    return RoundX87(value, *::nfs::OpaqueAt<const int>(NFS_AT(data_00906D50)), 0xb);
}

double RoundToCurrentMode(double value) {
    // 0x007DEF40 returns the result through a real double slot.
    double result;
    asm volatile("fldl %1\n\tfrndint\n\tfstpl %0"
                 : "=m"(result) : "m"(value) : "st", "memory");
    return result;
}

}  // namespace nfs::math

#endif
