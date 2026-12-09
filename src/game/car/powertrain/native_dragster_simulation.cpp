#if defined(__x86_64__)
#include "game/car/powertrain/enginedragster.h"
#include "core/hook.h"
#include <bit>
namespace nfs::car {
namespace {
float Read(volatile unsigned& word) { return std::bit_cast<float>(unsigned(word)); }
} // namespace
void EngineDragster::Simulate(volatile unsigned& step) {
    const unsigned held = step;
    shiftStrength.bits = 0;
    EngineRacer::SimulateEntry(static_cast<EngineRacer*>(this), held);
    ComputeHeatEntry(this, std::bit_cast<float>(held));
    AdvanceShiftBonus(step);
    PublishRpmFraction(step);
}
void EngineDragster::SimulateEntry(void* self, unsigned step) {
    static_cast<EngineDragster*>(self)->Simulate(step);
}
void EngineDragster::AdvanceShiftBonus(volatile unsigned& step) {
    if (!(bonusStrength > 0.0f) || SimulationCoupling().Coupled() != 0)
        return;
    math::WithPrecision([&]<class Real>() {
        const Real remaining = Real(bonusDuration) - Read(step);
        bonusDuration = remaining;
        if (remaining <= Real(0)) {
            bonusDuration = 0.0f;
            bonusStrength = 0.0f;
        }
    });
}
void EngineDragster::PublishRpmFraction(volatile unsigned& step) {
    math::WithPrecision([&]<class Real>() {
        volatile float low = rpmTrack.Minimum();
        step = std::bit_cast<unsigned>(float(low));
        volatile float high = rpmTrack.Maximum();
        const Real current = rpmTrack.Current();
        volatile float rounded = current;
        if (!(current > Real(Read(step)))) {
            normalizedRpm = 0.0f;
            return;
        }
        const Real span = Real(high) - Read(step);
        if (!(span > Real(0)))
            return;
        volatile float fraction = (Real(rounded) - Read(step)) / span;
        step = std::bit_cast<unsigned>(float(fraction));
        if (!(Read(step) < 1.0f)) {
            normalizedRpm = 1.0f;
            return;
        }
        const float selected = Read(step);
        normalizedRpm = Real(0) > Real(selected) ? 0.0f : selected;
    });
}
bool EngineDragster::HeatUpdateAllowed() {
    auto* first = heatControl;
    if (first->Limited())
        return false;
    auto* second = heatControl;
    if (second->Mode())
        return false;
    auto* driver = heatDriver;
    auto* subject = driver->Subject();
    if (subject && subject->Blocked())
        return false;
    if (heatGate.Blocked())
        return false;
    return gearbox.Current() != 2 || !(bonusStrength > 0.0f);
}
void EngineDragster::ComputeHeat(volatile unsigned& step) {
    if (!HeatUpdateAllowed())
        return;
    math::WithPrecision([&]<class Real>() {
        const float rate = normalizedRpm > 0.0f ? 0.45f : -0.1f;
        Real reached = Real(rate) * Read(step) + torquePenalty;
        if (Real(0) > reached)
            reached = Real(0);
        torquePenalty = reached;
        if (reached >= Real(1) && heatGate.Pin())
            blownTorqueBits = 0x3f800000;
    });
}
void EngineDragster::ComputeHeatEntry(void* self, float value) {
    unsigned bits = std::bit_cast<unsigned>(value);
    static_cast<EngineDragster*>(self)->ComputeHeat(bits);
}
} // namespace nfs::car
NFS_BIND_CODE(0x006b00f0, nfs::car::EngineDragster::SimulateEntry);
NFS_BIND_CODE(0x006930f0, nfs::car::EngineDragster::ComputeHeatEntry);
#endif
