#include "game/audio/controllers/engine_sound_computation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cstring>
namespace nfs::audio {
namespace {
using Wide = math::Calculation;
void Copy(float& destination, const float& source) { std::memcpy(&destination, &source, 4); }
unsigned Bits(const float& value) { return std::bit_cast<unsigned>(value); }
template<class Real> Wide Round(Wide value) { return math::RoundCalculation<Real>(value); }
template<class Real> Wide Slew(float current, float wanted) {
    const auto upper = Round<Real>(Wide(current) + 50.0f);
    if (Wide(wanted) > upper) return upper;
    const auto lower = Round<Real>(Wide(current) - 50.0f);
    return Wide(wanted) < lower ? lower : Wide(wanted);
}
}
void UpdateEngineSoundRpm(EngineSoundRuntime& self, const volatile unsigned& elapsedWord) {
    math::WithPrecision([&]<class Real> {
        auto* const unit = self.settings;
        float reading;
        if (unit != nullptr && unit->mode != 0) Copy(reading, unit->rpm);
        else {
            auto* const box = self.stateSource;
            if (box != nullptr && box->Active() != 0) Copy(reading, box->Rpm());
            else Copy(reading, self.vehicle->sound->rpm);
        }
        if (self.quiet != 0 && unit->mode == 0) {
            const float wanted = self.vehicle->sound->rpm;
            const Wide answer = self.rpm;
            const float held = math::StoreCalculation32(answer);
            const auto upper = Round<Real>(answer + 999.0f);
            if (Wide(wanted) > upper) reading = math::StoreCalculation32(upper);
            else {
                const auto lower = Round<Real>(Wide(held) - 60.0f);
                reading = Wide(wanted) < lower ? math::StoreCalculation32(lower) : wanted;
            }
        }
        self.previousRpm = Bits(self.rpm);
        const auto total = Round<Real>(Round<Real>(Round<Real>(Wide(reading) + self.rpmLfo) +
                                                    std::bit_cast<float>(self.compression.field_74)) + self.rpmLfo);
        self.rpm = math::StoreCalculation32(total);
        self.smoothedRpm = math::StoreCalculation32(Round<Real>(
            Round<Real>(Wide(self.smoothedRpm) * .95f) + Round<Real>(total * .05f)));
        float target = reading;
        const int mode = self.settings->mode;
        if (mode == 2 || mode == 1) Copy(target, self.settings->targetRpm);
        else if (self.stateSource->Active() == 1) Copy(target, self.vehicle->sound->rpm);
        else if (self.redlining != 0) {
            const unsigned rising = self.risingRpm;
            const float wanted = rising != 0 ? 200.0f : 0.0f;
            const auto moved = Slew<Real>(self.rpmSlew, wanted);
            self.rpmSlew = math::StoreCalculation32(moved);
            if (moved == Wide(wanted)) self.risingRpm = rising == 0 ? 1 : 0;
            target = math::StoreCalculation32(Round<Real>(Wide(reading) - self.rpmSlew));
        }
        self.rpmSamples.Record(Bits(target));
        self.rpmSamples.Recalculate();
        const auto normalized = Round<Real>(Round<Real>(Wide(self.rpmSamples.mean) - 1000.0f) *
                                            std::bit_cast<float>(0x38e90453u));
        if (self.vehicle->forced != 0) {
            self.vehicle->normalizedTorque = math::StoreCalculation32(normalized);
            return;
        }
        if (self.rollingStart != 0) {
            Copy(self.vehicle->normalizedTorque, self.vehicle->physicalTorque);
            return;
        }
        if (!(self.countdown > 0)) {
            self.vehicle->normalizedTorque = math::StoreCalculation32(normalized);
            return;
        }
        const auto left = Round<Real>(Wide(self.countdown) - std::bit_cast<float>(unsigned(elapsedWord)));
        self.countdown = math::StoreCalculation32(left);
        if (left < 0) self.countdown = 0;
        const float remaining = static_cast<volatile EngineSoundRuntime&>(self).countdown;
        const auto ramp = Round<Real>(Round<Real>(Wide(.7f) - remaining) *
                                      std::bit_cast<float>(0x3fb6db6eu));
        const Wide carried = self.vehicle->physicalTorque;
        self.vehicle->normalizedTorque = math::StoreCalculation32(Round<Real>(
            Round<Real>(ramp * Round<Real>(normalized - carried)) + carried));
    });
}
void UpdateEngineSoundTorque(EngineSoundRuntime& self) {
    math::WithPrecision([&]<class Real> {
        auto* const unit = self.settings;
        if (unit != nullptr && unit->mode != 0) self.torqueSamples.Flush(Bits(unit->torque));
        else if (self.stateSource->Active() != 0) self.torqueSamples.Flush(Bits(self.stateSource->Torque()));
        else self.torqueSamples.Record(Bits(self.vehicle->sound->torque));
        self.torqueSamples.Recalculate();
        const auto sum = Round<Real>(Wide(self.torqueLfo) + self.torqueSamples.mean);
        self.torque = math::StoreCalculation32(sum);
        self.smoothedTorque = math::StoreCalculation32(Round<Real>(
            Round<Real>(sum * .05f) + Round<Real>(Wide(self.smoothedTorque) * .95f)));
    });
}
void UpdateEngineSoundVolume(EngineSoundRuntime& self) {
    math::WithPrecision([&]<class Real> {
        self.volume = 0x7fff;
        if (self.settings->mode != 0) {
            const int turned = math::IntegerConversion::ToInt32(
                Round<Real>(Wide(self.settings->volume) * -32767.0f));
            self.volume = std::bit_cast<int>(0x7fffu - unsigned(turned));
        }
        const int lfo = math::IntegerConversion::ToInt32(Wide(self.filterLfo));
        self.volume = std::bit_cast<int>(unsigned(self.volume) + unsigned(lfo));
    });
}
bool EngineSoundIsQuiet(const EngineSoundRuntime& self) {
    if (self.vehicle->forced != 0 || self.stateSource->Active() != 0) return false;
    return !(self.rpm > std::bit_cast<float>(0x451c4000u));
}
}
