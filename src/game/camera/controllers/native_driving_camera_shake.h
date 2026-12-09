#pragma once
#include "game/camera/motion/camera_impact_shake.h"
#include "game/camera/motion/camera_shake_rig.h"
#include "game/camera/views/camera_frame.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/vectors/vector_transform.h"
#include "platform/render/math.h"
#include <bit>

namespace nfs::camera {
// 64C420: even an unarmed impact slot composes three packed-angle rotations.
// Their cosine(0) is not exactly one. Keep the actual slot and time-scale gate;
// a subsequently armed envelope must continue through the existing sampler.
inline void ApplyNativeDrivingImpact(float* view,int kind,float timeScale){
    if(timeScale<1.f)return; // Ordered failure; the original also admits NaN.
    if(kind!=1&&kind!=2&&kind!=3)return;
    auto& slot=CameraImpactShakeBank::At(kind==2?1u:0u);
    float direction[4]{};math::tShaker_GetValue(&slot,direction);
    float shake[16]{};shake[0]=shake[5]=shake[10]=shake[15]=1;
    math::eMulVector(shake+12,view,direction);
    shake[15]=1;
    math::WithPrecision([&]<class Real>{
        const auto r=[](math::Calculation value){return math::RoundCalculation<Real>(value);};
        const auto x=math::IntegerConversion::ToInt32(r(r(math::Calculation(shake[13])+shake[14])*-1200.f));
        math::eRotateX(shake,shake,unsigned(x));
        const auto y=math::IntegerConversion::ToInt32(r(math::Calculation(shake[12])*2000.f));
        math::eRotateY(shake,shake,unsigned(y));
        const auto z=math::IntegerConversion::ToInt32(r(r(math::Calculation(shake[12])+shake[13])*0.f));
        math::eRotateZ(shake,shake,unsigned(z));
    });
    platform::render::MatrixMultiply(view,view,shake);
}
// 47BEC0 -> 467420 consumes the camera frame's two published oscillator banks.
// This adapter does not invent the vehicle-policy producer or clear its state.
inline void ApplyNativeDrivingShake(float* view,const CameraFrame& frame,int worldTicks){
    CameraShakeRig rig{};bool inactive=true;
    for(unsigned i=0;i<4;++i){
        rig.first.rates[i]=std::bit_cast<float>(unsigned(frame.parameters70[i]));
        rig.first.amplitudes[i]=std::bit_cast<float>(unsigned(frame.parameters80[i]));
        rig.second.rates[i]=std::bit_cast<float>(unsigned(frame.parameters90[i]));
        rig.second.amplitudes[i]=std::bit_cast<float>(unsigned(frame.parametersA0[i]));
        inactive=inactive&&rig.first.amplitudes[i]==0&&rig.second.amplitudes[i]==0;
    }
    if(inactive){
        // Preserve the measured zero-bank product without eight noise samples.
        float shake[16]{};shake[0]=shake[5]=shake[10]=shake[15]=1;
        math::eRotateX(shake,shake,0);math::eRotateY(shake,shake,0);
        platform::render::MatrixMultiply(view,view,shake);return;
    }
    rig.angularSpan=std::bit_cast<float>(unsigned(frame.projectionAngle));
    const volatile float phase=math::WithPrecision([&]<class Real>{return math::StoreCalculation32(
        math::IntegerFloatProduct<Real>(worldTicks,.00025f));});
    const volatile float spread=1;static const volatile unsigned short reference=0x2aaa;
    float* volatile destination=view;
    rig.ApplyWithAngularLimit(destination,phase,spread,reference);
}
}
