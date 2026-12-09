#include "game/audio/vehicle/truck_sound_computation.h"
#include "game/math/native_transcendentals.h"
#include "game/math/precision_arithmetic.h"
#include <algorithm>
#include <bit>
namespace nfs::math { unsigned RandomBelow_45d9a0(unsigned, unsigned*); }
namespace nfs::audio {
namespace {
int Sample(TruckEffectRuntime& self) {
    const unsigned* const levels = self.levels;
    if (levels == nullptr) return 0;
    const bool gate = self.services->VolumeEnabled();
    const unsigned word = *static_cast<const volatile unsigned*>(levels);
    return gate ? int(word & 0xffff) : 0;
}
math::Calculation Speed(const TruckSoundTelemetry& car, bool sideways) {
    return math::WithPrecision([&]<class Real> {
        using Wide = math::Calculation;
        const auto r = [](Wide v) { return math::RoundCalculation<Real>(v); };
        const Wide z = car.velocity[2], y = car.velocity[1], x = car.velocity[0];
        const Wide sum = sideways ? r(r(r(y*y) + r(z*z)) + r(x*x)) : r(r(r(x*x) + r(y*y)) + r(z*z));
        return r(r(::nfs::SquareRoot(sum)) * 2.23699f);
    });
}
bool Select(TruckEffectRuntime& self) {
    if (self.record != nullptr) return true;
    if (self.telemetry->alternate != 0) {
        self.record = BuildTruckSoundRecord(self, math::RandomBelow_45d9a0(4, self.randomSeed) + 2u);
        if (self.record == nullptr || self.record->inner == nullptr) return false;
        return std::bit_cast<int>(self.services->ReadClaims(*self.record)) >= 3;
    }
    if (!(self.telemetry->throttle > .5f) && !(self.telemetry->brake > 0)) return true;
    if (!(Speed(*self.telemetry, false) < 1) || !(self.previousSpan >= 1) || self.brakeLatch != 0) return true;
    self.record = BuildTruckSoundRecord(self, math::RandomBelow_45d9a0(2, self.randomSeed));
    if (self.record == nullptr || self.record->inner == nullptr ||
        std::bit_cast<int>(self.services->ReadClaims(*self.record)) < 3) return false;
    self.brakeLatch = 1;
    return true;
}
}
VehicleEffectVoice* BuildTruckSoundRecord(TruckEffectRuntime& self, unsigned seed) {
    VehicleEffectVoice* const made = self.services->Allocate(VehicleEffectKind::Truck);
    if (made != nullptr) {
        const int sample = Sample(self);
        made->parameters[0] = std::clamp(std::bit_cast<int>(seed), 0, 15);
        made->parameters[1] = 0; made->parameters[2] = 0; made->parameters[3] = std::clamp(sample, 0, 65535);
        made->parameters[4] = 25000; made->parameters[5] = 0; made->parameters[6] = 32767; made->parameters[7] = 0;
        if (self.services->Submit(VehicleEffectKind::Truck, *made) < 0) {
            self.services->Request(VehicleEffectKind::Truck);
            self.services->Submit(VehicleEffectKind::Truck, *made);
        }
    }
    return made;
}
void StopTruckEffectSound(TruckEffectRuntime& self) {
    if (self.record != nullptr) self.services->Release(self.record);
    self.record = nullptr;
}
void UpdateTruckEffectSound(TruckEffectRuntime& self) {
    if (!Select(self)) { StopTruckEffectSound(self); return; }
    if (self.brakeLatch != 0 && Speed(*self.telemetry, true) > self.previousSpan) self.brakeLatch = 0;
    self.previousSpan = math::StoreCalculation32(Speed(*self.telemetry, false));
}
void PublishTruckEffectSound(TruckEffectRuntime& self) {
    if (self.record == nullptr) return;
    if (self.record->inner != nullptr && self.services->ReadClaims(*self.record) == 1) { StopTruckEffectSound(self); return; }
    const unsigned* levels = self.levels;
    self.record->parameters[1] = levels == nullptr ? 0 : int((*levels >> 16) & 0x7fff);
    self.record->parameters[3] = std::clamp(Sample(self), 0, 65535);
    levels = self.levels;
    const int mapped = levels == nullptr ? 0 : PitchMultiplier(levels[1] & 0xffff, self.pitchTables);
    const int value = std::bit_cast<int>(unsigned(mapped) - 4096u);
    self.record->parameters[2] = std::clamp(value, -16383, 16383);
    if (self.record->inner != nullptr) self.services->Publish(VehicleEffectKind::Truck, *self.record);
}
}
