#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/car/powertrain/enginetraffic.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/car/original_data/objects.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>
#include <cstdint>

namespace nfs::car {
namespace {
float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
float Zero() { return Constant(NFS_AT(sharedFloatZero)); }
float Half() { return Constant(NFS_AT(sharedGeneralHalf)); }
float RadiansPerRpm() { return Constant(NFS_AT(rdata_008A9398)); }
float RpmPerRadian() { return Constant(NFS_AT(rdata_008A9394)); }
float Read(volatile unsigned& word) {
    return std::bit_cast<float>(static_cast<unsigned>(word));
}
inline void Ordered(long double& value) {
    asm volatile("" : "+t"(value) : : "memory");
}
float Narrow(long double value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
long double MeasureWheel(attrib::CollectionHandle& axle, unsigned side) {
    // The accepted 66BEE0 boundary returns physical ST0. Its left sample is
    // rounded after scaling; the right sample stays wide through the sum.
    using Provider = long double(void*, unsigned);
    return CodeAt<Provider>(0x0066bee0u)(&axle, side);
}
float RatioAt(TrafficTransmissionRecord* held, unsigned index) {
    const unsigned count = attrib::ArrayGetCount(&held->gearRatios);
    const volatile float* value;
    if (index < count) {
        const unsigned address = static_cast<unsigned>(
            reinterpret_cast<std::uintptr_t>(held)) + index * 4u + 8u;
        value = reinterpret_cast<const volatile float*>(address);
    } else {
        value = static_cast<const float*>(attrib::DefaultValuePtr(4));
    }
    return *value;
}

// Borrowed per-call state. Only originalDemand aliases the incoming S+4;
// rounded speed/range words correspond to native private F32 temporaries.
struct TrafficGearDemand {
    EngineTraffic& engine;
    volatile unsigned& originalDemand;
    float speed;
    float demandPerSpeed;
    float topSpin;
    float idleSpin;
    unsigned ratioScaleBits;
    TrafficEngineRecord* heldEngine;
    TrafficTransmissionRecord* initialRatios;

    bool MeasureAxle() {
        const float left = Narrow(MeasureWheel(engine.inductionCollection, 0) * Half());
        long double measured = MeasureWheel(engine.inductionCollection, 1) * Half();
        Ordered(measured);
        measured += left;
        Ordered(measured);
        measured *= Half();
        speed = Narrow(measured);
        Ordered(measured);
        // Native exits for ordered <= 0; an unordered wide sample continues.
        return !(measured <= Zero());
    }

    void GatherRange() {
        const float demand = Read(originalDemand);
        heldEngine = engine.simulationRecord;
        long double perSpeed = static_cast<long double>(demand) / speed;
        Ordered(perSpeed);
        initialRatios = engine.transmissionRecord;
        ratioScaleBits = initialRatios->finalDriveBits;
        demandPerSpeed = Narrow(perSpeed);
        topSpin = Narrow(static_cast<long double>(heldEngine->redlineRpm) * RadiansPerRpm());
        idleSpin = Narrow(static_cast<long double>(heldEngine->idleRpm) * RadiansPerRpm());
    }

    bool PublishZeroDemand() {
        if (!(Read(originalDemand) == Zero())) return false;
        engine.shiftHold = 0.0f;
        engine.selectedGear = 2;
        const long double spin = static_cast<long double>(heldEngine->idleRpm) * RadiansPerRpm();
        engine.angularVelocity = static_cast<float>(spin);
        engine.targetAngularVelocity = static_cast<float>(spin);
        return true;
    }

    void SelectGear() {
        if (Read(originalDemand) < Zero()) {
            engine.selectedGear = 0;
            engine.shiftHold = 0.0f;
            return;
        }
        unsigned gear = 2;
        engine.selectedGear = 2;
        if (attrib::ArrayGetCount(&initialRatios->gearRatios) <= gear) return;
        do {
            TrafficTransmissionRecord* const current = engine.transmissionRecord;
            const float ratio = RatioAt(current, gear);
            long double product = static_cast<long double>(std::bit_cast<float>(ratioScaleBits)) * ratio;
            Ordered(product);
            if (product > Zero()) {
                long double reachable = static_cast<long double>(topSpin) / product;
                Ordered(reachable);
                reachable *= speed;
                if (reachable < Read(originalDemand)) {
                    engine.selectedGear = std::bit_cast<int>(gear);
                }
            }
            ++gear;
        } while (gear < attrib::ArrayGetCount(
                     &engine.transmissionRecord->gearRatios));
    }

    void PublishSpin() {
        TrafficTransmissionRecord* const current = engine.transmissionRecord;
        const unsigned chosen = std::bit_cast<unsigned>(static_cast<int>(engine.selectedGear));
        const float ratio = RatioAt(current, chosen);
        long double spin = static_cast<long double>(std::bit_cast<float>(ratioScaleBits)) * ratio;
        Ordered(spin);
        spin *= demandPerSpeed;
        Ordered(spin);
        long double range = static_cast<long double>(topSpin) - idleSpin;
        Ordered(range);
        range /= topSpin;
        Ordered(range);
        spin *= range;
        Ordered(spin);
        spin += idleSpin;
        // Native publishes both cells from the same wide ST0 value.
        asm volatile("fsts %0\n\tfstps %1"
                     : "=m"(engine.angularVelocity), "=m"(engine.targetAngularVelocity)
                     : "t"(spin)
                     : "st", "memory");
        // Native reloads C0 after both publications before converting to RPM.
        engine.displayRpm = static_cast<float>(
            static_cast<long double>(engine.angularVelocity) * RpmPerRadian());
    }
};
}  // namespace

void EngineTraffic::Reset() {
    // The accepted constructor stage owns these exact reset publications.
    ResetInitialRpm();
    RefreshShiftPoints();
}
void EngineTraffic::ChooseGearForDemand(volatile unsigned& originalDemand) {
    TrafficGearDemand selection{*this, originalDemand, 0, 0, 0, 0, 0, nullptr, nullptr};
    if (!selection.MeasureAxle()) return;
    selection.GatherRange();
    if (selection.PublishZeroDemand()) return;
    selection.SelectGear();
    selection.PublishSpin();
}
}  // namespace nfs::car
