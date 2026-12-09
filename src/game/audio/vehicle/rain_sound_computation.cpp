#include "game/audio/vehicle/rain_sound_computation.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
namespace nfs::math { unsigned RandomBelow_45d9a0(unsigned, unsigned*); }
namespace nfs::audio {
void ReleaseRainVoice(RainSoundRuntime& self) {
    RainVoice* const held = self.voice;
    if (held != nullptr) self.services->ReleaseVoice(held);
    self.voice = nullptr;
    self.stopping = 0;
}
void PlayRainSound(RainSoundRuntime& self) {
    if (self.voice != nullptr) {
        ReleaseRainVoice(self);
        self.stopping = 0;
        return;
    }
    const int parameters[10]{0, 0, 0, 0, 0, 0, 25000, 0, 32767, 0};
    self.voice = self.services->CreateVoice(parameters);
    self.stopping = 0;
}
void StopRainSound(RainSoundRuntime& self) {
    RainVoice* const initial = self.voice;
    if (initial == nullptr) return;
    self.fade = 10;
    self.stopping = 1;
    initial->parameters[5] = 1;
    if (self.voice->inner != nullptr) self.services->Publish(*self.voice);
}
void AnnounceRainSound(RainSoundRuntime& self) {
    if (self.announced == 1 || !self.services->CanAnnounce()) return;
    self.services->Moment(self.intensity < .5 ? 0x016c4fa1u : 0xd2c5e045u);
    self.announced = 1;
}
void UpdateRainSound(RainSoundRuntime& self, const volatile float& stepCell) {
    math::WithPrecision([&]<class Real> {
        using Wide = math::Calculation;
        const auto round = [](Wide value) { return math::RoundCalculation<Real>(value); };
        self.previousIntensity = std::bit_cast<unsigned>(self.intensity);
        // FLD32 quiets a signaling input before FST32 and the comparison.
        volatile Wide loadedIntensity = self.services->Intensity();
        const float level = math::StoreCalculation32(loadedIntensity);
        self.intensity = level;
        if (level > .01f) {
            if (self.voice == nullptr) PlayRainSound(self);
        } else if (self.voice != nullptr && self.stopping == 0) StopRainSound(self);
        const float step = stepCell;
        const float clock = self.thunderClock;
        self.thunderClock = math::StoreCalculation32(round(Wide(step) + clock));
        if (self.intensity > .25f && !self.services->StreamingActive() && self.thunderClock > self.nextThunder) {
            const unsigned count = self.thunderCount;
            if (count == 0) {
                self.thunderClock = 0;
                if (self.announced == 1) self.announced = 0;
                AnnounceRainSound(self);
                const unsigned roll = math::RandomBelow_45d9a0(20, self.randomSeed);
                const unsigned currentCount = self.thunderCount;
                const auto interval = round(Wide(roll) + 25.0f);
                self.thunderCount = currentCount + 1u;
                self.nextThunder = math::StoreCalculation32(interval);
            } else {
                const unsigned advanced = count + 1u;
                self.thunderCount = advanced;
                if (std::bit_cast<int>(advanced) > 32) self.thunderCount = 0;
            }
        }
        if (self.stopping != 0) {
            const auto remaining = round(Wide(self.fade) - stepCell);
            self.fade = math::StoreCalculation32(remaining);
            if (remaining < 0) {
                ReleaseRainVoice(self);
            }
        }
    });
}
void RearmRainVoice(RainSoundRuntime& self) {
    RainVoice* const initial = self.voice;
    if (initial == nullptr) return;
    if (initial->inner != nullptr) self.services->ReadClaims(*initial);
    const auto& source = self.services->Control();
    const bool high = source.active != 0 && (source.mode == 1 || source.mode == 0);
    const unsigned* const packed = self.services->PackedParameters();
    const int strength = packed == nullptr ? 0 : int(high ? (packed[0] >> 16) & 0x7fff : packed[0] & 0x7fff);
    self.voice->parameters[2] = strength;
    self.voice->parameters[4] = 0;
    self.voice->parameters[0] = high ? 1 : 0;
    self.voice->parameters[1] = 0;
    self.voice->parameters[3] = 7000;
    if (self.voice->inner != nullptr) self.services->Publish(*self.voice);
}
void PublishRainSoundLevels(RainSoundRuntime& self) {
    self.levels[2] = self.voice != nullptr && self.stopping == 0 ? 32767 : 0;
}
}
