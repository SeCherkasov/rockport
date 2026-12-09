#include "game/audio/controllers/engine_sound_computation.h"
#include "game/audio/curves/gain_curve.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/sine.h"
#include <bit>
namespace nfs::math {
unsigned RandomBelow_45d9a0(unsigned, unsigned*);
Calculation RandomScaledFrom_45d9e0(float, unsigned*);
}
namespace nfs::audio {
int Lookup_4e4120(int);
namespace {
using Wide = math::Calculation;
template<class Real> Wide Round(Wide value) { return math::RoundCalculation<Real>(value); }
int Period(int value) { return value <= 1 ? 1 : value > 10000 ? 10000 : value; }
template<class Real> void Oscillator(const volatile unsigned& word, int period, int depth,
                                     unsigned short& phase, float& value) {
    const auto duration = math::IntegerFloatProduct<Real>(period, .001f);
    const auto turns = Round<Real>(Round<Real>(Wide(std::bit_cast<float>(unsigned(word))) / duration) * -65535.0f);
    const int step = math::IntegerConversion::ToInt32(turns);
    const unsigned short moved = static_cast<unsigned short>(phase - static_cast<unsigned short>(step));
    const unsigned angle = unsigned(moved) % 65535u;
    phase = static_cast<unsigned short>(angle);
    value = math::StoreCalculation32(math::IntegerCalculationProduct<Real>(
        depth, math::SineOfPackedAngle(static_cast<unsigned short>(angle))));
}
}
void UpdateEngineSoundOscillators(EngineSoundRuntime& self, const volatile unsigned& elapsedWord) {
    math::WithPrecision([&]<class Real> {
        auto* const block = self.settings;
        int rpmPeriod = 0, rpmDepth = 0, torquePeriod = 0, torqueDepth = 0, filterPeriod = 0, filterDepth = 0;
        if (block != nullptr && block->mode != 0) {
            rpmPeriod = block->rpmPeriod; rpmDepth = block->rpmDepth;
            torquePeriod = block->torquePeriod; torqueDepth = block->torqueDepth;
            filterPeriod = block->filterPeriod; filterDepth = block->filterDepth;
        } else {
            self.filterLfo = 0; self.filterPhase = 0x4097;
            self.rpmLfo = 0; self.rpmPhase = 0x4097;
            self.torqueLfo = 0; self.torquePhase = 0x4097;
        }
        rpmPeriod = Period(rpmPeriod); torquePeriod = Period(torquePeriod); filterPeriod = Period(filterPeriod);
        if (rpmDepth) Oscillator<Real>(elapsedWord, rpmPeriod, rpmDepth, self.rpmPhase, self.rpmLfo);
        if (torqueDepth) Oscillator<Real>(elapsedWord, torquePeriod, torqueDepth, self.torquePhase, self.torqueLfo);
        if (filterDepth) Oscillator<Real>(elapsedWord, filterPeriod, filterDepth, self.filterPhase, self.filterLfo);
    });
}
void UpdateEngineSoundCompression(EngineSoundRuntime& self, const volatile unsigned& elapsedWord) {
    const unsigned held = elapsedWord;
    self.measures[1] = 0;
    cPathLine::Update(&self.compression, std::bit_cast<float>(held));
    if (self.compressionPending == 0) return;
    const unsigned duration = math::RandomBelow_45d9a0(100, self.randomSeed) + 25;
    const float level = math::WithPrecision([&]<class Real> {
        return math::StoreCalculation32(Round<Real>(
            math::RandomScaledFrom_45d9e0(100, self.randomSeed) + 25.0f));
    });
    cPathLine::ClearStages(&self.compression);
    cPathLine::AddStage(&self.compression, 0, level, std::bit_cast<int>(duration), 5);
    cPathLine::AddStage(&self.compression, level, 0, std::bit_cast<int>(duration), 5);
    self.compressionPending = 0;
    self.measures[1] = 0x7fff;
}
void UpdateEngineSoundFilter(EngineSoundRuntime& self) {
    math::WithPrecision([&]<class Real> {
        const auto scaled = math::IntegerFloatProduct<Real>(self.services->FilterRate(), .01f);
        const auto wide = Round<Real>(Round<Real>(scaled - 6.5f) * std::bit_cast<float>(0x3cba2e8cu));
        const float saved = math::StoreCalculation32(wide);
        const float fraction = !(wide > 0) ? 0 : saved > 1 ? 1 : saved;
        const int index = math::IntegerConversion::ToInt32(Round<Real>(Wide(fraction) * 32766.0f));
        const int sampled = Lookup_4e4120(SampleGainCurve(6, index, 1));
        const auto normalized = math::IntegerFloatProduct<Real>(sampled, std::bit_cast<float>(0x38000100u));
        const auto level = Round<Real>(Round<Real>(normalized * std::bit_cast<float>(0x46b5d600u)) + 725.0f);
        const int result = math::IntegerConversion::ToInt32(level);
        self.filter = result <= 0 ? 0 : result > 0x7fff ? 0x7fff : result;
    });
}
void UpdateEngineSoundRedline(EngineSoundRuntime& self, const volatile unsigned& elapsedWord) {
    math::WithPrecision([&]<class Real> {
        const unsigned char engaged = self.redlining;
        self.previousRedlining = engaged;
        if (self.vehicle->ownerKind == 3) return;
        if (engaged == 0) {
            const bool ready = self.settings->mode == 0 && int(self.vehicle->sound->surface) != self.vehicle->previousSurface;
            if (ready && self.rpm > std::bit_cast<float>(0x46192000u)) {
                self.redlining = 1;
                auto& curve = *self.redlineCurve;
                curve.input = math::StoreCalculation32(Wide(std::bit_cast<int>(self.vehicle->sound->surface)));
                curve.Recalculate();
                const float answer = curve.value;
                const int rpmDuration = math::IntegerConversion::ToInt32(Round<Real>(
                    Round<Real>(Wide(answer) * self.rpmEnvelope.value) * 450.0f));
                self.rpmEnvelope.Initialize(std::bit_cast<unsigned>(self.rpmEnvelope.value), 0x3e199998u, rpmDuration, 0);
                const int torqueDuration = math::IntegerConversion::ToInt32(Round<Real>(
                    Round<Real>(Round<Real>(Wide(1) - self.torqueEnvelope.value) * answer) * 120.0f));
                self.torqueEnvelope.Initialize(std::bit_cast<unsigned>(self.torqueEnvelope.value), 0x3f59999au, torqueDuration, 0);
                self.risingRpm = 1;
                self.rpmSlew = 0;
            }
        } else {
            const bool falling = self.rpm < std::bit_cast<float>(0x46192000u);
            if ((falling || self.settings->mode != 0) && self.redlining != 0) {
                self.redlining = 0;
                const int rpmDuration = math::IntegerConversion::ToInt32(Round<Real>(
                    Round<Real>(Wide(1) - self.rpmEnvelope.value) * 50.0f));
                self.rpmEnvelope.Initialize(std::bit_cast<unsigned>(self.rpmEnvelope.value), 0x3f800000u, rpmDuration, 0);
                const int torqueDuration = math::IntegerConversion::ToInt32(Round<Real>(Wide(self.torqueEnvelope.value) * 50.0f));
                self.torqueEnvelope.Initialize(std::bit_cast<unsigned>(self.torqueEnvelope.value), 0, torqueDuration, 0);
            }
        }
        const unsigned held = elapsedWord;
        self.rpmEnvelope.Advance(held);
        self.torqueEnvelope.Advance(held);
    });
}
}
