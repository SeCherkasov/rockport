#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "game/car/powertrain/engineracer.h"
#include "game/car/powertrain/drivetrain_speedometer.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "game/car/original_data/objects.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>
#include <cstdint>

namespace nfs::attrib {
long double Physics_Info_Torque(void*, float);
}

namespace nfs::car {
namespace {
struct __attribute__((may_alias)) RawWord { volatile unsigned bits; };
float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
float Zero() { return Constant(NFS_AT(sharedFloatZero)); }
float One() { return Constant(NFS_AT(sharedUnitAndBaseInterface)); }
float Read(volatile unsigned& cell) {
    return std::bit_cast<float>(static_cast<unsigned>(cell));
}
// These stores target the original incoming scratch words, not private F32
// temporaries. Keep the wide source until the native publication itself.
inline __attribute__((always_inline))
void Publish(volatile unsigned& cell, long double value) {
    asm volatile("fstps %0" : "=m"(cell) : "t"(value) : "st", "memory");
}
inline void Ordered(long double& value) {
    asm volatile("" : "+t"(value) : : "memory");
}
inline void Observed(bool& value) {
    asm volatile("" : "+r"(value) : : "memory");
}
float Narrow(long double value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
long double ClockWide() {
    // The accepted float declaration returns physical ST0. Native adds the
    // freshly reloaded delay before its first F32 publication.
    long double answer;
    asm volatile("" : "=t"(answer)
                 : "0"(sim::SimulationClock::ElapsedSeconds()) : "memory");
    return answer;
}
float ShiftPoint(const volatile float* points, unsigned gear) {
    const unsigned address = static_cast<unsigned>(
        reinterpret_cast<std::uintptr_t>(points)) + gear * 4u;
    return *reinterpret_cast<const volatile float*>(address);
}
const volatile float* ShiftSpread(attrib::Array* held, unsigned index) {
    const unsigned count = attrib::ArrayGetCount(held);
    if (index >= count) {
        return static_cast<const float*>(attrib::DefaultValuePtr(4));
    }
    const unsigned address = static_cast<unsigned>(
        reinterpret_cast<std::uintptr_t>(held)) + index * 4u + 8u;
    return reinterpret_cast<const volatile float*>(address);
}
long double SampleSpeedometer(attrib::CollectionHandle* transmission,
                             attrib::CollectionHandle* engine,
                             attrib::CollectionHandle* tires,
                             unsigned rpm, unsigned gear, unsigned state) {
    return DrivetrainSpeedometer::Read(transmission, engine, tires, rpm, gear, state);
}
}  // namespace

long double EngineRacer::HorsePower() {
    const unsigned rpm = displayRpmBits;
    auto* const table = reinterpret_cast<RacerTorqueTable*>(gearChangeTable);
    long double result = table->torque(this, rpm);
    result *= throttle;
    Ordered(result);
    result *= displayRpm;
    Ordered(result);
    result *= Constant(NFS_AT(rdata_008AAE88));
    Ordered(result);
    return result * Constant(NFS_AT(sharedFloat0p00019040366));
}

void EngineRacer::Sabotage(volatile unsigned& originalDelay) {
    if (!(sabotageDeadline <= Zero())) return;
    if (!(Read(originalDelay) > Constant(NFS_AT(sharedVehicleAndMathEpsilon)))) return;
    auto& port = *reinterpret_cast<RacerWobblePort*>(&wobbleListener);
    if (port.Blocked() != 0) return;
    const long double now = ClockWide();
    sabotageDeadline = static_cast<float>(now + Read(originalDelay));
}

long double EngineRacer::EngineTorque(volatile unsigned& originalRpm) {
    const unsigned rpm = originalRpm;
    const long double torque = attrib::Physics_Info_Torque(
        &engineCollection, std::bit_cast<float>(rpm));
    auto* const owner = reinterpret_cast<RacerTorqueModeSource*>(simulationOwner);
    RacerTorqueModeTable* heldTable = owner->table;
    asm volatile("" : "+r"(heldTable) : : "memory");
    long double scaled = torque * Constant(NFS_AT(rdata_008A938C));
    Ordered(scaled);
    const long double boost = static_cast<long double>(boostFraction) + One();
    Publish(originalRpm, boost * scaled);
    if (heldTable->mode(owner) == 6) return Read(originalRpm);
    return static_cast<long double>(Read(originalRpm)) * nitrousFactor;
}

int EngineRacer::ShiftPotential(EngineGearArguments& incoming) {
    const int gear = std::bit_cast<int>(static_cast<unsigned>(incoming.first));
    if (gear <= 1) return 0;
    const unsigned index = static_cast<unsigned>(gear);
    const float up = Narrow(ShiftPoint(upshiftRpm, index));
    attrib::Array* const heldRatios = gearRatios;
    Publish(incoming.first, ShiftPoint(downshiftRpm, index));
    const unsigned spreadBits = reinterpret_cast<const volatile RawWord*>(
        ShiftSpread(heldRatios, index - 1u))->bits;
    const float spread = std::bit_cast<float>(spreadBits);
    if (gear != 2 && spread > Zero()) {
        // Native holds the previous point across the gear-ratio callback.
        const float previous = ShiftPoint(upshiftRpm, index - 1u);
        const long double ratio = EngineRacer::GearRatioEntry(this, gear);
        long double cap = ratio * (static_cast<long double>(previous) / spread) -
                                Constant(NFS_AT(sharedNumeric200));
        Ordered(cap);
        EngineRpmLimits* const limits = rpmLimits;
        const long double bottom = limits->minimum;
        long double blend = (static_cast<long double>(Read(incoming.first)) - bottom) *
                            Constant(NFS_AT(rdata_008AAE03, 1)) + bottom;
        Ordered(blend);
        blend = (static_cast<long double>(Read(incoming.first)) - blend) *
                throttle + blend;
        // Native first publishes M, compares the still-wide M with A, then
        // publishes the selected rounded M or wide A into the same S+4 word.
        Publish(incoming.first, blend);
        bool useBlend = blend < cap;
        Observed(useBlend);
        Publish(incoming.first, useBlend ?
                static_cast<long double>(Read(incoming.first)) : cap);
    }
    if (Read(incoming.second) >= up && gear < gearbox.Count()) return 2;
    if (Read(incoming.second) <= Read(incoming.first) && gear > 2) return 1;
    return 0;
}

long double EngineRacer::CalculateSpeedometer(EngineGearArguments& incoming) {
    RacerSimulationOwner* const owner = simulationOwner;
    const unsigned state = owner->Mode();
    const unsigned gear = incoming.second;
    const unsigned rpm = incoming.first;
    return SampleSpeedometer(&transmissionCollection, &engineCollection,
                             &inductionCollection, rpm, gear, state);
}

long double EngineRacer::ReadSpeedometer() {
    const float wheelSpeed = wheelAngularVelocity;
    RacerSimulationOwner* const owner = simulationOwner;
    long double speed = static_cast<long double>(wheelSpeed) *
                        Constant(NFS_AT(rdata_008A9394));
    Ordered(speed);
    RacerSimulationOwnerTable* const heldTable = owner->table;
    const unsigned gear = static_cast<unsigned>(selectedGear);
    const float scaled = Narrow(speed);
    const unsigned state = heldTable->mode(owner);
    return SampleSpeedometer(&transmissionCollection, &engineCollection,
                             &inductionCollection, std::bit_cast<unsigned>(scaled),
                             gear, state);
}

long double EngineRacer::ReadThrottle() {
    auto& port = *reinterpret_cast<RacerWobblePort*>(&wobbleListener);
    if (port.Blocked() == 0) {
        RacerControlSource* const input = controlSource;
        if (input != nullptr) {
            auto* const record = reinterpret_cast<RacerThrottleRecord*>(input->Record());
            return record->throttle;
        }
    }
    return Zero();
}

void EngineRacer::ChargeNitrous(volatile unsigned& originalAmount) {
    auto& port = *reinterpret_cast<RacerChargePort*>(&torqueListener);
    if (port.CanCharge() == 0) return;
    long double sum = static_cast<long double>(Read(originalAmount)) + nitrousCharge;
    Publish(originalAmount, sum);
    Ordered(sum);
    if (!(sum < One())) {
        nitrousCharge = One();
        return;
    }
    const float rounded = Read(originalAmount);
    nitrousCharge = Zero() > rounded ? Zero() : rounded;
}

bool EngineRacer::RequestSportShift(int gear) {
    if (gear == selectedGear || gear < 2) return false;
    if (SimulationCoupling().Coupled() != 0) return false;
    const int mode = gearbox.ShiftGrade();
    const int now = selectedGear;
    if ((gear > now && mode == 1) || (gear < now && mode == 2)) return false;
    if (CommitGearEntry(this, gear, 0) == 0) return false;
    sportShiftHoldBits = 0x3fa00000u;
    return true;
}
}  // namespace nfs::car
