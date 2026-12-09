#pragma once
#include "game/audio/vehicle/native_siren_stereo.h"
#include <algorithm>
#include <cmath>
#include <span>
namespace nfs::audio {
// SoundHeaderDecoder821C7C adds SetUpSpeakerLayout81FED2's per-channel
// angles; ScaleLevels81FE64 expands the resulting byte-quantized pan rows.
// Keep EA's decoded plane order. This is not an FFmpeg surround-layout remix.
class NativeMusicStereo final {
public:
    NativeMusicStereo(){
        NativeSirenStereo pan;
        constexpr unsigned angles[]{0xe000u,0x2000u,0xa000u,0x6000u};
        for(unsigned i=0;i<4;++i)levels_[i]=pan.Levels(angles[i]);
    }
    std::array<std::int16_t,2> Quad(std::span<const std::int16_t,4> pcm,float gain)const{
        float mixed[2]{};
        // ScaleAccumulate825270 stores each float product/sum. Quantize once
        // after all four source lanes have contributed to the device channel.
        for(unsigned lane=0;lane<4;++lane){
            const volatile float level=levels_[lane][0]*gain;
            const volatile float other=levels_[lane][1]*gain;
            const volatile float left=pcm[lane]*level,right=pcm[lane]*other;
            mixed[0]+=left;mixed[1]+=right;
        }
        return {std::int16_t(std::clamp(std::nearbyint(mixed[0]),-32768.f,32767.f)),
                std::int16_t(std::clamp(std::nearbyint(mixed[1]),-32768.f,32767.f))};
    }
    const std::array<std::array<float,2>,4>& Levels()const{return levels_;}
private:
    std::array<std::array<float,2>,4> levels_{};
};
}
