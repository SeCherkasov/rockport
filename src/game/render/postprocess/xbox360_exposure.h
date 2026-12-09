#pragma once

#include "game/render/postprocess/xbox360_renderer.h"
#include <bit>

namespace nfs::render::xbox360 {
// Preserve the CPU path for controls and input words outside the arithmetic
// domain of the Xbox exposure shaders.
inline bool PrepareFrameExposure(ProfileTreatment& treatment,const AdaptationState& adaptation,
        const LiveParameters& p,bool permitted,GpuExposureInputs& exposure) {
    auto inRange=[](float value,float low,float high) {
        const auto bits=std::bit_cast<unsigned>(value);
        return bits>=std::bit_cast<unsigned>(low) && bits<=std::bit_cast<unsigned>(high);
    };
    const bool previousValid=treatment.HasGpuExposureHistory() || inRange(adaptation.luminance,0.0f,16.0f);
    const bool selected=permitted && previousValid &&
        inRange(p.deltaSeconds,0.000001f,1.0f) && inRange(p.middleGray,0.001f,4.0f) &&
        inRange(p.overrideLuminance,0.0f,16.0f) &&
        (std::bit_cast<unsigned>(p.overrideLuminance)==0 || (std::bit_cast<unsigned>(p.overrideLuminance)&0x7f800000u)!=0) &&
        (!p.look.activeTreatment || inRange(p.look.brightnessPulse,0.0f,999.0f));
    const bool gpuExposure=selected && treatment.PrepareGpuExposure();
    if(gpuExposure) exposure={adaptation,p.deltaSeconds,p.overrideLuminance,p.middleGray,
        p.look.activeTreatment?p.look.brightnessPulse+1.0f:1.0f,
        p.look.activeTreatment?0.0f:AdaptiveLuminanceCoefficient(p.middleGray,p.middleGray*2.0f-0.001f),
        p.look.activeTreatment};
    return gpuExposure;
}
}
