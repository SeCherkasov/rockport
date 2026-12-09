#include "game/audio/vehicle/weather_sound_computation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
namespace nfs::audio {
void UpdateWindWeatherSound(WindWeatherRuntime& self) {
    if (self.record == nullptr) self.services->Prepare(self);
    const float held = math::StoreCalculation32(PhysicsSoundVelocityMph(self.services->Telemetry()));
    self.gain = self.gainCurve->Sample(std::bit_cast<unsigned>(held));
}
void PublishWindWeatherSound(WindWeatherRuntime& self) {
    WindWeatherRecord* const held = self.record;
    if (held == nullptr) return;
    const unsigned* const packed = self.services->Levels();
    const unsigned count = packed != nullptr ? packed[0] & 0x7fff : 0;
    const int volume = math::WithPrecision([&]<class Real> {
        return math::IntegerConversion::ToInt32(math::IntegerFloatProduct<Real>(int(count), self.gain));
    });
    held->volume = volume < 0 ? 0 : volume > 0x7fff ? 0x7fff : volume;
    self.record->rate = 4000;
    self.record->word10 = 0;
    if (self.record->inner != nullptr) self.services->Publish(*self.record);
}
}
