#include "game/audio/vehicle/gearbox_sound_computation.h"
#include "game/audio/vehicle/shift_sound_limit.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <algorithm>
#include <bit>
namespace nfs::audio {
namespace {
int Clamp(int value, int high) { return value < 0 ? 0 : value > high ? high : value; }
int Product(int first, int second) { return std::bit_cast<int>(unsigned(first) * unsigned(second)) >> 15; }
bool InGear(int state) { return state == 1 || state == 2 || state == 3; }
int GatedSample(GearboxSoundRuntime& self, bool wordFirst = false) {
    const unsigned* const packed = self.services->PackedParameters();
    if (packed == nullptr) return 0;
    if (wordFirst) {
        const unsigned word = *static_cast<const volatile unsigned*>(packed);
        return self.services->VolumeEnabled() ? int(word & 0xffff) : 0;
    }
    const bool gate = self.services->VolumeEnabled();
    const unsigned word = *static_cast<const volatile unsigned*>(packed);
    return gate ? int(word & 0xffff) : 0;
}
int PackedGain(GearboxSoundRuntime& self, unsigned word, unsigned shift) {
    const unsigned* const packed = self.services->PackedParameters();
    return packed == nullptr ? 0 : int((packed[word] >> shift) & 0x7fff);
}
void Submit(GearboxSoundRuntime& self, GearboxVoiceKind kind, GearboxVoice& voice) {
    if (self.services->Submit(kind, voice) < 0) {
        self.services->Request(kind);
        self.services->Submit(kind, voice);
    }
}
void Release(GearboxSoundRuntime& self, GearboxVoice*& slot) {
    if (slot != nullptr) self.services->Release(slot);
    slot = nullptr;
}
void Retire(GearboxSoundRuntime& self, GearboxVoice*& slot) {
    if (slot == nullptr || slot->inner == nullptr ||
        std::bit_cast<int>(self.services->ReadClaims(*slot)) <= 1) Release(self, slot);
}
int SampleWeight(GearboxSoundRuntime& self, unsigned reading) {
    const int weight = self.services->AttributeWeight();
    return Product(math::IntegerConversion::ToInt32(self.curve->Sample(reading)), weight);
}
unsigned Raw(const float& value) { unsigned word; __builtin_memcpy(&word, &value, 4); return word; }
void SwitchParameters(GearboxSoundRuntime& self, GearboxVoice& voice, int kind, int level, bool wordFirst = false) {
    const int sample = GatedSample(self, wordFirst);
    const auto& car = *self.telemetry;
    voice.parameters[0] = kind;
    voice.parameters[1] = Clamp(car.volume, 100);
    voice.parameters[2] = Clamp(math::IntegerConversion::ToInt32(car.rpm), 10000);
    voice.parameters[3] = Clamp(level, 32787);
    voice.parameters[4] = Clamp(sample, 65536);
    voice.parameters[5] = 0;
    voice.parameters[6] = 0;
}
void Silence(GearboxSoundRuntime& self, GearboxVoiceKind kind, GearboxVoice*& slot, unsigned level) {
    GearboxVoice* const voice = slot;
    if (voice == nullptr) return;
    voice->parameters[level] = 0;
    GearboxVoice* const current = slot;
    if (current->inner != nullptr) self.services->Publish(kind, *current);
}
}
void PlayGearboxShift(GearboxSoundRuntime& self) {
    math::WithPrecision([&]<class Real> {
        using Wide = math::Calculation;
        const auto round = [](Wide value) { return math::RoundCalculation<Real>(value); };
        const int scale = InGear(self.shifting->state) ? self.settings->inGearScale : self.settings->outOfGearScale;
        const int rpm = math::IntegerConversion::ToInt32(self.telemetry->rpm);
        const Wide wide = round(round(Wide(rpm) - 1500.f) * std::bit_cast<float>(0x392151c3u));
        const float narrow = math::StoreCalculation32(wide);
        const Wide shaped = wide > 0 ? (narrow > 1 ? 1 : Wide(narrow)) : 0;
        const Wide shifted = round(round(round(shaped * .9f) + .1f) * -512.f);
        const int index = math::IntegerConversion::ToInt32(round(shifted + 512.f));
        const int gain = self.gains->ShapeWord(index).value_or(0);
        const int level = Product(PackedGain(self, InGear(self.shifting->state) ? 0 : 1,
                                                   InGear(self.shifting->state) ? 16 : 0), Product(gain, scale));
        Release(self, self.shiftVoice);
        const int gear = InGear(self.shifting->state) ? 1 : 0;
        const int quiet = self.telemetry->engineRunning == 0 ? 1 : 0;
        GearboxVoice* const made = self.services->AllocateVoice(GearboxVoiceKind::Shift);
        if (made != nullptr) {
            made->parameters[0] = gear;
            made->parameters[1] = Clamp(level, 32767);
            made->parameters[2] = 4096;
            made->parameters[3] = Clamp(GatedSample(self), 65535);
            made->parameters[4] = 0;
            made->parameters[5] = quiet;
            Submit(self, GearboxVoiceKind::Shift, *made);
        }
        self.shiftVoice = made;
    });
}
void PlayGearboxAttributeShift(GearboxSoundRuntime& self) {
    if (!self.services->MasterEnabled()) return;
    const unsigned rpm = Raw(self.shifting->initialRpm);
    const int shaped = SampleWeight(self, rpm);
    const int level = Product(PackedGain(self, 2, 16), shaped);
    GearboxVoice* const made = self.services->AllocateVoice(GearboxVoiceKind::Attribute);
    if (made != nullptr) { SwitchParameters(self, *made, 1, level); Submit(self, GearboxVoiceKind::Attribute, *made); }
    self.attributeVoice = made;
}
void PlayGearboxDisengage(GearboxSoundRuntime& self, bool second) {
    if (!self.services->MasterEnabled()) return;
    const float level = second ? self.shifting->initialRpm : self.telemetry->rpm;
    if (level < 7000.f) return;
    const int shaped = SampleWeight(self, Raw(level));
    const int mixed = Product(PackedGain(self, second ? 1 : 2, second ? 16 : 0), shaped);
    const auto kind = second ? GearboxVoiceKind::SecondDisengage : GearboxVoiceKind::Disengage;
    GearboxVoice* const made = self.services->AllocateVoice(kind);
    if (made != nullptr) { SwitchParameters(self, *made, second ? 1 : 0, mixed); Submit(self, kind, *made); }
    (second ? self.secondDisengageVoice : self.disengageVoice) = made;
}
void BuildGearboxExtraVoice(GearboxSoundRuntime& self) {
    if (!self.services->MasterEnabled()) return;
    const unsigned rpm = Raw(self.shifting->initialRpm);
    const int shaped = SampleWeight(self, rpm);
    const int level = Product(PackedGain(self, 3, 0), shaped);
    GearboxVoice* const made = self.services->AllocateVoice(GearboxVoiceKind::Extra);
    if (made != nullptr) { SwitchParameters(self, *made, 0, level, true); Submit(self, GearboxVoiceKind::Extra, *made); }
    self.extraVoice = made;
}
void PlayGearboxWhine(GearboxSoundRuntime& self) {
    if (!self.services->MasterEnabled()) return;
    if (self.whineVoice == nullptr) {
        GearboxVoice* const made = self.services->AllocateVoice(GearboxVoiceKind::Whine);
        if (made != nullptr) {
            for (int& parameter : made->parameters) parameter = 0;
            made->parameters[6] = 25000; made->parameters[8] = 32767;
            Submit(self, GearboxVoiceKind::Whine, *made);
        }
        self.whineVoice = made;
        if (made != nullptr && made->inner != nullptr) self.services->ReadClaims(*made);
    }
    GearboxVoice* const voice = self.whineVoice;
    if (voice == nullptr) return;
    const int count = PackedGain(self, 4, 0);
    math::WithPrecision([&]<class Real> {
        using Wide = math::Calculation;
        const auto round = [](Wide value) { return math::RoundCalculation<Real>(value); };
        const float span = self.telemetry->whineSpan;
        const Wide ratio = span > 0 ? round(Wide(self.telemetry->rpm) / span) : 0;
        voice->parameters[2] = Clamp(math::IntegerConversion::ToInt32(math::IntegerCalculationProduct<Real>(count, ratio)), 32787);
    });
    voice->parameters[3] = Clamp(GatedSample(self), 65536);
    voice->parameters[1] = Clamp(math::IntegerConversion::ToInt32(self.telemetry->rpm), 10000);
    if (voice->inner != nullptr) self.services->Publish(GearboxVoiceKind::Whine, *voice);
}
void PlayGearboxBrake(GearboxSoundRuntime& self) {
    if (!self.services->MasterEnabled() || self.brakeVoice != nullptr) return;
    const int strength = PackedGain(self, 5, 0);
    const int quiet = self.telemetry->engineRunning == 0 ? 1 : 0;
    GearboxVoice* const made = self.services->AllocateVoice(GearboxVoiceKind::Brake);
    if (made != nullptr) {
        made->parameters[0] = 2; made->parameters[1] = Clamp(strength, 32767);
        made->parameters[2] = 4096; made->parameters[3] = Clamp(GatedSample(self), 65535);
        made->parameters[4] = 0; made->parameters[5] = quiet;
        Submit(self, GearboxVoiceKind::Brake, *made);
    }
    self.brakeVoice = made;
    if (made != nullptr && made->inner != nullptr) self.services->ReadClaims(*made);
}
void UpdateGearboxSound(GearboxSoundRuntime& self) {
    Retire(self, self.extraVoice); Retire(self, self.attributeVoice);
    Retire(self, self.disengageVoice); Retire(self, self.secondDisengageVoice);
    if (self.shifting->expired != 0) PlayGearboxShift(self);
    if (self.shifting->upStarted != 0) PlayGearboxDisengage(self, false);
    if (self.shifting->engaged != 0) PlayGearboxDisengage(self, true);
    if (self.shifting->unk_2f != 0) PlayGearboxAttributeShift(self);
    if (self.shifting->unk_30 != 0) BuildGearboxExtraVoice(self);
    if (self.shifting->neutral != 0) PlayGearboxWhine(self); else Release(self, self.whineVoice);
    if (self.shifting->throttleRaised != 0) PlayGearboxBrake(self); else Release(self, self.brakeVoice);
}
void PublishGearboxLimit(GearboxSoundRuntime& self) { self.output[7] = ShiftSoundLimit(self.shifting->state); }
void SilenceGearboxVoices(GearboxSoundRuntime& self) {
    if (!self.services->Paused()) return;
    Silence(self, GearboxVoiceKind::Extra, self.extraVoice, 3);
    Silence(self, GearboxVoiceKind::Attribute, self.attributeVoice, 3);
    Silence(self, GearboxVoiceKind::Shift, self.shiftVoice, 1);
    Silence(self, GearboxVoiceKind::Brake, self.brakeVoice, 1);
    Silence(self, GearboxVoiceKind::Disengage, self.disengageVoice, 3);
    Silence(self, GearboxVoiceKind::SecondDisengage, self.secondDisengageVoice, 3);
    Silence(self, GearboxVoiceKind::Whine, self.whineVoice, 2);
}
void ReleaseGearboxVoices(GearboxSoundRuntime& self) {
    Release(self, self.extraVoice); Release(self, self.attributeVoice); Release(self, self.shiftVoice);
    Release(self, self.brakeVoice); Release(self, self.disengageVoice);
    Release(self, self.secondDisengageVoice); Release(self, self.whineVoice);
}
}
