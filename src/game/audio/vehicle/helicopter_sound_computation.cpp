#include "game/audio/vehicle/helicopter_sound_computation.h"
#include "game/math/scalar/integer_conversion.h"
#include <algorithm>
#include <bit>
namespace nfs::audio {
void CreateHelicopterEffectVoice(HelicopterEffectRuntime& self) {
    VehicleEffectVoice* const made = self.services->Allocate(VehicleEffectKind::Helicopter);
    if (made != nullptr) {
        constexpr int low[]{0, -8192, 0, 0, 0, 0, -100, 0, 0, 0, 0, 0};
        constexpr int high[]{32767, 8192, 1, 32767, 65535, 1024, 100, 25000, 25000, 32767, 32767, 1023};
        for (unsigned i = 0; i < 12; ++i) made->parameters[i] = std::clamp(self.initial[i], low[i], high[i]);
        if (self.services->Submit(VehicleEffectKind::Helicopter, *made) < 0) {
            self.services->Request(VehicleEffectKind::Helicopter);
            self.services->Submit(VehicleEffectKind::Helicopter, *made);
        }
    }
    self.voice = made;
    if (self.dirty != nullptr) *self.dirty = 1;
}
void UpdateHelicopterEffect(HelicopterEffectRuntime& self) {
    if (self.helicopter != nullptr && self.helicopter->active) {
        self.speed = math::IntegerConversion::ToInt32(self.helicopter->speed);
        const int distance = math::IntegerConversion::ToInt32(self.helicopter->distance);
        self.distance = distance;
        int azimuth = 0;
        const unsigned* levels = self.levels;
        if (levels != nullptr) {
            const unsigned word = *static_cast<const volatile unsigned*>(levels);
            if (self.services->VolumeEnabled()) azimuth = int(word & 0xffff);
        }
        if (distance > 100) self.distance = 100;
        self.rotation = self.helicopter->rotation;
        if (azimuth > 0x4000 && azimuth < 0xc000) self.distance = std::bit_cast<int>(0u - unsigned(self.distance));
        if (self.voice == nullptr) return;
        self.voice->parameters[4] = std::clamp(azimuth, 0, 65535);
        self.voice->parameters[6] = std::clamp(self.distance, -100, 100);
        levels = self.levels;
        self.voice->parameters[3] = levels == nullptr ? 0 : int((*levels >> 16) & 0x7fff);
        levels = self.levels;
        self.voice->parameters[9] = levels == nullptr ? 0 : int((*levels >> 16) & 0x7fff);
        self.voice->parameters[5] = std::clamp(self.speed, 0, 1024);
        levels = self.levels;
        const int pitch = levels == nullptr ? 0 : PitchMultiplier(levels[1] & 0xffff, self.pitchTables);
        self.voice->parameters[1] = std::clamp(pitch, -8192, 8192);
        self.voice->parameters[11] = std::clamp(self.rotation, 0, 1023);
    } else {
        if (self.voice == nullptr) return;
        self.voice->parameters[3] = 0;
        self.voice->parameters[9] = 0;
    }
    VehicleEffectVoice* const voice = self.voice;
    if (voice->inner != nullptr) self.services->Publish(VehicleEffectKind::Helicopter, *voice);
}
}
