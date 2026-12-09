#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/powertrain/engine_drivetrain.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
long double LerpBetweenOwnerEnds(const void*, const void*, const void*);
float InverseLerp_401ae0(float, float, float);
}
namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Float = float __attribute__((may_alias));
const volatile Float& AsFloat(const volatile unsigned& word) {
    return *reinterpret_cast<const volatile Float*>(&word);
}
volatile Float& AsFloat(volatile unsigned& word) {
    return *reinterpret_cast<volatile Float*>(&word);
}
unsigned ReadWord(unsigned address, unsigned offset) {
    return *reinterpret_cast<const volatile Word*>(address + offset);
}
const volatile Float& ReadFloat(unsigned address, unsigned offset) {
    return *reinterpret_cast<const volatile Float*>(address + offset);
}
const volatile Float& Zero() {
    return *reinterpret_cast<const volatile Float*>(NFS_AT(sharedFloatZero));
}
const volatile Float& One() {
    return *reinterpret_cast<const volatile Float*>(NFS_AT(sharedUnitAndBaseInterface));
}
const volatile Float& Quarter() {
    return *reinterpret_cast<const volatile Float*>(NFS_AT(sharedFloatQuarter));
}
inline void Ordered(long double& value) {
    asm volatile("" : "+t"(value) : : "memory");
}
inline __attribute__((always_inline))
void Publish(volatile unsigned& home, long double value) {
    asm volatile("fstps %0" : "=m"(AsFloat(home)) : "t"(value) : "st", "memory");
}
inline __attribute__((always_inline))
void PublishKeep(volatile unsigned& home, long double& value) {
    asm volatile("fsts %0" : "=m"(AsFloat(home)), "+t"(value) : : "memory");
}

// Status words are physical replies, including TOP and EAX's untouched high
// half. The compiler's wide temporaries stay outside these noipa boundaries.
__attribute__((noipa, force_align_arg_pointer))
unsigned Compare(const volatile Float& value, const volatile Float& bound,
                 unsigned reply) {
    asm volatile("flds %[value]\n\tfcomps %[bound]\n\tfnstsw %%ax"
        : "+a"(reply) : [value] "m"(value), [bound] "m"(bound)
        : "st", "memory");
    return reply;
}
__attribute__((noipa, force_align_arg_pointer))
long double CompareSpool(const volatile Float& spool, unsigned& reply) {
    long double held;
    unsigned status = reply;
    asm volatile("flds %[spool]\n\tflds %[zero]\n\tfcomps %[spool]\n\tfnstsw %%ax"
        : "=t"(held), "+a"(status)
        : [spool] "m"(spool), [zero] "m"(Zero()) : "st(1)", "memory");
    reply = status;
    return held;
}
// Native publishes the low end between FCOMP and FNSTSW, after loading high.
__attribute__((noipa, force_align_arg_pointer))
unsigned CompareHighAndPublishLow(InductionBoostArguments& args,
                                  unsigned low, unsigned reply) {
    asm volatile("flds %[high]\n\tfcomps %[zero]\n\tmov %[low],%[home]\n\tfnstsw %%ax"
        : "+a"(reply), [home] "=m"(args.spoolOrLow)
        : [high] "m"(AsFloat(args.pressureOrHigh)), [zero] "m"(Zero()),
          [low] "r"(low) : "st", "memory");
    return reply;
}
// Both pressure paths load high before refreshing the induction record, then
// compare low. The held record survives the following ramp callback.
__attribute__((noipa, force_align_arg_pointer))
unsigned ComparePeak(InductionBoostArguments& args, unsigned induction,
                     unsigned& heldRecord, unsigned reply) {
    unsigned record;
    asm volatile("flds %[high]\n\tmov 8(%[induction]),%[record]\n\t"
                 "fcomps %[low]\n\tfnstsw %%ax"
        : "+a"(reply), [record] "=&r"(record)
        : [induction] "r"(induction), [high] "m"(AsFloat(args.pressureOrHigh)),
          [low] "m"(AsFloat(args.spoolOrLow)) : "st", "memory");
    heldRecord = record;
    return reply;
}
bool Greater(unsigned status) { return (status & 0x4100u) == 0; }
bool Less(unsigned status) { return (status & 0x0500u) == 0x0100u; }

// The two existing providers return ST0; their physical EAX is transported,
// rather than declaring an invented integer return type. Both are cdecl3.
#define NFS_INDUCTION_CALL(Name, Target) \
__attribute__((noipa, force_align_arg_pointer)) \
long double Name(unsigned first, unsigned second, unsigned third, unsigned& reply) { \
    long double value; \
    unsigned physical = reply; \
    asm volatile("push %[third]\n\tpush %[second]\n\tpush %[first]\n\t" \
                 "call %c[target]\n\tadd $12,%%esp" \
        : "=t"(value), "+a"(physical) \
        : [first] "r"(first), [second] "r"(second), [third] "r"(third), \
          [target] "i"(&Target) \
        : "ecx", "edx", "cc", "memory", "st(1)", "st(2)", "st(3)", \
          "st(4)", "st(5)", "st(6)", "st(7)"); \
    reply = physical; \
    return value; \
}
NFS_INDUCTION_CALL(ReadSpoolPoint, ::nfs::math::LerpBetweenOwnerEnds)
NFS_INDUCTION_CALL(ReadRamp, ::nfs::math::InverseLerp_401ae0)
#undef NFS_INDUCTION_CALL

struct NativeInductionReading {
    long double value;
    unsigned reply;
};
static_assert(offsetof(NativeInductionReading, reply) == 12);
static_assert(sizeof(NativeInductionReading) == 16);
__attribute__((noipa, force_align_arg_pointer))
void ReadInduction(InductionBoostArguments* args, NativeInductionReading* out,
                   unsigned incomingReply) {
    out->reply = incomingReply;
    out->value = EngineTuning::InductionBoost(*args, out->reply);
}
} // namespace

__attribute__((noipa, force_align_arg_pointer))
long double EngineTuning::InductionBoost(InductionBoostArguments& args,
                                         unsigned& reply) {
    // Pressure is held before clearing it; the clear may alias any input home.
    const unsigned pressure = args.pressureOrHigh;
    if (pressure != 0) *reinterpret_cast<volatile Word*>(pressure) = 0;
    volatile unsigned clamped;
    reply = Compare(AsFloat(args.spoolOrLow), One(), reply);
    if (!Less(reply)) {
        Publish(clamped, One());
    } else {
        long double held = CompareSpool(AsFloat(args.spoolOrLow), reply);
        if (Greater(reply)) {
            asm volatile("fstp %%st(0)" : : "t"(held) : "st", "memory");
            clamped = 0;
        }
        else Publish(clamped, held);
    }

    const unsigned engine = args.engineOrBoost;
    const unsigned engineRecord = ReadWord(engine, 8);
    const unsigned tuning = args.tunings;
    const unsigned idle = ReadWord(engineRecord, 0x5c);
    const unsigned induction = args.inductionOrRatio;
    const unsigned redline = ReadWord(engineRecord, 0x58);
    args.engineOrBoost = 0;
    reply = redline;
    Publish(args.inductionOrRatio, ReadSpoolPoint(engine, induction, tuning, reply));

    const unsigned record = ReadWord(induction, 8);
    const unsigned high = ReadWord(record, 0x18);
    const unsigned low = ReadWord(record, 0);
    const unsigned vacuum = ReadWord(record, 8);
    args.pressureOrHigh = high;
    reply = CompareHighAndPublishLow(args, low, vacuum);
    bool enabled = Greater(reply);
    if (!enabled) {
        reply = Compare(AsFloat(args.spoolOrLow), Zero(), reply);
        enabled = Greater(reply);
    }
    if (enabled) {
        if (tuning != 0) {
            long double adjustment = ReadFloat(tuning, 0x18);
            Ordered(adjustment);
            long double reduction = static_cast<long double>(AsFloat(args.spoolOrLow)) * adjustment;
            Ordered(reduction);
            reduction *= Quarter();
            Ordered(reduction);
            long double tunedLow = static_cast<long double>(AsFloat(args.spoolOrLow)) - reduction;
            Publish(args.spoolOrLow, tunedLow);
            adjustment *= Quarter();
            Ordered(adjustment);
            adjustment += One();
            Ordered(adjustment);
            Publish(args.pressureOrHigh, adjustment * AsFloat(args.pressureOrHigh));
        }
        reply = Compare(AsFloat(args.rpm), AsFloat(args.inductionOrRatio), reply);
        if ((reply & 0x0100u) == 0) {
            const unsigned point = args.inductionOrRatio;
            const unsigned rpm = args.rpm;
            reply = rpm;
            long double ratio = ReadRamp(rpm, point, redline, reply);
            long double lowShare = static_cast<long double>(One()) - ratio;
            Ordered(lowShare);
            lowShare *= AsFloat(args.spoolOrLow);
            Ordered(lowShare);
            ratio *= AsFloat(args.pressureOrHigh);
            Ordered(ratio);
            Publish(args.engineOrBoost, lowShare + ratio);
            if (pressure != 0) {
                unsigned pressureRecord;
                reply = ComparePeak(args, induction, pressureRecord, reply);
                const unsigned peak = Greater(reply) ? args.pressureOrHigh : args.spoolOrLow;
                args.spoolOrLow = peak;
                reply = args.spoolOrLow;
                const unsigned boost = args.engineOrBoost;
                long double share = ReadRamp(boost, 0, reply, reply);
                share *= ReadFloat(pressureRecord, 0x14);
                Ordered(share);
                Publish(*reinterpret_cast<volatile Word*>(pressure), share * AsFloat(clamped));
            }
        } else {
            reply = Compare(AsFloat(vacuum), Zero(), reply);
            if (Less(reply)) {
                const unsigned point = args.inductionOrRatio;
                reply = idle;
                const unsigned rpm = args.rpm;
                long double ratio = ReadRamp(rpm, idle, point, reply);
                PublishKeep(args.inductionOrRatio, ratio);
                Publish(args.engineOrBoost, ratio * AsFloat(vacuum));
                if (pressure != 0) {
                    unsigned pressureRecord;
                    reply = ComparePeak(args, induction, pressureRecord, reply);
                    unsigned peak;
                    if (Greater(reply)) peak = args.pressureOrHigh;
                    else { peak = args.spoolOrLow; reply = peak; }
                    args.spoolOrLow = peak;
                    const unsigned outgoingPeak = args.spoolOrLow;
                    volatile unsigned negativeBoost;
                    Publish(negativeBoost, -static_cast<long double>(AsFloat(args.engineOrBoost)));
                    long double share = ReadRamp(negativeBoost, 0, outgoingPeak, reply);
                    share *= ReadFloat(pressureRecord, 0x14);
                    Ordered(share);
                    share *= AsFloat(args.inductionOrRatio);
                    Ordered(share);
                    Publish(*reinterpret_cast<volatile Word*>(pressure), -share);
                }
            }
        }
    }
    long double result = AsFloat(clamped);
    Ordered(result);
    return result * AsFloat(args.engineOrBoost);
}

long double EngineTuning::Boost(InductionBoostInput input) {
    InductionBoostArguments args{input.engine, input.induction, input.rpmBits,
                                input.spoolBits, input.tunings, input.pressure};
    // The initial comparison high half does not affect the value; before
    // the first callback the native algorithm seeds reply with redline bits.
    unsigned reply = 0;
    return InductionBoost(args, reply);
}

// cdecl6, actual input homes, bare RET, wide ST0 plus the native full EAX.
__attribute__((naked, noipa))
long double EngineTuning::InductionBoostEntry(void*, void*, float, float,
                                               void*, float*) {
    asm volatile("push %%ebp\n\tmov %%esp,%%ebp\n\tsub $16,%%esp\n\t"
        "push %%eax\n\tlea -16(%%ebp),%%eax\n\tpush %%eax\n\t"
        "lea 8(%%ebp),%%eax\n\tpush %%eax\n\t"
        "call %c[body]\n\tadd $12,%%esp\n\t"
        "fldt -16(%%ebp)\n\tmov -4(%%ebp),%%eax\n\tleave\n\tret"
        : : [body] "i"(&ReadInduction) : "memory");
}
} // namespace nfs::car
NFS_BIND_CODE(0x0066bcc0, nfs::car::EngineTuning::InductionBoostEntry);
NFS_DIAGNOSTIC_CODE(0x0066bcc0, nfs::car::EngineTuning::InductionBoostEntry);
