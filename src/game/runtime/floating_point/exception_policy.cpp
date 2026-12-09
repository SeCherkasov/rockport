#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/opaque.h"
#include "game/runtime/floating_point/double_exponent.h"
#include "game/runtime/floating_point/exception_policy.h"
#include "game/runtime/diagnostics/math_errors.h"
#include "game/runtime/thread_errors.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/runtime/original_data/objects.h"
#include <cstddef>

namespace nfs::runtime {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// The record `_matherr` is handed: what went wrong, which routine it was, the
// two arguments and the answer the library means to give. Thirty-two bytes,
// and the answer is read back out of it afterwards -- that is the whole point
// of the hook.
struct Exception {
    int         type;   // +0x00
    const char* name;   // +0x04
    double      first;  // +0x08
    double      second; // +0x10
    double      answer; // +0x18
};
static_assert(sizeof(Exception) == 0x20);
static_assert(__builtin_offsetof(Exception, answer) == 0x18);
}  // namespace

// 0x007DA730. The library's own answer to an exception the caller has masked:
// the coprocessor will not trap, so the default result has to be written by
// hand and the sticky flag raised by hand. `flags` says what happened,
// `control` is the caller's control word -- a bit set there means masked --
// and the answer says whether every bit of `flags` was dealt with.
//
// Only one of the first four is ever taken: the original jumps straight to the
// precision test after each, and the value is only touched by the overflow and
// the underflow paths.
int FloatingPointExceptionPolicy::SettleMasked(int flags, double* value, int control) {
    int pending = flags & 0x1f;
    if ((flags & 0x8) != 0 && (control & 0x1) != 0) {
        RaiseHardwareExceptions(1);
        pending &= ~0x8;
    } else if ((flags & 0x4) != 0 && (control & 0x4) != 0) {
        RaiseHardwareExceptions(4);
        pending &= ~0x4;
    } else if ((flags & 0x1) != 0 && (control & 0x8) != 0) {
        RaiseHardwareExceptions(8);
        // Overflow. Which of the two large values the sign gets is the
        // rounding mode's business, and it lives in bits ten and eleven of the
        // control word: to nearest, up, down, towards zero.
        const double huge    = Global<const double>(NFS_AT(data_00906EC0));
        const double largest = Global<const double>(NFS_AT(data_00906ED0));
        const double zero    = Global<const double>(NFS_AT(sharedDoubleZero));
        switch (control & 0xc00) {
            case 0x000:
                *value = (*value > zero) ? huge : -huge;
                break;
            case 0x800:
                *value = (*value > zero) ? huge : -largest;
                break;
            case 0x400:
                *value = (*value > zero) ? largest : -huge;
                break;
            case 0xc00:
                *value = (*value > zero) ? largest : -largest;
                break;
            default:
                break;
        }
        pending &= ~0x1;
    } else if ((flags & 0x2) != 0 && (control & 0x10) != 0) {
        // Underflow. The value is rebuilt by hand: the mantissa is taken out
        // with its hidden bit put back, shifted right until the exponent
        // reaches the smallest one a double has, and put back with its sign.
        // Whatever falls off the bottom is a loss of precision, and that is
        // the second exception this path can raise.
        int inexact = 0;
        if ((flags & 0x10) != 0) {
            inexact = 1;
        }
        if (*value == Global<const double>(NFS_AT(sharedDoubleZero))) {
            inexact = 1;
        } else {
            int exponent = 0;
            double mantissa =
                ::nfs::runtime::DoubleExponent::Split(*value, &exponent);
            int shift = exponent - 0x600;
            if (shift < -1074) {
                mantissa = mantissa * Global<const double>(NFS_AT(sharedDoubleZero));
                inexact = 1;
            } else {
                const int negative = (mantissa < Global<const double>(NFS_AT(sharedDoubleZero))) ? 1 : 0;
                unsigned words[2];
                __builtin_memcpy(words, &mantissa, sizeof words);
                // The original writes the top word alone: sign and exponent
                // out, the hidden bit in. Over the whole high word that is the
                // same four-and-twenty bits.
                words[1] = (words[1] & 0x000fffffu) | 0x00100000u;
                for (; shift < -1021; shift += 1) {
                    if ((words[0] & 1u) != 0 && inexact == 0) {
                        inexact = 1;
                    }
                    words[0] >>= 1;
                    if ((words[1] & 1u) != 0) {
                        words[0] |= 0x80000000u;
                    }
                    words[1] >>= 1;
                }
                __builtin_memcpy(&mantissa, words, sizeof words);
                if (negative != 0) {
                    mantissa = -mantissa;
                }
            }
            *value = mantissa;
        }
        if (inexact != 0) {
            RaiseHardwareExceptions(0x10);
        }
        pending &= ~0x2;
    }
    if ((flags & 0x10) != 0 && (control & 0x20) != 0) {
        RaiseHardwareExceptions(0x20);
        pending &= ~0x10;
    }
    return (pending == 0) ? 1 : 0;
}

// 0x007DAB70. Which class of failure a set of exception bits is, in the order
// the library cares about: precision first, then overflow, divide, invalid
// and underflow.
int FloatingPointExceptionPolicy::Classify(int flags) {
    if ((flags & 0x20) != 0) {
        return 5;
    }
    if ((flags & 0x8) != 0) {
        return 1;
    }
    if ((flags & 0x4) != 0) {
        return 2;
    }
    if ((flags & 0x1) != 0) {
        return 3;
    }
    if ((flags & 0x2) != 0) {
        return 4;
    }
    return 0;
}

// 0x007DAAF0. The error number that goes with a class of failure: one is the
// domain error, two and three the range errors, and nothing else touches
// `errno` at all.
void FloatingPointExceptionPolicy::SetErrorNumber(int kind) {
    if (kind == 1) {
        ::nfs::runtime::ThreadErrors::Number() = 0x21;
    } else if (kind > 1 && kind <= 3) {
        ::nfs::runtime::ThreadErrors::Number() = 0x22;
    }
}

// 0x007DAC10, 11 callers. Read the x87 control word, replace the bits the
// mask selects and put it back; answer with the word as it was.
//
// The original sign-extends the old word both when it mixes it in and when it
// answers (`movsx`), so the answer is int, not unsigned; for every control
// word the hardware actually produces the top bit is zero and the two agree.
int FloatingPointExceptionPolicy::ExchangeControl(int value, int mask) {
    unsigned short current = 0;
    __asm__ __volatile__("fstcw %0" : "=m"(current));

    const int previous = static_cast<short>(current);
    const unsigned short next =
        static_cast<unsigned short>((value & mask) | (previous & ~mask));

    __asm__ __volatile__("fldcw %0" : : "m"(next) : "memory");
    return previous;
}

// 0x007DAA50. The one place that asks the program what it wants done. The
// record is filled, the caller's control word is put back before the hook runs
// -- the hook is the program's code and has no business with the library's
// rounding -- and a hook that answers zero means "I did not handle it", which
// is when `errno` is set. What the hook leaves in the record is the answer;
// with no name for the routine there is no hook to call at all.
double FloatingPointExceptionPolicy::DispatchMatherr(int type, int code, double first, double second,
                         double answer, int saved) {
    const char* const name = RoutineName(code);
    if (name == nullptr) {
        ::nfs::runtime::FloatingPointExceptionPolicy::ExchangeControl(saved, 0xffff);
        ::nfs::runtime::FloatingPointExceptionPolicy::SetErrorNumber(type);
        return answer;
    }
    Exception record;
    record.type   = type;
    record.name   = name;
    record.first  = first;
    record.second = second;
    record.answer = answer;
    ::nfs::runtime::FloatingPointExceptionPolicy::ExchangeControl(saved, 0xffff);
    if (MathErrors::DefaultHandler(&record) == 0) {
        ::nfs::runtime::FloatingPointExceptionPolicy::SetErrorNumber(type);
    }
    return record.answer;
}

// 0x007DAC40 raises the selected sticky x87 flags by executing operations.
void FloatingPointExceptionPolicy::RaiseHardwareExceptions(int flags) {
    volatile int  narrow;
    volatile double wide;
    if ((flags & 0x1) != 0) {
        __asm__ volatile("fldt %1\n\tfistpl %0\n\tfwait"
                         : "=m"(narrow)
                         : "m"(Global<const long double>(NFS_AT(data_00906FD0))));
    }
    if ((flags & 0x8) != 0) {
        __asm__ volatile("fstsw %%ax" : : : "ax");
        __asm__ volatile("fldt %1\n\tfstpl %0"
                         : "=m"(wide)
                         : "m"(Global<const long double>(NFS_AT(data_00906FD0))));
        __asm__ volatile("fstsw %%ax" : : : "ax");
    }
    if ((flags & 0x10) != 0) {
        __asm__ volatile("fldt %1\n\tfstpl %0\n\tfwait"
                         : "=m"(wide)
                         : "m"(Global<const long double>(NFS_AT(data_00906FDC))));
    }
    if ((flags & 0x4) != 0) {
        // Two pushes and two pops: the coprocessor stack is where it was, so
        // there is nothing here for the compiler to know about.
        __asm__ volatile("fldz\n\tfld1\n\tfdivrp %st,%st(1)\n\tfstp %st(0)\n\tfwait");
    }
    if ((flags & 0x20) != 0) {
        __asm__ volatile("fldpi\n\tfstpl %0\n\tfwait" : "=m"(wide));
    }
}

namespace {
// The callback sees the original shared string object, including the
// names stored inside a larger string group.
struct MathRoutineName {
    unsigned code;
    const char* name;
};
static_assert(sizeof(MathRoutineName) == 8);
static_assert(offsetof(MathRoutineName, name) == 4);
constexpr int kMathRoutineCount = 29;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const char kLog10Text[] __asm__("rdata_008A359C");
extern const char kSqrtText[] __asm__("rdata_008A358C");
extern const char kSinhText[] __asm__("rdata_008A35BC");
extern const char kCoshText[] __asm__("rdata_008A35B4");
extern const char kTanhText[] __asm__("rdata_008A35AC");
extern const char kAsinText[] __asm__("rdata_008A35DC");
extern const char kAcosText[] __asm__("rdata_008A35D4");
extern const char kAtanText[] __asm__("rdata_008A35CC");
extern const char kAtan2Text[] __asm__("rdata_008A35C4");
extern const char kCeilText[] __asm__("rdata_008A3584");
extern const char kFloorText[] __asm__("rdata_008A3578");
extern const char kFabsText[] __asm__("rdata_008BD378");
extern const char kModfText[] __asm__("rdata_008BD2D8");
extern const char kLdexpText[] __asm__("rdata_008BD370");
extern const char kCabsText[] __asm__("rdata_008BD368");
extern const char kHypotText[] __asm__("rdata_008BD360");
extern const char kFmodText[] __asm__("rdata_008BD358");
extern const char kFrexpText[] __asm__("rdata_008BD350");
extern const char kLogbText[] __asm__("rdata_008BD33C");
extern const char kNextafterText[] __asm__("rdata_008BD330");

constinit const MathRoutineName kMathRoutineNames[kMathRoutineCount] = {
    {20, kLog10Text + 12},  // exp
    {29, kSqrtText + 8},  // pow
    {26, kLog10Text + 8},  // log
    {27, kLog10Text},
    {31, kSinhText},
    {19, kCoshText},
    {33, kTanhText},
    {14, kAsinText},
    {13, kAcosText},
    {15, kAtanText},
    {16, kAtan2Text},
    {5, kSqrtText},
    {30, kAsinText + 16},  // sin
    {18, kAsinText + 12},  // cos
    {32, kAsinText + 8},  // tan
    {12, kCeilText},
    {11, kFloorText},
    {21, kFabsText},
    {28, kModfText},
    {25, kLdexpText},
    {17, kCabsText},
    {24, kHypotText},
    {22, kFmodText},
    {23, kFrexpText},
    {34, kLogbText + 16},  // _y0
    {35, kLogbText + 12},  // _y1
    {36, kLogbText + 8},  // _yn
    {37, kLogbText},
    {38, kNextafterText},
};
#endif
}  // namespace

// 0x007DAB30 resolves the routine identifier for the math error record.
const char* FloatingPointExceptionPolicy::RoutineName(int code) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    const auto* const table = ::nfs::Opaque<const MathRoutineName*>(kMathRoutineNames);
#else
    const auto* const table = ::nfs::OpaqueAt<const MathRoutineName>(0x00906ee8u);
#endif
    for (int index = 0; index < kMathRoutineCount; ++index) {
        if (table[index].code == static_cast<unsigned>(code)) {
            return table[index].name;
        }
    }
    return nullptr;
}

// 0x007D9FA0 reports an argument error or sets errno directly.
double FloatingPointExceptionPolicy::ReportDomain(int code, double value, int saved) {
    if (Global<int>(NFS_AT(data_00907390)) == 0) {
        return ::nfs::runtime::FloatingPointExceptionPolicy::DispatchMatherr(
            1, code, value, Global<const double>(NFS_AT(sharedDoubleZero)), value, saved);
    }
    ::nfs::runtime::ThreadErrors::Number() = 0x21;
    ::nfs::runtime::FloatingPointExceptionPolicy::ExchangeControl(saved, 0xffff);
    return value;
}

// 0x007DA000 carries both inputs and their sum to the error policy.
double FloatingPointExceptionPolicy::ReportDomainWithSum(int code, double first, double second, int saved) {
    const double sum = first + second;
    if (Global<int>(NFS_AT(data_00907390)) == 0) {
        return ::nfs::runtime::FloatingPointExceptionPolicy::DispatchMatherr(1, code, first, second,
                                                      sum, saved);
    }
    ::nfs::runtime::ThreadErrors::Number() = 0x21;
    ::nfs::runtime::FloatingPointExceptionPolicy::ExchangeControl(saved, 0xffff);
    return sum;
}

}  // namespace nfs::runtime
