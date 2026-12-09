#include "game/audio/controllers/engine_sound_computation.h"
#include "game/math/precision_arithmetic.h"
#include <cstring>
namespace nfs::math { void NormaliseThree(float*, const float*); }
namespace nfs::audio {
void PublishEngineSoundPosition(EngineSoundRuntime& self) {
    self.measures[2] = self.services->ListenerToken();
    self.services->ListenerVector(self.vehicle->direction);
    PublishEngineSoundPoint(self.position, self.vehicle->position,
                            self.vehicle->direction, self.vehicle->sound->gear);
}
// 4BC474..4BC544. The selector comes from TunerCar4B9FE0's camera anchor
// POV publication, not from the vehicle's transmission gear.
void PublishEngineSoundPoint(float destination[3], const float origin[3],
                             const float direction[3], int pointOfView) {
    std::memcpy(destination, origin, 4);
    destination[1] = math::StoreCalculation32(math::Calculation(origin[1]));
    destination[2] = math::StoreCalculation32(math::Calculation(origin[2]));
    float source[3], unit[3];
    std::memcpy(source, direction, 4);
    source[1] = math::StoreCalculation32(math::Calculation(direction[1]));
    source[2] = math::StoreCalculation32(math::Calculation(direction[2]));
    math::NormaliseThree(unit, source);
    math::WithPrecision([&]<class Real> {
        using Wide = math::Calculation;
        const auto round = [](Wide value) { return math::RoundCalculation<Real>(value); };
        const Wide x = unit[0], y = unit[1], z = unit[2];
        const float dx = math::StoreCalculation32(pointOfView == 1 ? round(x + x) : round(x * .2f));
        const float dy = math::StoreCalculation32(pointOfView == 1 ? round(y + y) : round(y * .2f));
        const float dz = math::StoreCalculation32(pointOfView == 1 ? round(z + z) : round(z * .2f));
        destination[2] = math::StoreCalculation32(round(Wide(dz) + destination[2]));
        destination[0] = math::StoreCalculation32(round(Wide(dx) + destination[0]));
        destination[1] = math::StoreCalculation32(round(Wide(dy) + destination[1]));
    });
}
void ReportEngineSoundMoment(EngineSoundRuntime& self, unsigned residualEvent) {
    const int kind = self.vehicle->momentKind;
    if ((kind != 1 && kind != 2) || self.reported != 0) return;
    self.reported = 1;
    const int again = self.vehicle->momentKind;
    unsigned event = again == 1 ? 0xbc2dfa2fu : residualEvent;
    if (again == 2) event = 0xbae41d1bu;
    self.services->Moment(event);
}
void UpdateEngineSound(EngineSoundRuntime& self, const volatile unsigned& elapsedWord,
                       unsigned residualMomentEvent) {
    PublishEngineSoundPosition(self);
    const bool silent = EngineSoundIsQuiet(self);
    const unsigned held = elapsedWord;
    self.quiet = silent ? 1 : 0;
    UpdateEngineSoundOscillators(self, held);
    UpdateEngineSoundCompression(self, held);
    UpdateEngineSoundRpm(self, held);
    UpdateEngineSoundTorque(self);
    UpdateEngineSoundVolume(self);
    UpdateEngineSoundFilter(self);
    UpdateEngineSoundRedline(self, held);
    std::memcpy(&self.vehicle->mixerFeedback, &self.vehicle->normalizedTorque, 4);
    ReportEngineSoundMoment(self, residualMomentEvent);
}
}
