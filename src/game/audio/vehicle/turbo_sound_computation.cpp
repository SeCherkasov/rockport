#include "game/audio/vehicle/turbo_sound_computation.h"
#include "game/audio/curves/gain_curve_tables.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
namespace nfs::math { unsigned RandomBelow_45d9a0(unsigned, unsigned*); }
namespace nfs::audio {
namespace {
int Clamp(int value, int maximum) { return value < 0 ? 0 : value > maximum ? maximum : value; }
int Fixed(int a, int b) { return std::bit_cast<int>(unsigned(a) * unsigned(b)) >> 15; }
int Volume(TurboSoundRuntime& self, const unsigned* packed) {
    if (packed == nullptr) return 0;
    const bool gate = self.services->VolumeGate();
    const unsigned word = packed[0];
    return gate ? int(word & 65535) : 0;
}
void Post(TurboSoundRuntime& self, TurboVoice* voice) {
    if (voice->inner != nullptr) self.services->Publish(*voice);
}
}
unsigned TurboSoundDone(TurboSoundRuntime& self) {
    TurboVoice* const voice = self.blowoffVoice;
    if (voice == nullptr) return 1;
    if (voice->inner != nullptr && self.services->ReadClaims(*voice) == 1) return 1;
    return self.fade.value == 0 ? 1 : 0;
}
void DriveTurboSound(TurboSoundRuntime& self, unsigned stepBits) {
    if (self.blowoffVoice == nullptr) return;
    self.fade.Advance(stepBits);
    if (self.services->Telemetry().boost > self.boostThreshold &&
        std::bit_cast<unsigned>(self.fade.value) == 0x3f800000u && self.services->Telemetry().blowoffState == 0)
        self.fade.Initialize(0x3f800000, 0, 150, 0);
    if (TurboSoundDone(self) == 0) return;
    if (self.blowoffVoice != nullptr) {
        self.services->ReleaseVoice(self.blowoffVoice);
        self.blowoffVoice = nullptr;
        *self.blowoffCount -= 1u;
    }
}
int PlayTurboBlowoff(TurboSoundRuntime& self, volatile unsigned& ownerCell) {
    if (self.enabled == 0 || self.services->SoundGate() != 1 || self.blowoffVoice != nullptr) return 0;
    return math::WithPrecision([&]<class Real> {
        using Wide = math::Calculation;
        const auto r = [](Wide v) { return math::RoundCalculation<Real>(v); };
        self.variant = 1;
        if (self.fraction > .75f) self.variant = math::RandomBelow_45d9a0(2, self.randomSeed) + 2u;
        const unsigned word = self.variant == 1 ? self.services->Settings().softLevel : self.services->Settings().strongLevel;
        const int signedWord = std::bit_cast<int>(word);
        Wide count = signedWord;
        if (signedWord < 0) count = r(count + 4294967296.0);
        self.blowoffLevel = math::IntegerConversion::ToInt32(signedWord < 0 ? r(count * self.fraction)
            : math::IntegerFloatProduct<Real>(signedWord, self.fraction));
        const int clock = math::IntegerConversion::ToInt32(self.services->Telemetry().clock);
        const unsigned owner = ownerCell;
        const int rate = math::IntegerConversion::ToInt32(r(Wide(self.fraction) * 1024.0f));
        const int parameters[6]{std::bit_cast<int>(self.variant), 0, rate, 0, std::bit_cast<int>(owner), clock};
        self.blowoffVoice = self.services->CreateVoice(TurboVoiceKind::Blowoff, parameters);
        *self.blowoffCount += 1u;
        unsigned held = 0;
        if (self.blowoffVoice != nullptr) {
            ownerCell = 0;
            if (self.blowoffVoice->inner != nullptr) ownerCell = self.services->ReadClaims(*self.blowoffVoice);
            held = ownerCell;
        }
        self.voiceToken = static_cast<unsigned short>(held);
        self.sourceStamp = self.services->Telemetry().stamp;
        self.fade.Initialize(0x3f800000, 0x3f800000, 1, 0);
        return 0;
    });
}
int StartTurboLoop(TurboSoundRuntime& self, const unsigned (&arguments)[5]) {
    if (self.services->SoundGate() != 1) return 0;
    const unsigned* const packed = self.services->PackedParameters();
    const int high = packed != nullptr ? int((packed[0] >> 16) & 32767) : 0;
    const int level = Fixed(high, std::bit_cast<int>(arguments[1]));
    const int volume = Volume(self, self.services->PackedParameters());
    const int clock = math::IntegerConversion::ToInt32(self.services->Telemetry().clock);
    const int parameters[6]{std::bit_cast<int>(arguments[0]), level, std::bit_cast<int>(arguments[2]),
        volume, std::bit_cast<int>(arguments[4]), clock};
    self.loopVoice = self.services->CreateVoice(TurboVoiceKind::Loop, parameters);
    *self.loopCount += 1u;
    return 0;
}
int UpdateTurboSpool(TurboSoundRuntime& self, const volatile float& stepCell) {
    return math::WithPrecision([&]<class Real> {
        using Wide = math::Calculation;
        const auto r = [](Wide v) { return math::RoundCalculation<Real>(v); };
        const auto f = [](Wide v) { return math::StoreCalculation32(v); };
        if (!self.services->Paused()) {
            if (self.boost > .01f) self.meter = f(r(Wide(self.boost) + self.meter));
            else self.meter = f(r(Wide(self.meter) - self.services->Settings().drain));
        }
        volatile Wide meter = self.meter;
        const float ceiling = self.services->Settings().capacity;
        if (!(meter > 0)) meter = 0;
        if (ceiling < meter) meter = ceiling;
        self.meter = f(meter);
        const int clock = math::IntegerConversion::ToInt32(self.services->Telemetry().clock);
        const int elapsed = std::bit_cast<int>(unsigned(clock) - 1000u);
        const Wide seconds = math::IntegerFloatProduct<Real>(elapsed, .01f);
        const float storedSeconds = f(seconds);
        float fraction;
        if (!(seconds > 0)) fraction = 0;
        else if (1 < storedSeconds) fraction = 1;
        else fraction = storedSeconds;
        volatile float storedFraction = fraction;
        const float factor = f(r(r(Wide(storedFraction) * .6f) + .4f));
        const float allowed = f(r(Wide(factor) * self.services->Settings().capacity));
        if (!(meter > 0)) meter = 0;
        if (allowed < meter) meter = allowed;
        self.meter = f(meter);
        const Wide wideAllowed = r(Wide(factor) * self.services->Settings().capacity);
        bool started = false;
        if (meter == wideAllowed && self.flourishing == 0) {
            self.flourishing = 1;
            cPathLine::ClearStages(&self.stages);
            cPathLine::AddStage(&self.stages, 0, 0, 1000, 0);
            cPathLine::AddStage(&self.stages, 0, std::bit_cast<float>(0x4399999a), 2000, 0);
            started = true;
        }
        if (!started && !(meter == self.services->Settings().capacity) && self.flourishing != 0) self.flourishing = 0;
        self.fraction = f(r(Wide(self.meter) / self.services->Settings().capacity));
        self.reward = self.services->Settings().reward;
        if (self.flourishing != 0) {
            cPathLine::Update(&self.stages, stepCell);
            const int row = math::IntegerConversion::ToInt32(std::bit_cast<float>(self.stages.field_74));
            const unsigned sample = unsigned(gainCurveStorage.ShapeWord(row).value_or(0));
            self.reward = std::bit_cast<int>(sample * unsigned(self.reward)) >> 15;
        }
        return 0;
    });
}
void UpdateTurboSound(TurboSoundRuntime& self, const volatile float& stepCell) {
    if (self.enabled == 0) return;
    math::WithPrecision([&]<class Real> {
        if (self.services->Telemetry().engineBoost > self.boostThreshold)
            self.boost = math::StoreCalculation32(math::RoundCalculation<Real>(self.services->Telemetry().engineBoost * .01f));
        else self.boost = 0;
    });
    const float step = stepCell;
    DriveTurboSound(self, std::bit_cast<unsigned>(step));
    volatile float outgoing = step;
    UpdateTurboSpool(self, outgoing);
    switch (self.state) {
    case 0: if (self.services->Telemetry().engineBoost > self.boostThreshold) self.state = 1; break;
    case 1:
        if (self.services->Telemetry().engineBoost < self.boostThreshold) {
            self.state = 2;
            volatile unsigned owner = self.services->Telemetry().owner;
            PlayTurboBlowoff(self, owner);
            self.meter = 0;
            volatile float nextStep = step;
            UpdateTurboSpool(self, nextStep);
        }
        break;
    case 2: if (TurboSoundDone(self) != 0) self.state = 0; break;
    }
}
void PublishTurboSoundLevels(TurboSoundRuntime& self) {
    math::WithPrecision([&]<class Real> {
        using Wide = math::Calculation;
        if (self.blowoffVoice != nullptr) {
            const unsigned* const packed = self.services->PackedParameters();
            const int level = packed != nullptr ? int(self.variant == 1 ? packed[1] & 32767 : (packed[1] >> 16) & 32767) : 0;
            const int volume = Volume(self, packed);
            const int scaled = Fixed(self.blowoffLevel, level);
            const int amount = math::IntegerConversion::ToInt32(math::IntegerFloatProduct<Real>(scaled, self.fade.value));
            self.blowoffVoice->parameters[3] = Clamp(volume, 65535);
            self.blowoffVoice->parameters[1] = Clamp(amount, 32767);
            Post(self, self.blowoffVoice);
        }
        if (self.loopVoice == nullptr) return;
        const unsigned* const packed = self.services->PackedParameters();
        const int volume = Volume(self, packed);
        const int level = packed != nullptr ? int((packed[0] >> 16) & 32767) : 0;
        self.loopVoice->parameters[1] = Clamp(Fixed(self.reward, level), 32767);
        const int firstRate = math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(Wide(self.fraction) * 1024.0f));
        self.loopVoice->parameters[2] = Clamp(firstRate, 1024);
        self.loopVoice->parameters[3] = Clamp(volume, 65535);
        const int secondRate = math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(Wide(self.services->Telemetry().rate) * 10.24f));
        self.loopVoice->parameters[4] = Clamp(secondRate, 1024);
        self.loopVoice->parameters[5] = Clamp(math::IntegerConversion::ToInt32(self.services->Telemetry().clock), 10000);
        Post(self, self.loopVoice);
    });
}
void ReleaseTurboSoundVoices(TurboSoundRuntime& self) {
    if (self.blowoffVoice != nullptr) { self.services->ReleaseVoice(self.blowoffVoice); self.blowoffVoice = nullptr; *self.blowoffCount -= 1u; }
    if (self.loopVoice != nullptr) { self.services->ReleaseVoice(self.loopVoice); self.loopVoice = nullptr; *self.loopCount -= 1u; }
}
}
