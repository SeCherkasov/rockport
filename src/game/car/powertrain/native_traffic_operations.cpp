#if defined(__x86_64__)
#include "game/car/powertrain/native_traffic.h"
#include "game/attrib/instances/default_value.h"
#include "core/hook.h"
#include <bit>
#include <cstddef>

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
template<class Real> float Narrow(Real value) { volatile float result = value; return result; }
struct __attribute__((may_alias)) TireDimensions {
    unsigned char unk_00[0x28];
    volatile float aspect[2], rim[2];
    unsigned char unk_38[8];
    volatile float section[2];
};
template<class Real> Real Diameter(const PowertrainCollection& collection, unsigned side) {
    const auto* source = static_cast<const TireDimensions*>(collection.base);
    const unsigned index = side == 0 ? 1 : 0;
    Real value = Real(source->aspect[index]) * Real(0.01f);
    value *= source->section[index];
    value *= Real(0.002f);
    const Real rim = Real(source->rim[index]) * Real(0.0254f);
    return value + rim;
}
float Ratio(TrafficTransmissionRecord* held, unsigned index) {
    return index < held->gearRatios.count
        ? reinterpret_cast<const volatile float*>(&held->gearRatios + 1)[index]
        : *static_cast<const volatile float*>(attrib::DefaultValuePtr(4));
}
} // namespace

void EngineTraffic::ResetInitialRpm() {
    math::WithPrecision([&]<class Real>() {
        auto* record = simulationRecord;
        driveTorque = 0.0f;
        angularVelocity = Real(record->idleRpm) * Real(0.10471976f);
        // Reload after the angular store, retaining possible record aliases.
        displayRpmBits = *reinterpret_cast<const volatile Word*>(&record->idleRpm);
        targetAngularVelocity = 0.0f;
        shiftHold = 0.0f;
        selectedGear = 2;
        throttleBits = 0;
    });
}
void EngineTraffic::Reset() { ResetInitialRpm(); RefreshShiftPoints(); }

void EngineTraffic::ChooseGearForDemand(volatile unsigned& demandBits) {
    math::WithPrecision([&]<class Real>() {
        const float left = Narrow(Diameter<Real>(inductionCollection, 0) * Real(0.5f));
        Real measured = Diameter<Real>(inductionCollection, 1) * Real(0.5f);
        measured += left;
        measured *= Real(0.5f);
        const float speed = Narrow(measured);
        if (measured <= Real(0)) return;
        const float demand = std::bit_cast<float>(unsigned(demandBits));
        auto* heldEngine = simulationRecord;
        const Real perSpeed = Real(demand) / speed;
        auto* initial = transmissionRecord;
        const float scale = std::bit_cast<float>(unsigned(initial->finalDriveBits));
        const float demandPerSpeed = Narrow(perSpeed);
        const float top = Narrow(Real(heldEngine->redlineRpm) * Real(0.10471976f));
        const float idle = Narrow(Real(heldEngine->idleRpm) * Real(0.10471976f));
        if (std::bit_cast<float>(unsigned(demandBits)) == 0.0f) {
            shiftHold = 0.0f;
            selectedGear = 2;
            const Real spin = Real(heldEngine->idleRpm) * Real(0.10471976f);
            angularVelocity = spin;
            targetAngularVelocity = spin;
            return;
        }
        if (std::bit_cast<float>(unsigned(demandBits)) < 0.0f) {
            selectedGear = 0;
            shiftHold = 0.0f;
        } else {
            selectedGear = 2;
            unsigned gear = 2;
            if (initial->gearRatios.count > gear) {
                do {
                    const float ratio = Ratio(transmissionRecord, gear);
                    const Real product = Real(scale) * ratio;
                    if (product > Real(0)) {
                        const Real reachable = (Real(top) / product) * speed;
                        if (reachable < std::bit_cast<float>(unsigned(demandBits)))
                            selectedGear = std::bit_cast<int>(gear);
                    }
                    ++gear;
                } while (gear < transmissionRecord->gearRatios.count);
            }
        }
        const float ratio = Ratio(transmissionRecord, unsigned(selectedGear));
        Real spin = Real(scale) * ratio;
        spin *= demandPerSpeed;
        Real range = Real(top) - idle;
        range /= top;
        spin *= range;
        spin += idle;
        angularVelocity = spin;
        targetAngularVelocity = spin;
        displayRpm = Real(angularVelocity) * Real(9.549296f);
    });
}
math::Calculation EngineTraffic::HorsePower() {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const unsigned rpm = displayRpmBits;
        Real torque = Real(EngineTuning::Torque(&engineCollection, std::bit_cast<float>(rpm)));
        torque *= Real(1.3558f);
        torque *= throttle;
        torque *= displayRpm;
        torque *= Real(0.7376f);
        return torque * Real(0.00019040366f);
    });
}
math::Calculation EngineTraffic::ReadSpeedometer() {
    const unsigned gear = unsigned(transmission.table->count(&transmission));
    const float rpm = Narrow(torqueListener.Rpm());
    return DrivetrainSpeedometerRead(&transmissionCollection, &engineCollection, &inductionCollection,
                                     std::bit_cast<unsigned>(rpm), gear, 0);
}
void EngineTraffic::ResetEntry(void* self) { static_cast<EngineTraffic*>(self)->Reset(); }
void EngineTraffic::ChooseGearForDemandEntry(void* face, float demand) {
    auto* self = reinterpret_cast<EngineTraffic*>(static_cast<unsigned char*>(face) -
                                                  offsetof(EngineTraffic, torqueListener));
    volatile unsigned bits = std::bit_cast<unsigned>(demand);
    self->ChooseGearForDemand(bits);
}
math::Calculation EngineTraffic::HorsePowerEntry(void* face) {
    return reinterpret_cast<EngineTraffic*>(static_cast<unsigned char*>(face) -
                                            offsetof(EngineTraffic, torqueListener))->HorsePower();
}
math::Calculation EngineTraffic::ReadSpeedometerEntry(void* face) {
    return reinterpret_cast<EngineTraffic*>(static_cast<unsigned char*>(face) -
                                            offsetof(EngineTraffic, transmission))->ReadSpeedometer();
}
} // namespace nfs::car
NFS_BIND_CODE(0x006a2df0, nfs::car::EngineTraffic::ResetEntry);
NFS_BIND_CODE(0x006a2e30, nfs::car::EngineTraffic::ChooseGearForDemandEntry);
NFS_BIND_CODE(0x006a2d60, nfs::car::EngineTraffic::HorsePowerEntry);
NFS_BIND_CODE(0x00693510, nfs::car::EngineTraffic::ReadSpeedometerEntry);
#endif
