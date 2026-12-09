#pragma once
#include <array>
#include <bit>

namespace nfs::render {
struct XboxRearViewVertex {
    float x,y,z,nx,ny,nz;
    unsigned colour;
    float u,v;
};
static_assert(sizeof(XboxRearViewVertex)==0x24);
// DrawRVM100340D0/BuildRVMQuad10034540, CubemapRVM=1/FEScalingMode=1.
// Pretransformed positions and cube rays; shared by legacy and native owners.
inline std::array<XboxRearViewVertex,4> BuildXboxRearViewQuad(float width,float height,bool wide){
    const float correction=height*(wide?16.f/9.f:4.f/3.f)/width;
    const float right=2.f*(wide?.638f:.68f)-1.f;
    const float left=right+2.f*(wide?-.275f:-.358f);
    const float bottom=2.f*(wide?.785f:.79f)-1.f;
    const float top=bottom+2.f*(wide?.128f:.135f);
    const auto f=[](unsigned word){return std::bit_cast<float>(word);};
    return {{
        {right*correction-1.f/width,top+1.f/height,1,
            f(0x3f3f176c),f(0xbe720c99),f(0xbf1f3e2f),0xffffffffu,0,0},
        {right*correction-1.f/width,bottom+1.f/height,1,
            f(0x3f41fee6),f(0x3e28212d),f(0xbf21a9bf),0xffffffffu,0,1},
        {left*correction-1.f/width,top+1.f/height,1,
            f(0xbf3f176c),f(0xbe720c99),f(0xbf1f3e2f),0xffffffffu,1,0},
        {left*correction-1.f/width,bottom+1.f/height,1,
            f(0xbf41fee6),f(0x3e28212d),f(0xbf21a9bf),0xffffffffu,1,1}
    }};
}
}
