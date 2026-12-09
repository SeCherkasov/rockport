#pragma once
#include "game/audio/controllers/physics_sound_computation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/integer_conversion.h"
#include <cmath>
namespace nfs::audio {
template<class Real>
math::Calculation PhysicsSoundVelocity(const PhysicsSoundTelemetry& source) {
    const auto round=[](math::Calculation value){return math::RoundCalculation<Real>(value);};
    const math::Calculation x=source.velocity[0],y=source.velocity[1],z=source.velocity[2];
    const auto square=round(round(round(x*x)+round(y*y))+round(z*z));
    return round(round(::nfs::SquareRoot(square))*2.23699f);
}
// Preserve all four real source reloads and interleaved output publications.
template<class Context>
void PackPhysicsSoundVelocity(Context& context) {
    math::WithPrecision([&]<class Real> {
        constexpr float factors[]{1.f/30.f,1.f/60.f,.01f,.007142857f};
        for(unsigned i=0;i<4;++i) {
            const auto velocity=std::fabs(PhysicsSoundVelocity<Real>(context.Telemetry()));
            const auto level=math::RoundCalculation<Real>(math::RoundCalculation<Real>(velocity*factors[i])*32767.f);
            const int value=math::IntegerConversion::ToInt32(level);
            context.Publish(i,value<0?0:value>32767?32767:value);
        }
    });
}
}
