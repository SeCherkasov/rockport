#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/car/powertrain/engineracer.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

#include <bit>
#include <cstddef>

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) WheelSpeedTable {
    Word unk_00[2];
    Word extent;
    Word unk_0c[6];
    Word grounded;
    Word unk_28[10];
    Word angularVelocity;
    Word setAngularVelocity;
};
static_assert(offsetof(WheelSpeedTable, extent) == 8);
static_assert(offsetof(WheelSpeedTable, grounded) == 0x24);
static_assert(offsetof(WheelSpeedTable, angularVelocity) == 0x50);
static_assert(offsetof(WheelSpeedTable, setAngularVelocity) == 0x54);
volatile Word& Cell(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
float Read(const volatile unsigned& cell) {
    return std::bit_cast<float>(static_cast<unsigned>(cell));
}
const volatile float& FloatHome(const volatile unsigned& cell) {
    return *reinterpret_cast<const volatile float*>(&cell);
}
inline void Ordered(long double& value) {
    asm volatile("" : "+t"(value) : : "memory");
}
inline __attribute__((always_inline))
void Publish(volatile unsigned& cell, long double value) {
    asm volatile("fstps %0" : "=m"(cell) : "t"(value) : "st", "memory");
}

// The callback packet/cleanup is proven, while the physical EAX is borrowed.
// A raw CALL captures it without inventing an unsigned callback declaration.
__attribute__((noipa, force_align_arg_pointer))
unsigned Call0(unsigned target, unsigned receiver, unsigned reply) {
    asm volatile("call *%[target]" : "+a"(reply), "+c"(receiver)
        : [target] "r"(target)
        : "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
__attribute__((noipa, force_align_arg_pointer))
unsigned CallIndex(unsigned target, unsigned receiver, unsigned index,
                   unsigned reply) {
    asm volatile("push %[index]\n\tcall *%[target]"
        : "+a"(reply), "+c"(receiver)
        : [target] "r"(target), [index] "r"(index)
        : "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
__attribute__((noipa, force_align_arg_pointer))
long double ReadOwnerSpeed(unsigned target, unsigned receiver, unsigned& reply) {
    long double speed;
    unsigned eax = reply;
    asm volatile("call *%[target]" : "=t"(speed), "+a"(eax), "+c"(receiver)
        : [target] "r"(target)
        : "edx", "cc", "memory", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    reply = eax;
    return speed;
}
__attribute__((noipa, force_align_arg_pointer))
long double ReadWheelSpeed(unsigned target, unsigned receiver, unsigned index,
                           unsigned& reply) {
    long double speed;
    unsigned eax = reply;
    asm volatile("push %[index]\n\tcall *%[target]"
        : "=t"(speed), "+a"(eax), "+c"(receiver)
        : [target] "r"(target), [index] "r"(index)
        : "edx", "cc", "memory", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    reply = eax;
    return speed;
}
__attribute__((noipa, force_align_arg_pointer))
unsigned WriteWheelSpeed(unsigned target, unsigned receiver, unsigned index,
                         unsigned speedBits, unsigned reply) {
    asm volatile("push %[speed]\n\tpush %[index]\n\tcall *%[target]"
        : "+a"(reply), "+c"(receiver)
        : [target] "r"(target), [index] "r"(index), [speed] "r"(speedBits)
        : "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}

// Keep the physical FNSTSW AX merge, including the callback's high word.
// A noipa call also spills the caller's live x87 values before this comparison.
__attribute__((noipa, force_align_arg_pointer))
unsigned Compare(const long double& value, const volatile float& bound,
                 unsigned reply) {
    asm volatile("fldt %[value]\n\tfcomps %[bound]\n\tfnstsw %%ax"
        : "+a"(reply) : [value] "m"(value), [bound] "m"(bound)
        : "memory", "st");
    return reply;
}
bool Less(unsigned status) { return (status & 0x0500u) == 0x0100u; }
bool Greater(unsigned status) { return (status & 0x4100u) == 0; }
const volatile float& Zero() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
}
const volatile float& One() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
}
const volatile float& LockSpeed() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(rdata_00891184));
}
unsigned Wheels(EngineRacer& engine) {
    return reinterpret_cast<unsigned>(engine.wheelSet);
}
unsigned Table(unsigned object) { return Cell(object); }

void DistributeAxle(EngineRacer& engine, unsigned first, bool locked,
                    volatile unsigned& base, unsigned& reply) {
    unsigned wheels = Wheels(engine);
    unsigned table = Table(wheels);
    reply = CallIndex(Cell(table + offsetof(WheelSpeedTable, grounded)),
                      wheels, first, reply);
    if ((reply & 0xffu) == 0) {
        wheels = Wheels(engine);
        table = Table(wheels);
        reply = CallIndex(Cell(table + offsetof(WheelSpeedTable, grounded)),
                          wheels, first + 1u, table);
        if ((reply & 0xffu) == 0) locked = true;
    }
    wheels = Wheels(engine);
    table = Table(wheels);
    volatile unsigned firstSpeed;
    Publish(firstSpeed, ReadWheelSpeed(
        Cell(table + offsetof(WheelSpeedTable, angularVelocity)), wheels, first, reply));
    wheels = Wheels(engine);
    table = Table(wheels);
    reply = table;
    volatile unsigned secondSpeed;
    Publish(secondSpeed, ReadWheelSpeed(
        Cell(table + offsetof(WheelSpeedTable, angularVelocity)), wheels, first + 1u, reply));
    long double firstWide;
    if (locked) {
        firstWide = static_cast<long double>(Read(secondSpeed)) + Read(firstSpeed);
        Ordered(firstWide);
        firstWide *= Constant(NFS_AT(sharedGeneralHalf));
        Publish(secondSpeed, firstWide);
    } else {
        firstWide = Read(firstSpeed);
    }
    wheels = Wheels(engine);
    table = Table(wheels);
    volatile unsigned outgoing;
    Publish(outgoing, firstWide + Read(base));
    reply = WriteWheelSpeed(Cell(table + offsetof(WheelSpeedTable, setAngularVelocity)),
                            wheels, first, outgoing, reply);
    wheels = Wheels(engine);
    table = Table(wheels);
    Publish(outgoing, static_cast<long double>(Read(secondSpeed)) + Read(base));
    reply = WriteWheelSpeed(Cell(table + offsetof(WheelSpeedTable, setAngularVelocity)),
                            wheels, first + 1u, outgoing, table);
}
}  // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned EngineRacer::DistributeDriveSpeed(volatile unsigned& originalTarget) {
    long double differential = DifferentialAngularVelocityEntry(this, 0);
    Ordered(differential);
    const unsigned owner = reinterpret_cast<unsigned>(simulationOwner);
    const unsigned ownerTable = Table(owner);
    Publish(originalTarget, static_cast<long double>(Read(originalTarget)) - differential);
    unsigned reply = ownerTable;
    long double spin = ReadOwnerSpeed(Cell(ownerTable + 0x98u), owner, reply);
    spin *= Constant(NFS_AT(sharedMilesPerHourPerMetrePerSecond));
    Ordered(spin);
    volatile unsigned roundedSpin;
    Publish(roundedSpin, spin);
    reply = Compare(spin, LockSpeed(), reply);
    const bool rearLocked = Less(reply);
    reply = Compare(transmissionRecord->frontLoad, One(), reply);
    if (Less(reply)) DistributeAxle(*this, 2u, rearLocked, originalTarget, reply);
    reply = Compare(Read(roundedSpin), LockSpeed(), reply);
    const bool frontLocked = Less(reply);
    reply = Compare(transmissionRecord->frontLoad, Zero(), reply);
    if (Greater(reply)) DistributeAxle(*this, 0u, frontLocked, originalTarget, reply);
    return reply;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned EngineRacer::LimitFreeWheelSpeeds(volatile unsigned& originalLimit) {
    unsigned wheels = Wheels(*this);
    unsigned table = Table(wheels);
    unsigned reply = Call0(Cell(table + offsetof(WheelSpeedTable, extent)), wheels, table);
    const unsigned count = reply;
    for (unsigned index = 0; index < count; ++index) {
        wheels = Wheels(*this);
        table = Table(wheels);
        reply = CallIndex(Cell(table + offsetof(WheelSpeedTable, grounded)),
                          wheels, index, reply);
        if ((reply & 0xffu) != 0) continue;
        if (index < 2u) {
            auto* const transmission = transmissionRecord;
            reply = reinterpret_cast<unsigned>(transmission);
            reply = Compare(transmission->frontLoad, Zero(), reply);
            if (!Greater(reply)) continue;
        } else {
            reply = Compare(transmissionRecord->frontLoad, One(), reply);
            if (!Less(reply)) continue;
        }
        wheels = Wheels(*this);
        table = Table(wheels);
        long double wide = ReadWheelSpeed(
            Cell(table + offsetof(WheelSpeedTable, angularVelocity)), wheels, index, reply);
        volatile unsigned value;
        Publish(value, wide);
        wide *= Read(originalLimit);
        Ordered(wide);
        reply = Compare(wide, Zero(), reply);
        if (Less(reply)) {
            value = 0u;
        } else {
            reply = Compare(Read(value), Zero(), reply);
            if (Greater(reply)) {
                reply = Compare(Read(value), FloatHome(originalLimit), reply);
                Publish(value, Less(reply) ? Read(value) : Read(originalLimit));
            } else {
                reply = Compare(Read(value), Zero(), reply);
                if (Less(reply)) {
                    reply = Compare(Read(value), FloatHome(originalLimit), reply);
                    Publish(value, Greater(reply) ? Read(value) : Read(originalLimit));
                }
            }
        }
        wheels = Wheels(*this);
        table = Table(wheels);
        reply = WriteWheelSpeed(Cell(table + offsetof(WheelSpeedTable, setAngularVelocity)),
                                wheels, index, value, table);
    }
    return reply;
}

namespace {
__attribute__((noipa, force_align_arg_pointer))
unsigned BorrowDriveSpeed(EngineRacer* engine, volatile unsigned* original) {
    return engine->DistributeDriveSpeed(*original);
}
__attribute__((noipa, force_align_arg_pointer))
unsigned BorrowFreeWheelLimit(EngineRacer* engine, volatile unsigned* original) {
    return engine->LimitFreeWheelSpeeds(*original);
}
}  // namespace

#define RACER_WHEEL_ENTRY(Method, Body) \
__attribute__((naked, noipa)) \
unsigned NFS_THISCALL EngineRacer::Method(void*, float) { \
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4" \
        :: [body] "i"(&Body) : "memory"); \
}
RACER_WHEEL_ENTRY(DistributeDriveSpeedEntry, BorrowDriveSpeed)
RACER_WHEEL_ENTRY(LimitFreeWheelSpeedsEntry, BorrowFreeWheelLimit)
#undef RACER_WHEEL_ENTRY
}  // namespace nfs::car

NFS_BIND_CODE(0x00692380, nfs::car::EngineRacer::DistributeDriveSpeedEntry);
NFS_DIAGNOSTIC_CODE(0x00692380, nfs::car::EngineRacer::DistributeDriveSpeedEntry);
NFS_BIND_CODE(0x00692690, nfs::car::EngineRacer::LimitFreeWheelSpeedsEntry);
NFS_DIAGNOSTIC_CODE(0x00692690, nfs::car::EngineRacer::LimitFreeWheelSpeedsEntry);
