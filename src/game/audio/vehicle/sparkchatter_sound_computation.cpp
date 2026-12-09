#include "game/audio/vehicle/sparkchatter_sound_computation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <algorithm>
#include <bit>
namespace nfs::audio {
namespace {
void Publish(SparkChatterRuntime& self) { if (self.node->inner != nullptr) self.services->Publish(VehicleEffectKind::SparkChatter, *self.node); }
}
void AcquireSparkChatterVoice(SparkChatterRuntime& self) {
    if (self.dirty != nullptr) *self.dirty = 1;
    VehicleEffectVoice* const made = self.services->Allocate(VehicleEffectKind::SparkChatter);
    if (made != nullptr) {
        made->parameters[0] = std::clamp(self.telemetry->initialVolume, 0, 100);
        made->owner = &self;
        for (unsigned i = 1; i < 11; ++i) made->parameters[i] = 0;
        if (self.services->Submit(VehicleEffectKind::SparkChatter, *made) < 0) {
            self.services->Request(VehicleEffectKind::SparkChatter);
            self.services->Submit(VehicleEffectKind::SparkChatter, *made);
        }
    }
    self.node = made;
    if ((*self.initialized & 1) == 0) {
        *self.initialized |= 1;
        *self.initialClaims = made->inner == nullptr ? 0 : self.services->ReadClaims(*made);
    }
}
void UpdateSparkChatterSound(SparkChatterRuntime& self) {
    auto& car = *self.telemetry;
    if (self.enabled == 0 || car.carKind != 2 || car.requested == 0 || self.node == nullptr || (car.mode != 1 && car.mode != 2)) return;
    if (self.node->parameters[8] == 1) self.node->parameters[8] = 0;
    else { car.requested = 0; self.node->parameters[8] = 1; }
    Publish(self);
}
void PublishSparkChatterSound(SparkChatterRuntime& self) {
    if (self.node == nullptr) return;
    const unsigned* packed = self.packedParameters;
    const unsigned weight = packed == nullptr ? 0 : (*packed >> 16) & 0x7fff;
    const unsigned multiplier = unsigned(self.services->AttributeWeight());
    packed = self.packedParameters;
    const int scaled = std::bit_cast<int>(multiplier * weight) >> 15;
    int level = 0;
    if (packed != nullptr) {
        const bool gate = self.services->VolumeEnabled();
        const unsigned word = *static_cast<const volatile unsigned*>(packed);
        if (gate) level = int(word & 0xffff);
    }
    self.node->parameters[4] = std::clamp(level, 0, 65536);
    self.node->parameters[5] = 0; self.node->parameters[6] = 0; self.node->parameters[8] = 0;
    self.node->parameters[2] = std::clamp(math::IntegerConversion::ToInt32(self.telemetry->clock), 0, 10000);
    const int pitch = math::WithPrecision([&]<class Real> {
        return math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(math::Calculation(self.telemetry->speed) * 10.24f));
    });
    self.node->parameters[7] = std::clamp(pitch, 0, 1024);
    self.node->parameters[3] = std::clamp(scaled, 0, 32787);
    self.node->parameters[9] = std::clamp(int(self.telemetry->flag), 0, 1);
    self.node->parameters[10] = self.telemetry->recordState != 0 ? 1 : 0;
    Publish(self);
}
void PublishSparkChatterLimit(SparkChatterRuntime& self) {
    self.levels->limit = self.selected == nullptr ? 0 : 32767;
    if (self.selected != nullptr) self.levels->selected = self.selected;
}
}
