#include "game/audio/vehicle/skid_sound_computation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
namespace nfs::audio {
namespace {
int Clamp(int value, int low, int high) { return value < low ? low : value > high ? high : value; }
int Signed(unsigned value) { return std::bit_cast<int>(value); }
int& Parameter(SkidRecord* record, unsigned offset) { return record->parameters[offset / 4 - 1]; }
int ShiftedMagnitude(int first, int second) {
    unsigned a = unsigned(first), b = unsigned(second);
    if (first < 0) a = 0u - a;
    if (second < 0) b = 0u - b;
    const unsigned selected = Signed(b) > Signed(a) ? b : a;
    return Clamp(Signed(selected << 5), 0, 0x7fff);
}
int Slew(int value, int previous, unsigned amount) {
    const int high = Signed(unsigned(previous) + amount);
    if (value > high) return high;
    const int low = Signed(unsigned(previous) - amount);
    return value < low ? low : value;
}
}
// 0x004ed9b0: packed controls, two surface resources and live wheel telemetry
// become the actual voice parameters, then reach the voice publication sink.
void UpdateSkidSound(SkidSoundRuntime& self) {
    if (self.enabled == 0 || self.record == nullptr) return;
    math::WithPrecision([&]<class Real> {
        auto& services = *self.services;
        const auto word = [&](unsigned index) {
            const unsigned* const levels = services.Levels();
            return levels != nullptr ? levels[index] : 0u;
        };
        Parameter(self.record, 4) = Clamp((word(2) >> 16) & 0x7fff, 0, 0x7fff);
        Parameter(self.record, 8) = Clamp((word(3) >> 16) & 0x7fff, 0, 0x7fff);
        Parameter(self.record, 0xc) = Clamp(word(3) & 0x7fff, 0, 0x7fff);
        Parameter(self.record, 0x58) = Clamp((word(4) >> 16) & 0x7fff, 0, 0x7fff);
        const auto* levels = services.Levels();
        const int pitch = levels != nullptr ? PitchMultiplier(levels[4] & 0xffff, self.pitchTables) : 0;
        Parameter(self.record, 0x18) = Clamp(pitch, -0x4000, 0x4000);
        levels = services.Levels();
        int volume = 0;
        if (levels != nullptr) {
            const unsigned raw = levels[0];
            if (services.VolumeGate()) volume = int(raw >> 16);
        }
        Parameter(self.record, 0x10) = Clamp(volume, 0, 0xffff);
        const unsigned* first = services.SurfaceAttribute(0);
        const unsigned* second = services.SurfaceAttribute(1);
        // Both lookups precede either payload read, including fallback lookup.
        const unsigned a = *first, b = *second;
        Parameter(self.record, 0x30) = Clamp(Signed(b > a ? b : a), 0, 5);
        Parameter(self.record, 0x20) = Clamp(math::IntegerConversion::ToInt32(
            PhysicsSoundVelocityMph(services.Telemetry().motion)), 0, 1000);
        Parameter(self.record, 0x28) = Clamp(math::IntegerConversion::ToInt32FromFloat(
            services.Telemetry().wheelFront), 0, 0x3ff);
        Parameter(self.record, 0x2c) = Clamp(math::IntegerConversion::ToInt32FromFloat(
            services.Telemetry().wheelRear), 0, 0x3ff);
        const auto& settings = services.Settings();
        const bool enabled = settings.firstEnabled != 0 || settings.secondEnabled != 0;
        for (unsigned i = 0; i < 6; ++i) {
            int value = 0;
            if (enabled) {
                const auto& live = services.Settings();
                const auto sum = math::RoundCalculation<Real>(
                    math::Calculation(live.pairs[i][0]) + live.pairs[i][1]);
                value = math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(sum * .5f));
            }
            Parameter(self.record, 0x34 + 4 * i) = Clamp(value, i == 2 || i == 5 ? 0 : -0x3ff, 0x3ff);
        }
        if (self.record->inner != nullptr) services.Publish(*self.record);
    });
}
void PublishSkidSound(SkidSoundRuntime& self) {
    if (self.record == nullptr) return;
    const int first = ShiftedMagnitude(Parameter(self.record, 0x40), Parameter(self.record, 0x34));
    self.outputs->front = first;
    self.outputs->frontCopy = first;
    const int second = ShiftedMagnitude(Parameter(self.record, 0x44), Parameter(self.record, 0x38));
    self.outputs->rear = Slew(second, self.outputs->rear, 500);
    self.outputs->combined = Slew(first > second ? first : second, self.outputs->combined, 3000);
}
}
