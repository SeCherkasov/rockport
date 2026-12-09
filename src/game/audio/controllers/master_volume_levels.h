#pragma once
#include "game/audio/curves/gain_curve.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
namespace nfs::audio {
// MasterVolume4B59F0: reacquire settings after every observable publication.
// A context preserves the legacy owner/output aliasing and serves native PCM.
template<class Context>
void PublishMasterVolumeChannels(Context& context) {
    math::WithPrecision([&]<class Real> {
        const auto round=[](math::Calculation value){return math::RoundCalculation<Real>(value);};
        auto* settings=context.Settings();
        if(!settings)return;
        const int input=math::IntegerConversion::ToInt32(round(math::Calculation(settings->levels[0])*32767.f));
        const int curve=SampleGainCurve(1,input,0);
        auto* first=context.Settings();
        const auto factor=math::IntegerFloatProduct<Real>(curve,.00003051851f);
        constexpr unsigned channels[]{2,3,1,4,6,6};
        for(unsigned i=0;i<6;++i) {
            auto* current=i==0?first:context.Settings();
            const auto product=round(round(math::Calculation(current->levels[channels[i]])*current->levels[0])*factor);
            context.Publish(i,math::IntegerConversion::ToInt32(round(round(1-product)*32767.f)));
        }
    });
}
}
