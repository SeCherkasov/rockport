#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/car/powertrain/engineracer.h"
#include "game/car/powertrain/enginetraffic.h"
#include "game/car/powertrain/enginespline.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) WheelQueryTable {
    Word unk_00[0x30 / 4];
    Word slippage;
    Word unk_34[(0x50 - 0x34) / 4];
    Word angularVelocity;
};
struct __attribute__((may_alias)) AxleLoadRecord {
    unsigned char unk_00[0x70];
    volatile float frontLoad;
};
static_assert(offsetof(WheelQueryTable, slippage) == 0x30);
static_assert(offsetof(WheelQueryTable, angularVelocity) == 0x50);
static_assert(offsetof(AxleLoadRecord, frontLoad) == 0x70);

unsigned Table(unsigned receiver) {
    return *reinterpret_cast<const volatile Word*>(receiver);
}
const volatile WheelQueryTable& WheelTable(unsigned receiver) {
    return *reinterpret_cast<const volatile WheelQueryTable*>(Table(receiver));
}
const volatile float& FrontLoad(const void* record) {
    return static_cast<const AxleLoadRecord*>(record)->frontLoad;
}
const volatile float& Zero() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
}
const volatile float& One() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
}
float Half() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedGeneralHalf));
}
inline void Ordered(long double& value) {
    asm volatile("" : "+t"(value) : : "memory");
}
inline __attribute__((always_inline))
void Publish(volatile float& home, long double value) {
    asm volatile("fstps %0" : "=m"(home) : "t"(value) : "st", "memory");
}

// Only the callback packet is typed here; EAX is a physical borrowed reply.
__attribute__((noipa, force_align_arg_pointer))
unsigned ReadGear(unsigned target, unsigned receiver, unsigned reply) {
    asm volatile("call *%[target]" : "+a"(reply), "+c"(receiver)
        : [target] "r"(target)
        : "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
__attribute__((noipa, force_align_arg_pointer))
long double ReadWheel(unsigned target, unsigned receiver, unsigned index,
                      unsigned& physicalReply) {
    unsigned reply = physicalReply;
    long double value;
    asm volatile("push %[index]\n\tcall *%[target]"
        : "=t"(value), "+a"(reply), "+c"(receiver)
        : [target] "r"(target), [index] "r"(index)
        : "edx", "cc", "memory", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    physicalReply = reply;
    return value;
}

// Regular FCOMP leaves the native comparison stack empty. noipa keeps the
// caller's compiler temporaries outside the status-word TOP calculation.
__attribute__((noipa, force_align_arg_pointer))
unsigned CompareLoad(const volatile float& value, const volatile float& bound,
                     unsigned reply) {
    asm volatile("flds %[value]\n\tfcomps %[bound]\n\tfnstsw %%ax"
        : "+a"(reply) : [value] "m"(value), [bound] "m"(bound)
        : "memory", "st");
    return reply;
}
// Traffic compares without popping its wide axle value: its physical status
// has one live x87 value. Pop only after capturing that status in AX.
__attribute__((noipa, force_align_arg_pointer))
unsigned CompareAxle(const long double& value, const volatile float& bound,
                     unsigned reply) {
    asm volatile("fldt %[value]\n\tfcoms %[bound]\n\tfnstsw %%ax\n\t"
                 "fstp %%st(0)"
        : "+a"(reply) : [value] "m"(value), [bound] "m"(bound)
        : "memory", "st");
    return reply;
}
// Spline's final load gate executes above the already-computed wide total.
__attribute__((noipa, force_align_arg_pointer))
unsigned CompareAboveTotal(const long double& total,
                           const volatile float& value,
                           const volatile float& bound, unsigned reply) {
    asm volatile("fldt %[total]\n\tflds %[value]\n\tfcomps %[bound]\n\t"
                 "fnstsw %%ax\n\tfstp %%st(0)"
        : "+a"(reply)
        : [total] "m"(total), [value] "m"(value), [bound] "m"(bound)
        : "memory", "st", "st(1)");
    return reply;
}
bool Less(unsigned status) { return (status & 0x0500u) == 0x0100u; }
bool Greater(unsigned status) { return (status & 0x4100u) == 0; }

// The receiver is held across the pair, but its table is reloaded before the
// second callback. Only the first result is narrowed before the addition.
__attribute__((noipa, force_align_arg_pointer))
long double AxleSum(unsigned held, unsigned first, unsigned second,
                    bool slippage, unsigned& reply) {
    volatile float firstHome;
    const auto& firstTable = WheelTable(held);
    const unsigned firstTarget = slippage ? firstTable.slippage
                                          : firstTable.angularVelocity;
    Publish(firstHome, ReadWheel(firstTarget, held, first, reply));
    reply = Table(held);
    const auto& secondTable =
        *reinterpret_cast<const volatile WheelQueryTable*>(reply);
    const unsigned secondTarget = slippage ? secondTable.slippage
                                           : secondTable.angularVelocity;
    const long double other = ReadWheel(secondTarget, held, second, reply);
    return other + firstHome;
}

struct NativeWheelReading {
    long double value;
    unsigned reply;
};
static_assert(sizeof(long double) == 12);
static_assert(offsetof(NativeWheelReading, value) == 0);
static_assert(offsetof(NativeWheelReading, reply) == 12);
static_assert(sizeof(NativeWheelReading) == 16);

__attribute__((noipa, force_align_arg_pointer))
void ReadRacer(EngineRacer* engine, NativeWheelReading* out) {
    out->value = engine->DriveWheelSlippage(out->reply);
}
__attribute__((noipa, force_align_arg_pointer))
void ReadTraffic(EngineTraffic* engine, NativeWheelReading* out) {
    out->value = engine->DifferentialAngularVelocity(out->reply);
}
__attribute__((noipa, force_align_arg_pointer))
void ReadSpline(EngineSpline* engine, NativeWheelReading* out) {
    out->value = engine->DifferentialAngularVelocity(out->reply);
}
}  // namespace

__attribute__((noipa, force_align_arg_pointer))
long double EngineRacer::DriveWheelSlippage(unsigned& reply) {
    volatile float rear = 0.0f;
    volatile int counted = 0;
    const auto* const initialRecord = transmissionRecord;
    reply = CompareLoad(initialRecord->frontLoad, One(),
                        reinterpret_cast<unsigned>(initialRecord));
    if (Less(reply)) {
        const unsigned held = reinterpret_cast<unsigned>(wheelSet);
        counted = 2;
        Publish(rear, AxleSum(held, 2, 3, true, reply));
    }
    reply = CompareLoad(transmissionRecord->frontLoad, Zero(), reply);
    if (Greater(reply)) {
        const int total = counted + 2;
        const unsigned held = reinterpret_cast<unsigned>(wheelSet);
        counted = total;
        // Native ADD EAX,2 publishes the count as the first front-call seed.
        reply = static_cast<unsigned>(total);
        const long double front = AxleSum(held, 1, 0, true, reply);
        return (front + rear) / counted;
    }
    // The native zero-axle case intentionally performs 0/0 here.
    return static_cast<long double>(rear) / counted;
}

__attribute__((noipa, force_align_arg_pointer))
long double EngineTraffic::DifferentialAngularVelocity(unsigned& reply) {
    const unsigned gate = reinterpret_cast<unsigned>(&transmission);
    const unsigned gateTable = Table(gate);
    const unsigned target =
        *reinterpret_cast<const volatile Word*>(gateTable + 4);
    reply = ReadGear(target, gate, gateTable);
    const bool floored = reply == 0;
    volatile float front = 0.0f;
    reply = CompareLoad(FrontLoad(transmissionRecord), Zero(), reply);
    if (Greater(reply)) {
        const unsigned held = reinterpret_cast<unsigned>(simulationOwner);
        long double mean = AxleSum(held, 1, 0, false, reply) * Half();
        Ordered(mean);
        reply = CompareAxle(mean, Zero(), reply);
        if (!(floored ? Less(reply) : Greater(reply))) mean = Zero();
        Publish(front, mean);
    }
    reply = CompareLoad(FrontLoad(transmissionRecord), One(), reply);
    if (Less(reply)) {
        const unsigned held = reinterpret_cast<unsigned>(simulationOwner);
        long double mean = AxleSum(held, 3, 2, false, reply) * Half();
        Ordered(mean);
        reply = CompareAxle(mean, front, reply);
        if (floored ? Less(reply) : Greater(reply)) return mean;
    }
    return front;
}

__attribute__((noipa, force_align_arg_pointer))
long double EngineSpline::DifferentialAngularVelocity(unsigned& reply) {
    volatile float rear = 0.0f;
    const auto* const initialRecord = differentialState;
    reply = CompareLoad(FrontLoad(initialRecord), One(),
                        reinterpret_cast<unsigned>(initialRecord));
    if (Less(reply)) {
        const unsigned held = reinterpret_cast<unsigned>(shiftWheels);
        Publish(rear, AxleSum(held, 3, 2, false, reply) * Half());
    }
    reply = CompareLoad(FrontLoad(differentialState), Zero(), reply);
    if (Greater(reply)) {
        const unsigned held = reinterpret_cast<unsigned>(shiftWheels);
        const long double pair = AxleSum(held, 1, 0, false, reply);
        const auto* const lastRecord = differentialState;
        long double total = pair * Half() + rear;
        Ordered(total);
        reply = CompareAboveTotal(total, FrontLoad(lastRecord), One(), reply);
        if (Less(reply)) total *= Half();
        return total;
    }
    return rear;
}

// These zero-argument fronts return both native result channels. The helper
// publishes an exact TBYTE home and a full EAX word, never a normalized bool.
#define NFS_WHEEL_READING_ENTRY(owner, name, reader) \
__attribute__((naked, noipa)) \
long double NFS_THISCALL owner::name(void*) { \
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "mov %%esp, %%ebp\n\t" \
                 "sub $16, %%esp\n\t.cfi_adjust_cfa_offset 16\n\t" \
                 "lea -16(%%ebp), %%eax\n\t" \
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "call %P0\n\t" \
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
                 "fldt -16(%%ebp)\n\t" \
                 "mov -4(%%ebp), %%eax\n\t" \
                 "leave\n\t.cfi_adjust_cfa_offset -20\n\tret" \
                 : : "i"(&reader) : "memory"); \
}
NFS_WHEEL_READING_ENTRY(EngineRacer, DriveWheelSlippageEntry, ReadRacer)
NFS_WHEEL_READING_ENTRY(EngineTraffic, DifferentialAngularVelocityEntry, ReadTraffic)
NFS_WHEEL_READING_ENTRY(EngineSpline, DifferentialAngularVelocityEntry, ReadSpline)
#undef NFS_WHEEL_READING_ENTRY
}  // namespace nfs::car

NFS_BIND_CODE(0x006922c0, nfs::car::EngineRacer::DriveWheelSlippageEntry);
NFS_DIAGNOSTIC_CODE(0x006922c0, nfs::car::EngineRacer::DriveWheelSlippageEntry);
NFS_BIND_CODE(0x006a3340, nfs::car::EngineTraffic::DifferentialAngularVelocityEntry);
NFS_DIAGNOSTIC_CODE(0x006a3340, nfs::car::EngineTraffic::DifferentialAngularVelocityEntry);
NFS_BIND_CODE(0x006a1950, nfs::car::EngineSpline::DifferentialAngularVelocityEntry);
NFS_DIAGNOSTIC_CODE(0x006a1950, nfs::car::EngineSpline::DifferentialAngularVelocityEntry);

#endif
