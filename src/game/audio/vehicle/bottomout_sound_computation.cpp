#include "game/audio/vehicle/bottomout_sound_computation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <algorithm>
#include <bit>
namespace nfs::audio {
namespace {
using Wide = math::Calculation;
unsigned Spatial(BottomOutRuntime& self, const unsigned* packed, bool high) {
    if (packed == nullptr) return 0;
    const bool gate = self.services->VolumeEnabled();
    const unsigned word = *static_cast<const volatile unsigned*>(packed);
    return gate ? (high ? word >> 16 : word) & 0xffff : 0;
}
void Release(BottomOutRuntime& self, StitchEffectVoice*& slot) {
    if (slot != nullptr) self.services->Release(slot);
    slot = nullptr;
}
int Occupied(const BottomOutTelemetry& car) { int count = 0; for (bool value : car.grounded) count += value; return count; }
}
void LandBottomOutSound(BottomOutRuntime& self, const volatile float& strengthCell, unsigned char marker) {
    int slot = -1;
    if (self.transient[0] == nullptr) slot = 0;
    if (self.transient[1] == nullptr) slot = 1;
    if (self.transient[2] == nullptr) slot = 2; else if (slot == -1) return;
    math::WithPrecision([&]<class Real> {
        const float initial = strengthCell;
        Wide strength = initial > 0 ? Wide(strengthCell) : 0;
        if (initial > 0 && 127.f < strengthCell) strength = 127;
        int& counter = self.counters[marker != 0 ? 1 : 0];
        const int remainder = counter % 4;
        const float scale = marker != 0 ? -.0078125f : -.03125f;
        const unsigned step = unsigned(math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(strength * scale)));
        const unsigned index = unsigned(remainder) - (step << 2) + (marker != 0 ? 0x5d : 0x51);
        counter = remainder + 1;
        void* const stitch = self.services->Fetch(0, index);
        self.transient[slot] = self.services->Create(stitch);
        const unsigned packet[6]{};
        self.services->Play(*self.transient[slot], packet);
        volatile Wide fresh = strengthCell;
        self.strengths[slot] = math::StoreCalculation32(fresh);
        const float reading = strengthCell;
        self.levels[1] = 32767;
        self.levels[3] = unsigned(math::IntegerConversion::ToInt32(reading)) << 8;
    });
}
void StartBottomOutSound(BottomOutRuntime& self, unsigned level) {
    if (self.single != nullptr) return;
    math::WithPrecision([&]<class Real> {
        const int signedLevel = std::bit_cast<int>(level);
        const Wide original = signedLevel < 0 ? math::RoundCalculation<Real>(Wide(signedLevel) + 4294967296.0) : Wide(signedLevel);
        const float rounded = math::StoreCalculation32(original);
        const Wide strength = original > 0 ? std::min(rounded, 127.f) : 0;
        const int remainder = self.counters[2] % 4;
        const unsigned step = unsigned(math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(strength * -.03125f)));
        const unsigned index = unsigned(remainder) - (step << 2) + 0x51;
        self.counters[2] = remainder + 1;
        void* const stitch = self.services->Fetch(0, index);
        self.single = self.services->Create(stitch);
        const unsigned packet[6]{};
        self.services->Play(*self.single, packet);
        self.levels[2] = 32767;
    });
}
void UpdateBottomOutSound(BottomOutRuntime& self, const volatile unsigned& elapsedCell) {
    if (self.telemetry == nullptr) return;
    auto& car = *self.telemetry;
    const bool first = car.grounded[0];
    bool ab = false, bc = false, cd = false, da = false;
    if (first) { if (!car.grounded[1]) goto testCD; ab = true; }
    if (car.grounded[1]) { if (!car.grounded[2]) goto testDA; bc = true; }
 testCD:
    if (car.grounded[2]) { if (!car.grounded[3]) goto pairsReady; cd = true; }
 testDA:
    if (car.grounded[3] && first) da = true;
 pairsReady:
    if (!car.special && car.requested != 0) {
        const unsigned level = car.requestedLevel;
        car.requested = 0;
        StartBottomOutSound(self, level);
    }
    math::WithPrecision([&]<class Real> {
        const auto r = [](Wide value) { return math::RoundCalculation<Real>(value); };
        if (self.latch == 0) {
            const Wide spread = r(r(r(Wide(car.orientation[1]) + car.orientation[0]) * 0.f) + car.orientation[2]);
            if (spread < .8f && Occupied(car) < 1) self.latch = 1;
        }
        const bool leading = car.grounded[0] && car.grounded[1] && self.timers[0] > .12f && self.flags[0] == 0;
        const bool trailing = car.grounded[2] && car.grounded[3] && self.timers[1] > .12f && self.flags[1] == 0;
        bool report = false;
        unsigned char marker = 0;
        if (leading || (trailing && self.latch == 0)) {
            report = true;
            if ((leading && self.timers[0] > .7f) || (trailing && self.timers[1] > .7f)) marker = 1;
        }
        if (self.latch != 0 && ((ab && self.flags[0] == 0) || (cd && self.flags[1] == 0) ||
                               (bc && self.flags[2] == 0) || (da && self.flags[3] == 0))) { marker = 1; report = true; }
        if (report) {
            Wide strength = 127;
            if (!car.special) {
                volatile float accumulator = 0;
                for (unsigned i = 0; i < 4; ++i) {
                    const auto& compression = leading ? car.frontCompression : car.rearCompression;
                    const float asked = math::StoreCalculation32(r(Wide(compression[0]) + compression[1]));
                    const Wide sample = self.curve->Sample(std::bit_cast<unsigned>(asked));
                    accumulator = math::StoreCalculation32(r(sample + accumulator));
                }
                strength = r(Wide(accumulator) * 63.5f);
            }
            const float rounded = math::StoreCalculation32(strength);
            LandBottomOutSound(self, rounded, marker);
        }
        if (Occupied(car) == 1 && self.latch != 0) self.latch = 0;
        constexpr unsigned pairs[4][2]{{0, 1}, {2, 3}, {1, 2}, {0, 3}};
        for (unsigned i = 0; i < 4; ++i) {
            if (car.grounded[pairs[i][0]] && car.grounded[pairs[i][1]]) { self.flags[i] = 1; self.timers[i] = 0; }
            else {
                const unsigned step = elapsedCell;
                const float elapsed = std::bit_cast<float>(step);
                self.flags[i] = 0;
                self.timers[i] = math::StoreCalculation32(r(Wide(elapsed) + self.timers[i]));
            }
        }
    });
}
void PublishBottomOutSound(BottomOutRuntime& self) {
    self.levels[2] = 0; self.levels[1] = 0;
    for (unsigned i = 0; i < 5; ++i) {
        StitchEffectVoice*& slot = i == 0 ? self.single : i == 1 ? self.auxiliary : self.transient[i - 2];
        StitchEffectVoice* const held = slot;
        if (held == nullptr) continue;
        const unsigned* const packed = self.packedParameters;
        unsigned packet[6]{0, 32767, 4096, 0, 0, 0};
        packet[3] = Spatial(self, packed, i == 0);
        unsigned volume = packed == nullptr ? 0 : (packed[i == 1 ? 1 : 0] >> 16) & 0x7fff;
        if (i >= 2) {
            int step = math::IntegerConversion::ToInt32(self.strengths[i - 2]) >> 5;
            step = std::clamp(step, 0, 3);
            constexpr unsigned gains[]{13000, 15000, 24000, 32767};
            volume = unsigned(std::bit_cast<int>(gains[step] * volume) >> 15);
        }
        packet[1] = volume;
        self.services->Publish(*(i < 2 ? held : slot), packet);
        if (!slot->active || (i >= 2 && self.services->Paused())) Release(self, slot);
    }
}
}
