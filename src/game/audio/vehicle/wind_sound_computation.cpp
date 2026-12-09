#include "game/time/ticker_span.h"
#include "game/audio/vehicle/wind_sound_computation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/sine.h"
#include <bit>
#include <cmath>
#include <utility>
#if !defined(__x86_64__)
#include "core/x87.h"
#endif
namespace nfs::audio {
void UpdateWindSound(WindSoundRuntime& self) {
    if (self.enabled == 0) return;
    math::WithPrecision([&]<class Real> {
        using Wide = math::Calculation;
        const auto r = [](Wide v) { return math::RoundCalculation<Real>(v); };
        const auto f = [](Wide v) { return math::StoreCalculation32(v); };
        const unsigned now = self.services->ReadClock();
        const float scale = self.services->TickerScale();
        Wide elapsed;
        if (scale == 0) { self.services->InitializeTicker(60000); elapsed = 0; }
        else elapsed = time::ScaledTickerSpan<Real>(self.stamp, now, scale);
        self.elapsed = f(elapsed);
        self.stamp = self.services->ReadClock();
        if (!self.services->CameraPresent()) return;
        auto& telemetry = self.services->Telemetry();
        const float upward = telemetry.velocity[2], across = telemetry.velocity[1], ahead = telemetry.velocity[0];
        const Wide squared = r(r(r(Wide(ahead) * ahead) + r(Wide(across) * across)) + r(Wide(upward) * upward));
#if defined(__x86_64__)
        volatile Wide reach = r(std::sqrt(squared));
#else
        volatile Wide reach = SquareRoot(squared);
#endif
        if (reach < 2) reach = 2;
        else if (reach > 40) reach = std::bit_cast<float>(0x421fcccd);
        const Wide share = r(reach * .025f);
        self.distance = math::IntegerConversion::ToInt32(r(1040.0f * share));
        const int offset = math::IntegerConversion::ToInt32(r(-12288.0f * share));
        const unsigned spin = 0x500u - static_cast<unsigned>(offset);
        self.master = math::IntegerConversion::ToInt32(r(32767.0f * share));
        const Wide blend = r(r(1.0f - share) * 65.0f);
        self.blend = f(blend);
        const float minimum = self.services->MinimumBlend();
        if (blend < minimum) self.blend = f(r(Wide(minimum) * 1.01f));
        const auto turn = [&](unsigned angle, bool wideAcross) {
            const float cosAhead = f(r(math::CosineOfPackedAngle(angle) * telemetry.direction[0]));
            const Wide sinAcross = r(math::SineOfPackedAngle(static_cast<unsigned short>(angle)) * telemetry.direction[1]);
            const float x = f(r(r(Wide(cosAhead) - sinAcross) * self.blend));
            const float cosAcross = f(r(math::CosineOfPackedAngle(angle) * telemetry.direction[1]));
            const Wide sinAhead = r(math::SineOfPackedAngle(static_cast<unsigned short>(angle)) * telemetry.direction[0]);
            const Wide y = r(r(sinAhead + cosAcross) * self.blend);
            return std::pair<Wide, Wide>{x, wideAcross ? y : Wide(f(y))};
        };
        const auto first = turn(spin, false);
        const auto second = turn(0xffffu - spin, true);
        const auto place = [&](int direction) {
            float* const position = direction == 0 ? self.firstPosition : self.secondPosition;
            const auto& turned = direction == 0 ? first : second;
            position[0] = f(r(turned.first + telemetry.position[0]));
            position[1] = f(r(turned.second + telemetry.position[1]));
            __builtin_memcpy(position + 2, telemetry.position + 2, 4);
        };
        place(self.firstDirection);
        place(self.secondDirection);
    });
}
void* PublishWindSound(WindSoundRuntime& self) {
    const auto clamp = [](int value, int maximum) { return value < 0 ? 0 : value > maximum ? maximum : value; };
    const auto scale = [](unsigned level, int master) { return std::bit_cast<int>(level * static_cast<unsigned>(master)) >> 15; };
    const unsigned* levels = self.services->Levels();
    const int master = self.master;
    const int side = scale(levels != nullptr ? levels[1] & 0x7fff : 0, master);
    const int height = scale(levels != nullptr ? (levels[1] >> 16) & 0x7fff : 0, master);
    const int depth = scale(levels != nullptr ? levels[2] & 0x7fff : 0, master);
    if (self.driver->inner != nullptr) self.services->ReadClaims(*self.driver);
    self.driver->parameters[1] = clamp(side, 32767);
    self.driver->parameters[2] = clamp(height, 32767);
    self.driver->parameters[8] = clamp(depth, 32767);
    levels = self.services->Levels();
    const int pitch = levels != nullptr ? PitchMultiplier(levels[2] >> 16, self.pitchTables) : 0;
    self.driver->parameters[0] = clamp(pitch, 16384);
    levels = self.services->Levels();
    const int low = levels != nullptr && self.services->VolumeGate() ? int(levels[0] & 0xffff) : 0;
    self.driver->parameters[3] = clamp(low, 65535);
    levels = self.services->Levels();
    const int high = levels != nullptr && self.services->VolumeGate() ? int(levels[0] >> 16) : 0;
    self.driver->parameters[4] = clamp(high, 65535);
    self.driver->parameters[5] = clamp(self.distance, 1040);
    self.driver->parameters[11] = 32767;
    WindSoundVoice* const result = self.driver;
    if (self.driver->inner != nullptr) return self.services->Publish(*self.driver);
    return result;
}
}
