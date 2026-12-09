#include "game/audio/vehicle/traffic_woosh_computation.h"
#include "game/math/native_transcendentals.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
namespace nfs::audio {
namespace {
void Describe(unsigned kind, int& first, int& span, int& count) {
    switch (kind) {
        case 1: first=57; span=3; count=6; break;
        case 2: first=9; span=3; count=6; break;
        case 3: first=33; span=2; count=6; break;
        case 4: first=75; span=3; count=3; break;
        case 5: case 7: first=84; span=2; count=3; break;
        case 8: case 9: first=45; span=2; count=6; break;
        case 11: first=27; span=2; count=3; break;
        case 12: first=21; span=1; count=6; break;
        default: first=0; span=3; count=3; break;
    }
}
float Cap(float left, float right, float maximum) { const float high = left > right ? left : right; return maximum < high ? maximum : high; }
}
math::Calculation TrafficWooshRelativeSpeed(TrafficWooshRuntime& self) {
    const float* const other = self.services->ClosestVelocity(self.telemetry->position);
    if (other == nullptr) return 0;
    return math::WithPrecision([&]<class Real> {
        using Wide = math::Calculation;
        const auto r = [](Wide value) { return math::RoundCalculation<Real>(value); };
        const float across = math::StoreCalculation32(r(Wide(other[0]) - self.telemetry->velocity[0]));
        const float along = math::StoreCalculation32(r(Wide(other[1]) - self.telemetry->velocity[1]));
        return r(::nfs::SquareRoot(r(r(Wide(along)*along) + r(Wide(across)*across))));
    });
}
void PlayTrafficWooshSelected(TrafficWooshRuntime& self, void* stitch, int index) {
    self.wrapper = self.services->Create(stitch);
    const unsigned packet[6]{unsigned(index), 0, 0, 0, 0, 0};
    self.services->Play(*self.wrapper, packet);
}
void TryStartTrafficWoosh(TrafficWooshRuntime& self) {
    if (!self.telemetry->enabled || self.wrapper != nullptr || !self.telemetry->eligible) return;
    if (!self.services->Nearby(self.telemetry->position, 10.f)) return;
    const math::Calculation speed = TrafficWooshRelativeSpeed(self);
    const float narrow = math::StoreCalculation32(speed);
    if (!(speed > 10)) return;
    math::WithPrecision([&]<class Real> {
        using Wide = math::Calculation;
        const auto r = [](Wide value) { return math::RoundCalculation<Real>(value); };
        if (r(Wide(self.lastStart) + 3.f) > self.telemetry->clock) return;
        const float low = math::StoreCalculation32(r(r(Wide(narrow) - 10.f) * .02f));
        const float first = Cap(low, 0, 1);
        const float second = Cap(first, 0, std::bit_cast<float>(0x3f7d70a4u));
        const float volume = Cap(math::StoreCalculation32(r(Wide(second) * 127.f)), 0, 127);
        int start, span, count;
        Describe(self.services->EffectKind(), start, span, count);
        const int remainder = *self.counter % count;
        const Wide scaled = math::IntegerFloatProduct<Real>(span, volume);
        const int step = math::IntegerConversion::ToInt32(r(scaled * -.0078125f));
        const unsigned index = unsigned(remainder) - unsigned(step)*unsigned(count) + unsigned(start);
        *self.counter = remainder + 1;
        void* const stitch = self.services->Fetch(1, index);
        PlayTrafficWooshSelected(self, stitch, std::bit_cast<int>(index));
        __builtin_memcpy(&self.lastStart, &self.telemetry->clock, 4);
        self.levels[3] = 32767;
    });
}
void PublishTrafficWooshParameters(TrafficWooshRuntime& self, StitchEffectVoice* held) {
    const unsigned* const packed = self.packedParameters;
    unsigned packet[6]{0, 32767, 4096, 0, 0, 0};
    if (packed != nullptr) {
        const unsigned word = *static_cast<const volatile unsigned*>(packed);
        if (self.services->VolumeEnabled()) packet[3] = word & 0xffff;
        packet[1] = (packed[1] >> 16) & 0x7fff;
        packet[2] = packed[2] & 0x7fff;
    } else packet[1] = packet[2] = 0;
    self.services->Publish(*held, packet);
}
void UpdateTrafficWoosh(TrafficWooshRuntime& self) {
    self.levels[3] = 0;
    StitchEffectVoice* const held = self.wrapper;
    if (held == nullptr) return;
    PublishTrafficWooshParameters(self, held);
    const bool fast = TrafficWooshRelativeSpeed(self) > 10;
    StitchEffectVoice* current = self.wrapper;
    if (fast && current->active) { if (!self.services->Paused()) return; current = self.wrapper; }
    if (current != nullptr) self.services->Release(current);
    self.wrapper = nullptr;
}
}
