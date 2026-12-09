#if defined(__x86_64__)
#include "game/car/powertrain/enginetraffic.h"
#include "game/car/powertrain/native_braking.h"
#include "core/hook.h"
#include <bit>
namespace nfs::car {
namespace {
using math::Calculation;
int Next(int gear, unsigned delta) { return std::bit_cast<int>(unsigned(gear) + delta); }
struct __attribute__((may_alias)) SpeedTable {
    void* unk_00[20];
    Calculation (*angularVelocity)(TrafficEngineOwner*, int);
};
template <class Real> Real Axle(TrafficEngineOwner* held, unsigned a, unsigned b) {
    auto* table = reinterpret_cast<SpeedTable*>(held->table);
    volatile float first = table->angularVelocity(held, a);
    table = reinterpret_cast<SpeedTable*>(held->table);
    const Real second = table->angularVelocity(held, b);
    return second + first;
}
} // namespace
Calculation EngineTraffic::GearRatio(const volatile unsigned& index) {
    auto* held = transmissionRecord;
    return TransmissionRatioArray::Read(&held->ratioTables.gearRatios, index);
}
Calculation EngineTraffic::GearTorqueScale(const volatile unsigned& index) {
    auto* held = transmissionRecord;
    return TransmissionRatioArray::Read(&held->ratioTables.torqueScales, index);
}
Calculation EngineTraffic::GearRatioEntry(EngineTraffic* self, unsigned index) {
    return self->GearRatio(index);
}
Calculation EngineTraffic::GearTorqueScaleEntry(EngineTraffic* self, unsigned index) {
    return self->GearTorqueScale(index);
}
Calculation EngineTraffic::DifferentialAngularVelocity(unsigned&) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        // The current-gear slot precedes the two record/axle observations.
        using Current = int (*)(AutomaticTransmission*);
        const auto* slots = reinterpret_cast<void* const*>(transmission.table);
        const bool floored = reinterpret_cast<Current>(slots[1])(&transmission) == 0;
        volatile float front = 0.0f;
        if (transmissionRecord->frontLoad > 0.0f) {
            Real mean = Axle<Real>(simulationOwner, 1, 0) * Real(0.5f);
            if (!(floored ? mean < Real(0) : mean > Real(0)))
                mean = Real(0);
            front = mean;
        }
        if (transmissionRecord->frontLoad < 1.0f) {
            const Real mean = Axle<Real>(simulationOwner, 3, 2) * Real(0.5f);
            if (floored ? mean < front : mean > front)
                return mean;
        }
        return front;
    });
}
Calculation EngineTraffic::DifferentialAngularVelocityEntry(void* self) {
    unsigned unused = 0;
    return static_cast<EngineTraffic*>(self)->DifferentialAngularVelocity(unused);
}
Calculation EngineTraffic::BrakingTorque(TrafficBrakeArguments& incoming) {
    return detail::BrakeTorque([&] { return reinterpret_cast<detail::BrakeRecord*>(simulationRecord); },
                               incoming);
}
Calculation EngineTraffic::BrakingTorqueEntry(void* self, unsigned scale, unsigned at) {
    TrafficBrakeArguments incoming{scale, at};
    return static_cast<EngineTraffic*>(self)->BrakingTorque(incoming);
}
Calculation EngineTraffic::TorquePoint(unsigned bits) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        return Real(EngineTuning::Torque(&engineCollection, std::bit_cast<float>(bits))) * Real(1.3558f);
    });
}
Calculation EngineTraffic::TorquePointEntry(void* self, unsigned bits) {
    return static_cast<EngineTraffic*>(self)->TorquePoint(bits);
}
void EngineTraffic::AdvanceShifting(volatile unsigned& original) {
    if (selectedGear >= 1)
        AutoShift();
    if (!(shiftHold > 0.0f))
        return;
    math::WithPrecision([&]<class Real>() {
        const float timer = shiftHold;
        const float step = std::bit_cast<float>(unsigned(original));
        const Real remaining = Real(timer) - step;
        shiftHold = remaining;
        if (remaining <= Real(0))
            shiftHold = 0.0f;
    });
}
void EngineTraffic::AdvanceShiftingEntry(void* self, unsigned original) {
    static_cast<EngineTraffic*>(self)->AdvanceShifting(original);
}

void EngineTraffic::AutoShift() {
    math::WithPrecision([&]<class Real>() {
        const int initial = selectedGear;
        if (initial == 0 || shiftHold > 0.0f)
            return;
        volatile float rpm = Real(ShiftSchedule().angularVelocity) * Real(9.549296f);
        if (initial == 1) {
            selectedGear = 2;
            return;
        }
        if (!(shiftHold <= 0.0f))
            return;
        volatile float up = ShiftSchedule().Upshift(initial);
        volatile float down = ShiftSchedule().Downshift(initial);
        volatile float lower = 0.0f;
        volatile float lowRatio = GearRatioEntry(this, Next(initial, ~0u));
        const int current = selectedGear;
        if (current != 2 && lowRatio > 0.0f) {
            volatile float previous = ShiftSchedule().PreviousUpshift(current);
            const Real highRatio = GearRatioEntry(this, current);
            lower = highRatio * (Real(previous) / lowRatio) - Real(200.0f);
        }
        int heldGear = selectedGear;
        if (heldGear <= 2)
            down = ShiftSchedule().throttle < 0.2f ? Real(automaticEngineRecord->idleRpm) + Real(100.0f)
                                                   : Real(0);
        if (rpm >= up) {
            AutomaticTransmissionTable* const heldTable = transmission.table;
            heldGear = selectedGear;
            if (heldGear < heldTable->count(&transmission)) {
                transmission.Select(Next(heldGear, 1u));
                return;
            }
        }
        if (rpm <= down && heldGear > 1 && rpm <= lower)
            transmission.Select(Next(heldGear, ~0u));
    });
}
void EngineTraffic::AutoShiftEntry(void* self) { static_cast<EngineTraffic*>(self)->AutoShift(); }

} // namespace nfs::car
NFS_BIND_CODE(0x006a3180, nfs::car::EngineTraffic::AutoShiftEntry);
NFS_BIND_CODE(0x006a3440, nfs::car::EngineTraffic::AdvanceShiftingEntry);
NFS_BIND_CODE(0x006a29b0, nfs::car::EngineTraffic::GearRatioEntry);
NFS_BIND_CODE(0x006a29e0, nfs::car::EngineTraffic::GearTorqueScaleEntry);
NFS_BIND_CODE(0x006a3340, nfs::car::EngineTraffic::DifferentialAngularVelocityEntry);
NFS_BIND_CODE(0x00693410, nfs::car::EngineTraffic::TorquePointEntry);
NFS_BIND_CODE(0x006a2ff0, nfs::car::EngineTraffic::BrakingTorqueEntry);
#endif
