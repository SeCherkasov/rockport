#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/ai/pursuit/pursuit_speed_history.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
long double Load(const volatile unsigned& word) {
    long double value;
    asm volatile("flds %1" : "=t"(value) : "m"(word) : "memory");
    return value;
}
long double UnsignedValue(unsigned value) {
    const int signedValue = __builtin_bit_cast(int, value);
    long double wide;
    asm volatile("fildl %1" : "=t"(wide) : "m"(signedValue) : "memory");
    if ((value & 0x80000000u) != 0) {
        asm volatile("fadds %1" : "+t"(wide)
            : "m"(Constant(NFS_AT(sharedUnsigned32WrapFloat))) : "memory");
    }
    return wide;
}
// Both operations floor through two original conversions. The comparison
// uses the binary32 snapshot, while conversion consumes the wide value.
unsigned WholeIntervals(long double scaled) {
    float rounded;
    asm volatile("fsts %0" : "=m"(rounded) : "t"(scaled) : "memory");
    const int truncated = math::IntegerConversion::ToInt32(scaled);
    long double whole;
    unsigned short status;
    asm volatile("fildl %[integer]\n\tfcoms %[rounded]\n\tfnstsw %%ax"
        : "=t"(whole), "=a"(status)
        : [integer] "m"(truncated), [rounded] "m"(rounded) : "cc", "memory");
    if ((status & 0x4100u) == 0) {
        asm volatile("fsubs %1" : "+t"(whole)
            : "m"(Constant(NFS_AT(sharedUnitAndBaseInterface))) : "memory");
    }
    return static_cast<unsigned>(math::IntegerConversion::ToInt32(whole));
}
long double DueIntervals(const volatile unsigned& elapsed,
                         const volatile unsigned& carried) {
    long double scaled;
    asm volatile("flds %[elapsed]\n\tfadds %[carried]\n\tfmuls %[rate]"
        : "=t"(scaled) : [elapsed] "m"(elapsed), [carried] "m"(carried),
          [rate] "m"(Constant(NFS_AT(earlySharedFloatEight))) : "memory");
    return scaled;
}
long double PastIntervals(const volatile unsigned& back,
                          const volatile unsigned& carried) {
    long double scaled;
    asm volatile("flds %[back]\n\tfsubs %[carried]\n\tfmuls %[rate]"
        : "=t"(scaled) : [back] "m"(back), [carried] "m"(carried),
          [rate] "m"(Constant(NFS_AT(earlySharedFloatEight))) : "memory");
    return scaled;
}
long double InverseElapsed(const volatile unsigned& elapsed) {
    long double inverse;
    asm volatile("flds %[one]\n\tfdivs %[elapsed]" : "=t"(inverse)
        : [one] "m"(Constant(NFS_AT(sharedUnitAndBaseInterface))),
          [elapsed] "m"(elapsed) : "memory");
    return inverse;
}
unsigned short CompareWords(const volatile unsigned& left,
                            const volatile unsigned& right) {
    unsigned short status;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax" : "=a"(status)
        : "m"(left), "m"(right) : "st", "cc", "memory");
    return status;
}
}  // namespace

void PursuitSpeedHistory::RecordSample(unsigned step, long double inverseElapsed,
                                      const volatile unsigned& actualValue) {
    const unsigned next = (cursor + 1u) & 15u;
    const long double previous = Load(currentValue);
    const long double wideStep = UnsignedValue(step);
    cursor = next;
    // Each source is wide until the one native FST32 into its ring slot.
    // In particular the incoming value is read after publishing the cursor.
    asm volatile("fldt %[inverse]\n\tfldt %[previous]\n\tfldt %[step]\n\tfmuls %[period]\n\t"
        "fsubs %[carried]\n\tfmul %%st(2),%%st\n\t"
        "flds %[value]\n\tfsub %%st(2),%%st\n\tfmulp %%st,%%st(1)\n\t"
        "fadd %%st(1),%%st\n\tfstps %[slot]\n\tfstp %%st(0)\n\tfstp %%st(0)"
        : [slot] "=m"(samples[next])
        : [previous] "m"(previous), [step] "m"(wideStep),
          [period] "m"(Constant(NFS_AT(earlySharedFloatOneEighth))),
          [carried] "m"(carriedTime), [inverse] "m"(inverseElapsed),
          [value] "m"(actualValue) : "st", "st(1)", "st(2)", "st(3)", "memory");
}

unsigned PursuitSpeedHistory::RecordDue(const volatile unsigned& actualValue,
                                      const volatile unsigned& actualElapsed) {
    const unsigned due = WholeIntervals(DueIntervals(actualElapsed, carriedTime));
    unsigned covered = 0;
    if (__builtin_bit_cast(int, due) >= 4) {
        const long double inverse = InverseElapsed(actualElapsed);
        const unsigned blocks = ((due - 4u) >> 2) + 1u;
        covered = blocks * 4u;
        unsigned step = 1;
        for (unsigned block = 0; block != blocks; ++block) {
            RecordSample(step++, inverse, actualValue);
            RecordSample(step++, inverse, actualValue);
            RecordSample(step++, inverse, actualValue);
            RecordSample(step++, inverse, actualValue);
        }
    }
    if (covered < due) {
        const long double inverse = InverseElapsed(actualElapsed);
        unsigned remaining = due - covered;
        unsigned step = covered + 1u;
        do { RecordSample(step++, inverse, actualValue); } while (--remaining != 0);
    }
    long double spent = UnsignedValue(due);
    asm volatile("fmuls %1" : "+t"(spent)
        : "m"(Constant(NFS_AT(earlySharedFloatOneEighth))) : "memory");
    const unsigned value = actualValue;
    currentValue = value;
    // The elapsed cell can alias the current-value store above.
    asm volatile("fsubrs %[elapsed]\n\tfadds %[carried]\n\tfstps %[carried]"
        : [carried] "+m"(carriedTime)
        : "t"(spent), [elapsed] "m"(actualElapsed) : "st", "memory");
    return value;  // Native's final MOV EAX,[original S4].
}

long double PursuitSpeedHistory::SampleRecent(const volatile unsigned& actualBack) const {
    const unsigned latest = cursor & 15u;
    long double result;
    asm volatile("flds %[latest]\n\tflds %[carried]\n\tfsubs %[back]\n\t"
        "fdivs %[carried]\n\tflds %[current]\n\tfsub %%st(2),%%st\n\t"
        "fmulp %%st,%%st(1)\n\tfaddp %%st,%%st(1)"
        : "=t"(result) : [latest] "m"(samples[latest]),
          [carried] "m"(carriedTime), [back] "m"(actualBack),
          [current] "m"(currentValue) : "st(1)", "st(2)", "memory");
    return result;
}

long double PursuitSpeedHistory::SampleInterval(unsigned intervals, unsigned newest,
                                               const volatile unsigned& actualBack) const {
    const unsigned older = (newest - intervals) & 15u;
    const unsigned newer = (older + 1u) & 15u;
    const long double count = UnsignedValue(intervals);
    long double result;
    asm volatile("flds %[older]\n\tflds %[newer]\n\tfsub %%st(1),%%st\n\t"
        "fldt %[count]\n\tfmuls %[period]\n\tfsubs %[back]\n\tfadds %[carried]\n\t"
        "fmulp %%st,%%st(1)\n\tfmuls %[rate]\n\tfaddp %%st,%%st(1)"
        : "=t"(result) : [older] "m"(samples[older]), [newer] "m"(samples[newer]),
          [count] "m"(count), [period] "m"(Constant(NFS_AT(earlySharedFloatOneEighth))),
          [back] "m"(actualBack), [carried] "m"(carriedTime),
          [rate] "m"(Constant(NFS_AT(earlySharedFloatEight)))
        : "st(1)", "st(2)", "memory");
    return result;
}

long double PursuitSpeedHistory::SampleBack(const volatile unsigned& actualBack) const {
    const unsigned short reach = CompareWords(actualBack, carriedTime) & 0x4100u;
    // Native JP after TEST AH,41 also takes the unordered history branch.
    if (reach != 0 && reach != 0x4100u) {
        unsigned short span;
        asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax" : "=a"(span)
            : "m"(carriedTime), "m"(Constant(NFS_AT(sharedGeometryEpsilon)))
            : "st", "cc", "memory");
        const unsigned threshold = span & 0x0500u;
        if (threshold != 0 && threshold != 0x0500u) return Load(currentValue);
        return SampleRecent(actualBack);
    }
    const unsigned intervals = WholeIntervals(PastIntervals(actualBack, carriedTime)) + 1u;
    const unsigned newest = cursor;
    if (intervals >= 16u) return Load(samples[(newest + 1u) & 15u]);
    return SampleInterval(intervals, newest, actualBack);
}

}  // namespace nfs::ai
