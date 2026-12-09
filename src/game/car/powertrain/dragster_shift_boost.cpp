#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/car/powertrain/enginedragster.h"
#include "game/car/powertrain/engineracer.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>
#include <cstdint>

namespace nfs::math {
float InverseLerp_401ae0(float, float, float);
}

namespace nfs::car {
namespace {
struct __attribute__((may_alias)) FloatWord { volatile unsigned bits; };
float Read(volatile unsigned& cell) {
    return std::bit_cast<float>(static_cast<unsigned>(cell));
}
void Publish(volatile unsigned& cell, long double value) {
    volatile float rounded = static_cast<float>(value);
    cell = reinterpret_cast<volatile FloatWord*>(&rounded)->bits;
}
void Clear(volatile float& value) {
    reinterpret_cast<volatile FloatWord*>(&value)->bits = 0u;
}
float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
float Zero() { return Constant(NFS_AT(sharedFloatZero)); }
float One() { return Constant(NFS_AT(sharedUnitAndBaseInterface)); }
inline void Published(long double& value) {
    asm volatile("" : "+t"(value) : : "memory");
}
// The established float declaration returns in physical ST0. Capture that
// answer before C++ can insert an F32 conversion ahead of the native product.
long double RampWide(float value, float low, float high) {
    long double answer;
    asm volatile("" : "=t"(answer)
                 : "0"(Named<float(float, float, float)>(
                       &math::InverseLerp_401ae0)(value, low, high))
                 : "memory");
    return answer;
}
__attribute__((noinline, noipa))
long double BorrowOptimalRange(EngineDragster* engine, volatile unsigned* index) {
    return engine->OptimalShiftRange(*index);
}
__attribute__((noinline, noipa))
long double BorrowBoostedTorque(EngineDragster* engine, volatile unsigned* rpm) {
    return engine->BoostedTorque(*rpm);
}
__attribute__((noinline, noipa))
long double BorrowShiftBonus(EngineDragster* engine, DragsterBonusArguments* args) {
    return engine->ShiftBonus(*args);
}
}  // namespace

long double EngineDragster::OptimalShiftRange(volatile unsigned& originalIndex) {
    DragsterShiftRangeRecord* const held = shiftRanges;
    const unsigned count = ::nfs::attrib::ArrayGetCount(
        reinterpret_cast<const ::nfs::attrib::Array*>(held));
    const unsigned index = originalIndex;
    volatile const float* sample;
    if (index < count) {
        sample = held->Sample(index);
    } else {
        sample = static_cast<const float*>(
            Named<void*(unsigned)>(&attrib::DefaultValuePtr)(4));
    }
    long double width = shiftRanges->width;
    Published(width);
    return width * *sample;
}

long double EngineDragster::BoostedTorque(volatile unsigned& originalRpm) {
    const unsigned rpm = originalRpm;
    const long double base = EngineRacer::EngineTorqueEntry(this, rpm);
    Publish(originalRpm, base);
    const long double factor = torqueFactor.Read();
    long double product = factor * static_cast<long double>(Read(originalRpm));
    Publish(originalRpm, product);
    Published(product);
    if (!(torquePenalty > Zero())) {
        return product;
    }
    if (!(product > Zero())) {
        return product;
    }
    if (gearbox.Current() <= 2) {
        return Read(originalRpm);
    }
    // Keep the image's binary32 operand under directed rounding as well.
    // GCC can materialize a decimal literal through an x87-wide constant.
    const long double ramp = RampWide(torquePenalty, 0.0f,
                                     std::bit_cast<float>(0x3f19999au));
    return (One() - ramp * Constant(NFS_AT(sharedFloatThreeQuarters))) * Read(originalRpm);
}

long double EngineDragster::ShiftBonus(DragsterBonusArguments& args) {
    EngineShiftDriver* const driver = shiftDriver;
    if (driver->CanGrade() == 0) {
        return Zero();
    }
    // Native captures both gear words only after the driver's callback.
    const int from = std::bit_cast<int>(static_cast<unsigned>(args.from));
    const int to = std::bit_cast<int>(static_cast<unsigned>(args.to));
    if (from >= to || from == 0 || to <= 1 || from <= 1) {
        return Zero();
    }
    if (to > gearbox.Count()) {
        return Zero();
    }
    Publish(args.from, rpmTrack.Minimum());
    const float speedAtRedline = Read(args.speed);
    const float redline = Read(args.from);
    if (speedAtRedline >= redline) {
        return Constant(NFS_AT(sharedVehicleAndMathNegativeOne));
    }
    // The ratio is published in the actual target-gear word before the
    // nested range callback; that callback gets its separate outgoing index.
    const unsigned address = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(this));
    auto* const ratio = reinterpret_cast<const volatile FloatWord*>(
        address + 0x9cu + static_cast<unsigned>(from) * 4u);
    args.to = ratio->bits;
    volatile unsigned targetIndex = static_cast<unsigned>(to);
    const long double optimal = OptimalShiftRange(targetIndex);
    Publish(args.to, static_cast<long double>(Read(args.to)) - optimal);
    const float speedAtLow = Read(args.speed);
    const float lowBound = Read(args.to);
    if (!(speedAtLow >= lowBound)) {
        return Zero();
    }
    // The original reads high, low, then value while preparing this call.
    const unsigned high = args.from;
    const unsigned low = args.to;
    const unsigned value = args.speed;
    const long double ramp = RampWide(std::bit_cast<float>(value),
                                     std::bit_cast<float>(low),
                                     std::bit_cast<float>(high));
    return ramp * Constant(NFS_AT(sharedFloatNegativeHalf)) + One();
}

void EngineDragster::ResetShiftBoost() {
    reinterpret_cast<EngineRacer*>(this)->ResetRuntimeState();
    shiftStrength.bits = 0u;
    Clear(bonusDuration);
    Clear(bonusStrength);
    Clear(normalizedRpm);
}

bool EngineDragster::BlowShiftBoost() {
    if (!reinterpret_cast<EngineRacer*>(this)->BlowEngine()) {
        return false;
    }
    blownTorqueBits = 0x3f800000u;
    return true;
}

long double EngineDragster::CurrentShiftBoost() {
    auto* const heldTable = boostStatusTable;
    if (heldTable->blocked(this) != 0) {
        return One();
    }
    if (!(shiftBoost.amount > Zero())) {
        return One();
    }
    const long double scale = shiftBoost.scale;
    return scale * shiftBoost.amount * Constant(NFS_AT(sharedFloatOneThird)) + One();
}

// These three entries must lend their physical words to callbacks and use
// those words for the native rounded scratch publications. Ordinary C++
// methods contain the calculations; only the incoming-frame transport is asm.
#define DRAGSTER_BORROW_ENTRY(Name, Helper, Bytes) \
__attribute__((naked, noipa)) \
long double NFS_THISCALL EngineDragster::Name(void*, unsigned) { \
    asm volatile( \
        "leal 4(%%esp), %%eax\n\t" \
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "call %c0\n\t" \
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
        "ret $" #Bytes : : "i"(&Helper) : "memory"); \
}
DRAGSTER_BORROW_ENTRY(OptimalShiftRangeEntry, BorrowOptimalRange, 4)
DRAGSTER_BORROW_ENTRY(BoostedTorqueEntry, BorrowBoostedTorque, 4)
#undef DRAGSTER_BORROW_ENTRY

__attribute__((naked, noipa))
long double NFS_THISCALL EngineDragster::ShiftBonusEntry(void*, unsigned, unsigned, unsigned) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $12" : : "i"(&BorrowShiftBonus) : "memory");
}
unsigned NFS_THISCALL EngineDragster::ResetShiftBoostEntry(void* self) {
    static_cast<EngineDragster*>(self)->ResetShiftBoost();
    return 0u;
}
bool NFS_THISCALL EngineDragster::BlowShiftBoostEntry(void* adjusted) {
    auto* const self = reinterpret_cast<EngineDragster*>(
        static_cast<unsigned char*>(adjusted) - 0x78);
    return self->BlowShiftBoost();
}
long double NFS_THISCALL EngineDragster::CurrentShiftBoostEntry(void* adjusted) {
    const unsigned address = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(adjusted));
    return reinterpret_cast<EngineDragster*>(address - 0x168u)->CurrentShiftBoost();
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00692f10, nfs::car::EngineDragster::OptimalShiftRangeEntry);
NFS_DIAGNOSTIC_CODE(0x00692f10, nfs::car::EngineDragster::OptimalShiftRangeEntry);
NFS_BIND_CODE(0x00692f80, nfs::car::EngineDragster::BoostedTorqueEntry);
NFS_DIAGNOSTIC_CODE(0x00692f80, nfs::car::EngineDragster::BoostedTorqueEntry);
NFS_BIND_CODE(0x00693010, nfs::car::EngineDragster::ShiftBonusEntry);
NFS_DIAGNOSTIC_CODE(0x00693010, nfs::car::EngineDragster::ShiftBonusEntry);
NFS_BIND_CODE(0x006a0b60, nfs::car::EngineDragster::ResetShiftBoostEntry);
NFS_DIAGNOSTIC_CODE(0x006a0b60, nfs::car::EngineDragster::ResetShiftBoostEntry);
NFS_BIND_CODE(0x006a0b90, nfs::car::EngineDragster::BlowShiftBoostEntry);
NFS_DIAGNOSTIC_CODE(0x006a0b90, nfs::car::EngineDragster::BlowShiftBoostEntry);
NFS_BIND_CODE(0x006b3c80, nfs::car::EngineDragster::CurrentShiftBoostEntry);
NFS_DIAGNOSTIC_CODE(0x006b3c80, nfs::car::EngineDragster::CurrentShiftBoostEntry);
