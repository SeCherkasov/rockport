#include "game/audio/vehicle/helicopter_sound_computation.h"
#include "game/math/vectors/spanvector.h"
#include "game/math/precision_arithmetic.h"
namespace nfs::math { void NormaliseThree(float*, const float*); int ArcSine_45dd10(float); }
namespace nfs::audio {
namespace {
void Copy(float* destination, const float* source) {
    volatile math::Calculation y = source[1], z = source[2];
    __builtin_memcpy(destination, source, 4);
    destination[1] = math::StoreCalculation32(y);
    destination[2] = math::StoreCalculation32(z);
}
}
void UpdateHelicopterController(HelicopterControllerRuntime& self) {
    self.frame.active = self.owner != nullptr && self.owner->active == 1;
    if (!self.frame.active) return;
    Copy(self.position, self.owner->position);
    Copy(self.axis, self.owner->axis);
    Copy(self.velocity, self.owner->velocity);
    int chosen;
    const ListenerSelectionTarget* const target = PickBetterListener(self.position, 0, &chosen, self.listeners);
    if (target == nullptr) return;
    const float* const other = target->position;
    self.frame.distance = math::StoreCalculation32(math::Distance3(self.position, other));
    math::WithPrecision([&]<class Real> {
        using Wide = math::Calculation;
        const auto r = [](Wide value) { return math::RoundCalculation<Real>(value); };
        const Wide level = r(Wide(self.owner->level) * .002f);
        self.frame.speed = math::StoreCalculation32(level);
        if (level > 1) self.frame.speed = 1;
        else if (level < .25f) self.frame.speed = .5f;
        self.frame.speed = math::StoreCalculation32(r(Wide(self.frame.speed) * 1023.f));
        float towards[3], direction[3];
        for (unsigned i = 0; i < 3; ++i) towards[i] = math::StoreCalculation32(r(Wide(other[i]) - self.position[i]));
        math::NormaliseThree(direction, towards);
        const Wide yz = r(r(Wide(direction[1])*self.axis[1]) + r(Wide(direction[2])*self.axis[2]));
        const float dot = math::StoreCalculation32(r(yz + r(Wide(direction[0])*self.axis[0])));
        const unsigned arc = unsigned(math::ArcSine_45dd10(dot));
        self.frame.rotation = int(static_cast<unsigned short>(0x4000u - arc) >> 6);
    });
}
}
