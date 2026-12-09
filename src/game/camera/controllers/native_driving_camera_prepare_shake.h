#pragma once
#include "game/camera/controllers/cubiccameramover.h"
#include "game/camera/views/camera_frame.h"
#include "game/math/precision_arithmetic.h"
#include <array>
#include <bit>
namespace nfs::camera {
// CameraAnchor468FA0 + CDActionDrive472D53..472F33. These fields are live
// numeric inputs, not an i686 object layout or substituted vehicle settings.
struct NativeDrivingShakeSource {
    float speed=0,lean=0;
    std::array<float,3> acceleration{},forward{};
    std::array<float,2> surface{}; // actual surface F0C9E498 indices0/1
    unsigned char flagBC=0,flagBD=0,flagBE=0,flagBF=0,flagC0=0;
};
// 47BEC0: sampling/calibration/publication, before the existing467420 consumer.
inline void PrepareNativeDrivingShake(CameraFrame& frame,
        const NativeDrivingShakeSource& source,float firstScale,float secondScale,bool fullAmplitude){
    static constexpr float frames[][4]{{0,0,.6f,1},{.005f,.5f,1.1f,1.1f},
        {.03f,.8f,1.2f,1.2f},{.07f,1,1.3f,1.3f},{.02f,1,1,1.4f}};
    const CubicCameraSampleTable table{5,0,80,.05f,&frames[0][0]};
    float samples[4];CameraSampleArguments arguments{samples,source.speed};table.SampleVector4(arguments);
    math::WithPrecision([&]<class Real>{
        using math::Calculation;
        const auto r=[](Calculation value){return math::RoundCalculation<Real>(value);};
        const auto f=[&](Calculation value){return math::StoreCalculation32(r(value));};
        float firstAmount=f(Calculation(samples[0])*firstScale),firstRate=samples[2];
        if(source.flagBE)firstAmount=f(Calculation(firstAmount)*1.5f);
        if(source.speed>5.f){
            auto dot=r(r(r(Calculation(source.forward[2])*source.acceleration[2])+
                r(Calculation(source.forward[1])*source.acceleration[1]))+
                r(Calculation(source.forward[0])*source.acceleration[0]));
            if(!(dot>0))dot=0;
            if(dot>20.f)dot=20.f;
            const auto amount=r(dot*.05f);
            firstAmount=f(r(Calculation(.15f)*amount)+firstAmount);
            firstRate=f(r(r(Calculation(.5f)-samples[2])*amount)+samples[2]);
        }
        if(source.flagBF){firstAmount=f(Calculation(firstAmount)+.15f);firstRate=f(Calculation(firstRate)*.7f);}
        if(source.flagBC&&source.speed>5.f){firstAmount=.3f;firstRate=2.f;}
        if(source.flagBD&&source.speed>5.f){firstAmount=.3f;firstRate=5.f;}
        float secondAmount=f(r(Calculation(samples[1])*source.surface[0])*secondScale);
        const float secondRate=f(Calculation(samples[3])*source.surface[1]);
        auto first=r(Calculation(firstAmount));
        if(!fullAmplitude){first=r(first*.25f);secondAmount=f(Calculation(secondAmount)*.25f);}
        constexpr float firstRates[]{1.8f,2,2.125f,2},firstAmounts[]{.03f,.025f,.68f,.28f};
        constexpr float secondRates[]{3,5,7,5.5f},secondAmounts[]{.007f,.01f,.3f,.4f};
        for(unsigned i=0;i<4;++i){
            frame.parameters70[i]=std::bit_cast<unsigned>(f(Calculation(firstRates[i])*firstRate));
            frame.parameters80[i]=std::bit_cast<unsigned>(f(Calculation(firstAmounts[i])*first));
            frame.parameters90[i]=std::bit_cast<unsigned>(f(Calculation(secondRates[i])*secondRate));
            frame.parametersA0[i]=std::bit_cast<unsigned>(f(Calculation(secondAmounts[i])*secondAmount));
        }
    });
}
}
