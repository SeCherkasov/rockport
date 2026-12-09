#if defined(__i386__)
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/car/powertrain/enginespline.h"
#include "game/car/powertrain/engine_rpm_display.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::math {
float Smaller(float, float);
float Larger(float, float);
float InverseLerp_401ae0(float, float, float);
float Clamp_401d70(float, float, float);
}
namespace nfs::car {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using BoundProvider = float(float, float, float);
using PickProvider = float(float, float);
struct __attribute__((may_alias)) RawF32Word { volatile unsigned bits; };
unsigned ReadBits(volatile float& value) {
    return reinterpret_cast<volatile RawF32Word*>(&value)->bits;
}
void StoreBits(volatile float& value, unsigned bits) {
    reinterpret_cast<volatile RawF32Word*>(&value)->bits = bits;
}
float ReadStep(volatile unsigned& step) {
    return std::bit_cast<float>(static_cast<unsigned>(step));
}
float Narrow(long double value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
// These boundaries retain a native FST32 publication and its still-wide ST0
// value for the immediately following comparison or product.
inline void Published(long double& value) {
    asm volatile("" : "+t"(value) : : "memory");
}
__attribute__((noinline, noipa))
bool BorrowSplineSimulation(EngineSpline* engine, volatile unsigned* step,
                           SplineSimulationTail* tail) {
    return engine->Simulate(*step, *tail);
}
}  // namespace

bool EngineSpline::Simulate(volatile unsigned& originalStep,
                           SplineSimulationTail& tail) {
    if (throttleSink == nullptr || shiftWheels == nullptr) {
        return false;
    }
    const long double output = requestedRpmMode != 0
        ? AdvanceRequestedRpm(originalStep)
        : AdvanceDrivenRpm(originalStep, SelectSimulationGear());
    // Native6A1D7D holds the sink before publishing output. Its tail call
    // receives the original caller's now-replaced S+4, not a copied formal.
    SplineThrottleSink* const sink = throttleSink;
    simulationOutput = output;
    SplineThrottleSinkTable* heldTable = sink->table;
    // Native6A1D89 holds this table before the original S+4 publication.
    asm volatile("" : "+r"(heldTable) : : "memory");
    originalStep = ReadBits(simulationOutput);
    tail.sink = sink;
    tail.table = heldTable;
    return true;
}

long double EngineSpline::AdvanceRequestedRpm(volatile unsigned& originalStep) {
    SplineRpmLimits* const limits = rpmLimits;
    long double range = static_cast<long double>(limits->redline) - limits->idle;
    // Native6A1AF7 subtracts even when the rate gate takes the direct-copy arm.
    Published(range);
    if (!(requestedRpmRate > NFS_OBJ(sharedVehicleAndMathEpsilon))) {
        // Raw F32 copy preserves the selected word without an x87 round trip.
        const unsigned bits = ReadBits(requestedRpm);
        StoreBits(currentRpm, bits);
    } else {
        const bool rising = currentRpm < requestedRpm;
        const long double step = range * requestedRpmRate * ReadStep(originalStep);
        if (rising) {
            const float next = Narrow(step + currentRpm);
            currentRpm = Named<PickProvider>(&math::Smaller)(requestedRpm, next);
        } else {
            const float next = Narrow(static_cast<long double>(currentRpm) - step);
            currentRpm = Named<PickProvider>(&math::Larger)(requestedRpm, next);
        }
    }
    const unsigned heldRpm = ReadBits(currentRpm);
    long double angular = static_cast<long double>(currentRpm) * NFS_OBJ(rdata_008A9398);
    Published(angular);
    selectedGear = 1;
    angularRpm = angular;
    // The initial limits receiver is held across the Min/Max callback above.
    const float high = limits->redline;
    const float low = limits->idle;
    return Named<BoundProvider>(&math::InverseLerp_401ae0)(
        std::bit_cast<float>(heldRpm), low, high);
}

float EngineSpline::SelectSimulationGear() {
    long double angular = DifferentialAngularVelocityEntry(this);
    volatile float rounded = static_cast<float>(angular);
    Published(angular);
    bool shifted = false;
    if (angular < NFS_OBJ(sharedNegativePi) && simulationGearbox.Current() != 0) {
        simulationGearbox.Shift(0);
        shifted = true;
    } else if (rounded > NFS_OBJ(rdata_008AABD4) && simulationGearbox.Current() <= 1) {
        simulationGearbox.Shift(2);
        shifted = true;
    }
    if (!shifted) {
        AutoShift();
    }
    return rounded;
}

void EngineSpline::AdvanceSimulationTimer(volatile unsigned& originalStep) {
    if (!(shiftHold > NFS_OBJ(sharedFloatZero))) {
        shiftHold = 0.0f;
        return;
    }
    long double left = static_cast<long double>(shiftHold) - ReadStep(originalStep);
    shiftHold = left;
    Published(left);
    if (left < NFS_OBJ(sharedFloatZero)) {
        shiftHold = 0.0f;
    }
}

long double EngineSpline::AdvanceDrivenRpm(volatile unsigned& originalStep,
                                         float angular) {
    AdvanceSimulationTimer(originalStep);
    SplineRpmLimits* const limits = rpmLimits;
    volatile float top = static_cast<long double>(limits->redline) * NFS_OBJ(rdata_008A9398);
    volatile float bottom = static_cast<long double>(limits->idle) * NFS_OBJ(rdata_008A9398);
    volatile float inertia = EngineTuning::Inertia(&engineCollection, selectedGear != 1);
    const int heldGear = selectedGear;
    const float heldDriveScale = differentialState->driveScale;
    const long double ratio = EngineSpline::GearRatioEntry(this, heldGear) * heldDriveScale;
    long double range = static_cast<long double>(top) - bottom;
    volatile float roundedRange = range;
    Published(range);
    const long double share = range / top;
    const long double spin = angular < NFS_OBJ(sharedFloatZero)
        ? -static_cast<long double>(angular) : static_cast<long double>(angular);
    long double rpm = ratio * spin * share + bottom;
    volatile float roundedRpm = rpm;
    Published(rpm);
    const bool increasing = rpm < angularRpm;
    acceleratingRpm = increasing ? 1 : 0;
    long double clamped = Named<BoundProvider>(&math::Clamp_401d70)(roundedRpm, bottom, top);
    angularRpm = clamped;
    Published(clamped);
    const float target = Narrow(clamped * NFS_OBJ(rdata_008A9394));
    const unsigned heldCurrent = ReadBits(currentRpm);
    const unsigned heldStep = originalStep;
    const int gear = simulationGearbox.Current();
    const int engaged = simulationTable->engaged(this);
    currentRpm = EngineRpmDisplay::SmoothEntry(
        engaged, gear, heldStep, heldCurrent, std::bit_cast<unsigned>(target),
        ReadBits(inertia));

    long double fraction = (static_cast<long double>(angularRpm) - bottom) / roundedRange;
    originalStep = std::bit_cast<unsigned>(Narrow(fraction));
    Published(fraction);
    if (!(fraction < NFS_OBJ(sharedUnitAndBaseInterface, .unity))) {
        return NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    }
    const float value = ReadStep(originalStep);
    return NFS_OBJ(sharedFloatZero) > value
        ? static_cast<long double>(NFS_OBJ(sharedFloatZero)) : value;
}

__attribute__((naked, noipa))
void NFS_THISCALL EngineSpline::SimulateEntry(void*, unsigned) {
    asm volatile(
        "subl $8, %%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "leal 12(%%esp), %%eax\n\t"
        "movl %%esp, %%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "testb %%al, %%al\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%eax\n\t.cfi_adjust_cfa_offset -4\n\t"
        "jz 1f\n\t"
        "jmp *24(%%eax)\n\t"
        "1: ret $4" : : "i"(&BorrowSplineSimulation) : "memory");
}
namespace {
struct __attribute__((may_alias)) SplineTireRecordPrefix {
    unsigned char unknown_00[8];
    float unknown_08;
};
static_assert(offsetof(SplineTireRecordPrefix, unknown_08) == 8);

const EngineSpline& SplineTorqueOwner(const sim::RegisteredInterface* face) {
    return *reinterpret_cast<const EngineSpline*>(
        reinterpret_cast<const unsigned char*>(face) - offsetof(EngineSpline, torqueListener));
}
}  // namespace

// Native torque slot 10 loads the shared unit float directly into ST(0).
__attribute__((naked, noipa)) float NFS_THISCALL SplineTorqueSlot10(
    const sim::RegisteredInterface*) {
    asm volatile("flds %0\n\tret"
                 :: "m"(*reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface))));
}

float NFS_THISCALL ReadSplineTireValue08(const sim::RegisteredInterface* face) {
    static_assert(offsetof(EngineSpline, tireCollection) + offsetof(attrib::CollectionHandle, base) -
                  offsetof(EngineSpline, torqueListener) == 0xdc);
    const auto& engine = SplineTorqueOwner(face);
    return reinterpret_cast<const SplineTireRecordPrefix*>(engine.tireCollection.base)->unknown_08;
}

template <volatile float SplineRpmLimits::* Value>
float NFS_THISCALL ReadSplineEngineRpm(const sim::RegisteredInterface* face) {
    static_assert(offsetof(EngineSpline, rpmLimits) - offsetof(EngineSpline, torqueListener) == 0x8c);
    return SplineTorqueOwner(face).rpmLimits->*Value;
}

// The torque receiver is the registered interface at owner +0x54.
template <std::size_t FieldOffset>
__attribute__((naked, noipa))
float NFS_THISCALL ReadSplineTorqueFloat(const sim::RegisteredInterface*) {
    constexpr auto offset = FieldOffset - offsetof(EngineSpline, torqueListener);
    asm volatile("flds %c0(%%ecx)\n\tret" : : "i"(offset));
}

__attribute__((naked, noipa))
unsigned char NFS_THISCALL ReadSplineTorqueByte14C(const sim::RegisteredInterface*) {
    constexpr auto offset = offsetof(EngineSpline, unk_14c) - offsetof(EngineSpline, torqueListener);
    asm volatile("movb %c0(%%ecx),%%al\n\tret" : : "i"(offset) : "eax");
}

__attribute__((naked, noipa))
unsigned char NFS_THISCALL ReadSplineAcceleratingRpm(const EngineSpline*) {
    constexpr auto offset = offsetof(EngineSpline, acceleratingRpm);
    asm volatile("movb %c0(%%ecx),%%al\n\tret" : : "i"(offset) : "eax");
}

// The listener at +0x60 accepts one stack word and publishes its low byte.
__attribute__((naked, noipa))
void NFS_THISCALL SetSplineListenerByte14C(sim::RegisteredInterface*, unsigned char) {
    constexpr auto offset = offsetof(EngineSpline, unk_14c) - offsetof(EngineSpline, unk_60Listener);
    static_assert(offset == 0xec);
    asm volatile("movb 4(%%esp),%%al\n\tmovb %%al,%c0(%%ecx)\n\tret $4"
        : : "i"(offset) : "eax", "memory");
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a1ac0, nfs::car::EngineSpline::SimulateEntry);
NFS_DIAGNOSTIC_CODE(0x006a1ac0, nfs::car::EngineSpline::SimulateEntry);

NFS_BIND_CODE(0x006a11b0, nfs::car::ReadSplineTireValue08);
NFS_DIAGNOSTIC_CODE(0x006a11b0, nfs::car::ReadSplineTireValue08);
NFS_BIND_CODE(0x006a1340, nfs::car::ReadSplineEngineRpm<&nfs::car::SplineRpmLimits::limitAt54>);
NFS_DIAGNOSTIC_CODE(0x006a1340, nfs::car::ReadSplineEngineRpm<&nfs::car::SplineRpmLimits::limitAt54>);
NFS_BIND_CODE(0x006a1350, nfs::car::ReadSplineEngineRpm<&nfs::car::SplineRpmLimits::redline>);
NFS_DIAGNOSTIC_CODE(0x006a1350, nfs::car::ReadSplineEngineRpm<&nfs::car::SplineRpmLimits::redline>);
NFS_BIND_CODE(0x006a1360, nfs::car::ReadSplineEngineRpm<&nfs::car::SplineRpmLimits::idle>);
NFS_DIAGNOSTIC_CODE(0x006a1360, nfs::car::ReadSplineEngineRpm<&nfs::car::SplineRpmLimits::idle>);

NFS_BIND_CODE(0x006a1210, nfs::car::SplineTorqueSlot10);
NFS_DIAGNOSTIC_CODE(0x006a1210, nfs::car::SplineTorqueSlot10);

NFS_BIND_CODE(0x006a1110, nfs::car::ReadSplineTorqueFloat<offsetof(nfs::car::EngineSpline, maxInductedPower)>);
NFS_DIAGNOSTIC_CODE(0x006a1110, nfs::car::ReadSplineTorqueFloat<offsetof(nfs::car::EngineSpline, maxInductedPower)>);

NFS_BIND_CODE(0x006a1150, nfs::car::ReadSplineTorqueFloat<offsetof(nfs::car::EngineSpline, currentRpm)>);
NFS_DIAGNOSTIC_CODE(0x006a1150, nfs::car::ReadSplineTorqueFloat<offsetof(nfs::car::EngineSpline, currentRpm)>);

NFS_BIND_CODE(0x006a1160, nfs::car::ReadSplineTorqueFloat<offsetof(nfs::car::EngineSpline, boostCeilingRpm)>);
NFS_DIAGNOSTIC_CODE(0x006a1160, nfs::car::ReadSplineTorqueFloat<offsetof(nfs::car::EngineSpline, boostCeilingRpm)>);

NFS_BIND_CODE(0x006a1170, nfs::car::ReadSplineTorqueFloat<offsetof(nfs::car::EngineSpline, unk_150)>);
NFS_DIAGNOSTIC_CODE(0x006a1170, nfs::car::ReadSplineTorqueFloat<offsetof(nfs::car::EngineSpline, unk_150)>);

NFS_BIND_CODE(0x006a1180, nfs::car::ReadSplineTorqueByte14C);
NFS_DIAGNOSTIC_CODE(0x006a1180, nfs::car::ReadSplineTorqueByte14C);

NFS_BIND_CODE(0x006a1220, nfs::car::ReadSplineAcceleratingRpm);
NFS_DIAGNOSTIC_CODE(0x006a1220, nfs::car::ReadSplineAcceleratingRpm);

NFS_BIND_CODE(0x006a12c0, nfs::car::SetSplineListenerByte14C);
NFS_DIAGNOSTIC_CODE(0x006a12c0, nfs::car::SetSplineListenerByte14C);

#endif
