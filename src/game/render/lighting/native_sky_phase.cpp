#include "game/render/lighting/native_sky_phase.h"

#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/sine.h"

namespace nfs::render {
NativeSunVectors AdvanceNativeSkyPhase(float elapsed,float limit,float& phase,int& travel) {
    return math::WithPrecision([&]<class Real>() {
        using Wide=math::Calculation;
        const auto round=[](Wide value){return math::RoundCalculation<Real>(value);};
        // AdvanceSkyPhase769360 keeps the wide step for the lower bound,
        // then reloads the stored phase for the upper test.
        auto step=round(Wide(elapsed)*(1.f/60.f));
        step=round(step*travel);
        const auto stepped=round(round(step*(1.f/20.f))+phase);
        const auto roof=round(Wide(1)-limit);
        phase=float(stepped);
        if(stepped<limit){phase=limit;travel=-travel;}
        else if(phase>roof){phase=float(roof);travel=-travel;}

        const float bounded=phase>limit?phase:limit;
        const float elevation=float(round(round(Wide(bounded>float(roof)?float(roof):bounded)-.5)*3.1415927410125732));
        const auto sine=math::SineOfRadians;
        const auto quarter=[&](float angle){return float(round(Wide(angle)+1.5707963705062866f));};
        // ConstructTuning770D70 initializes the two rotation angles. A sine
        // reply stays wide until the individual store at the original callsite.
        constexpr float first=3.28f,second=.5f,distance=100000.f;
        const float cosFirst=float(sine(quarter(first)));
        const float cosElevation=float(sine(quarter(elevation)));
        const float sinSecond=float(sine(second));
        const float crossed=float(round(round(sine(first)*sinSecond)*cosElevation));
        const float sinFirst=float(sine(first));
        const float lifted=float(round(sine(elevation)*sinFirst));
        const auto x=round(round(sine(elevation)*cosFirst)+crossed);
        const auto y=round(round(round(sine(second)*cosFirst)*cosElevation)+lifted);
        const auto z=round(sine(quarter(elevation))*distance);
        NativeSunVectors result;
        result.position={float(round(x*distance)),float(round(y*distance)),
                         float(round(z*float(sine(quarter(second))))),1.f};
        // 45F490 normalizes the three stored position words in scenery axes.
        math::NormaliseThreeBody(result.direction.data(),result.position.data());
        return result;
    });
}
}
