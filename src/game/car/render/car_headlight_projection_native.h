#pragma once
#include "game/render/passes/record_quad_publication.h"
namespace nfs::car {
struct FlareFrameArena;
struct HeadlightProjectionTuning {
    const volatile float& centreX;
    const volatile float& centreY;
    const volatile float& left0;
    const volatile float& right1;
    const volatile float& left3;
    const volatile float& right2;
    const volatile float& top0;
    const volatile float& top1;
    const volatile float& bottom3;
    const volatile float& bottom2;
    const volatile unsigned& colour;
};
struct HeadlightTextureSource {
    virtual void* Texture()=0;
    virtual ~HeadlightTextureSource()=default;
};
struct CarHeadlightEnvironment {
    FlareFrameArena& arena;
    HeadlightProjectionTuning& tuning;
    HeadlightTextureSource& textures;
    render::RecordQuadEnvironment& pipeline;
};
class CarHeadlightProjection final {
public:
    static void Render(CarHeadlightEnvironment&,const void* pose);
};
}
