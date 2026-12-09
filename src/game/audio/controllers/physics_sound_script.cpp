#include "game/audio/controllers/physics_sound_computation.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cstring>
namespace nfs::audio {
namespace {
void Copy(float& to, const float& from) { std::memcpy(&to, &from, 4); }
void PublishPair(PhysicsSoundRuntime& self) {
    const auto* entry = self.scriptTable;
    RangeCurve rpm, slip;
    // FILD -> FSTP32 is part of the original argument boundary.
    volatile float first = static_cast<float>(entry[0].first);
    volatile float nextFirst = static_cast<float>(entry[1].first);
    InitializeRangeCurve(rpm, first, nextFirst, entry[0].time, entry[1].time);
    volatile float second = static_cast<float>(entry[0].second);
    volatile float nextSecond = static_cast<float>(entry[1].second);
    InitializeRangeCurve(slip, second, nextSecond, entry[0].time, entry[1].time);
    Copy(rpm.input, self.scriptPosition);
    rpm.Recalculate();
    Copy(self.scriptRpm, rpm.value);
    Copy(slip.input, self.scriptPosition);
    slip.Recalculate();
    Copy(self.scriptSlip, slip.value);
}
}
// The numeric state machine at 0x004c80c0. Profiles are borrowed external
// resources; the cursor, interpolation, clamps and output publication live here.
void StepPhysicsSoundScript(PhysicsSoundRuntime& self, float placed, float step) {
    math::WithPrecision([&]<class Real> {
        using Wide = math::Calculation;
        const auto round = [](Wide value) { return math::RoundCalculation<Real>(value); };
        auto& services = *self.services;
        auto& scripts = services.Scripts();
        if (self.scriptState == 1) {
            self.scriptState = 1;
            if (self.scriptRequested != 0) {
                self.scriptRequested = 0;
                const auto profile = scripts.RequestedEnvelope(self.scriptSelector - 6u);
                self.scriptTable = profile.points;
                self.scriptIntervals = profile.intervalCount;
                if (self.scriptTable != nullptr) {
                    self.scriptState = 2;
                    PublishPair(self);
                }
            } else {
                Copy(self.scriptPosition, placed);
                self.scriptIndex = scripts.VehicleScriptIndex();
                if (self.scriptIndex < 0) return;
                const auto profile = scripts.VehicleEnvelope(self.scriptIndex);
                if (profile.points == nullptr || profile.intervalCount < 1) return;
                Copy(self.scriptPosition, placed);
                self.scriptState = 2;
                self.scriptIntervals = profile.intervalCount;
                self.scriptTable = profile.points;
            }
        }
        if (self.scriptState == 2) {
            if (placed < .001f)
                self.scriptPosition = math::StoreCalculation32(round(Wide(step) + self.scriptPosition));
            else Copy(self.scriptPosition, placed);
            if (self.scriptPosition > self.scriptTable[1].time) {
                for (;;) {
                    if (self.scriptState == 1) break;
                    if (--self.scriptIntervals == 0) self.scriptState = 1;
                    else ++self.scriptTable;
                    if (!(self.scriptPosition > self.scriptTable[1].time)) break;
                }
            }
            if (self.scriptState != 1) {
                PublishPair(self);
            }
            // 4c83d6/4c840e still query countdown after the last interval.
            Wide reading;
            if (scripts.Countdown(reading) && reading < 1 && reading > 0)
                self.scriptState = 3;
        } else if (self.scriptState == 3) {
            const float reading = services.Output().rpm;
            self.scriptSlip = reading < self.torqueLevel ? 100.0f : 0.0f;
            const float here = self.torqueLevel;
            const auto upper = round(Wide(reading) + 500.0f);
            Wide held = here;
            if (Wide(here) > upper) held = upper;
            else {
                const auto lower = round(Wide(reading) - 500.0f);
                if (Wide(here) < lower) held = lower;
            }
            self.scriptRpm = math::StoreCalculation32(held);
        } else {
            self.scriptRpm = math::StoreCalculation32(round(Wide(self.scriptRpm) - 500.0f));
            self.scriptSlip = math::StoreCalculation32(round(Wide(self.scriptSlip) - 15.0f));
        }
        const float first = self.scriptRpm;
        self.scriptRpm = first > 1000.0f ? (10000.0f < first ? 10000.0f : first) : 1000.0f;
        const float second = self.scriptSlip;
        self.scriptSlip = second > 0 ? (100.0f < second ? 100.0f : second) : 0.0f;
        Copy(self.torqueLevel, self.scriptRpm);
        self.followedSlip = self.scriptSlip;
        self.sliding = self.scriptSlip > 30.0f ? 1 : 0;
        Copy(self.slip, self.scriptSlip);
        services.Output().torque = self.scriptSlip;
        Copy(services.Output().rpm, self.torqueLevel);
        services.Output().sliding = self.sliding != 0;
        services.Output().surface = self.surface;
        Copy(services.Output().slip, self.slip);
    });
}
#if defined(__x86_64__)
}
#include "game/audio/controllers/physics_sound_controller.h"
namespace nfs::audio {
void PhysicsSoundController::StepScript(float placed, float step) {
    StepPhysicsSoundScript(*this, placed, step);
}
#endif
}
