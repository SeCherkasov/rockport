#pragma once
#include "game/math/precision_arithmetic.h"
#include <algorithm>
namespace nfs::audio {
// AemsBankPlayer parameter2 -> SetChannelLevel81A02F -> FST32 channel48;
// parameter8 -> SpreadGroupLevel81A1AE -> byte5F -> BroadcastLevel82235B.
// The two controls remain independent; kind8 is not another channel2 value.
inline float NativeAemsPlayerLevel(int channelLevel,int groupLevel){
    return math::WithPrecision([&]<class Real>{
        const int channel=std::clamp(channelLevel,0,32767);
        const int group=std::clamp(groupLevel,0,32767)>>8;
        const auto channelScaled=math::RoundCalculation<Real>(
            math::Calculation(channel)*(1.f/32767.f));
        const float held=math::StoreCalculation32(channelScaled);
        const auto first=math::RoundCalculation<Real>(math::Calculation(group)*held);
        return math::StoreCalculation32(math::RoundCalculation<Real>(first*(1.f/127.f)));
    });
}
}
