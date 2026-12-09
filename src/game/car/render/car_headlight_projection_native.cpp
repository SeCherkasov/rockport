#if defined(__x86_64__)
#include "game/car/render/car_headlight_projection_native.h"
#include "game/car/render/car_flare_native.h"
#include "game/render/passes/frontend_quad_vertices.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cstdint>
#include <cstring>
namespace nfs::car {
namespace {
float* CopyPose(FlareFrameArena& arena,const void* pose) {
    const auto limit=reinterpret_cast<std::uintptr_t>(arena.limit);
    auto* block=arena.cursor;
    const auto next=reinterpret_cast<std::uintptr_t>(block)+64u;
    if(next<limit) {
        arena.cursor=reinterpret_cast<unsigned char*>(next);
    } else {
        const unsigned missed=arena.overflowBytes+64u;
        arena.overflowFlag=1;
        arena.overflowBytes=missed;
        block=nullptr;
    }
    // 0x738180 proceeds to CopyMatrix on exhaustion, including its null write.
    std::memcpy(block,pose,64);
    return reinterpret_cast<float*>(block);
}
template<class Real> void Render(CarHeadlightEnvironment& env,const void* pose) {
    using math::Calculation;
    const auto R=[](Calculation x){return math::RoundCalculation<Real>(x);};
    const auto F=[](Calculation x){return math::StoreCalculation32(x);};
    float* const matrix=CopyPose(env.arena,pose);
    const Calculation x=matrix[2],z=matrix[10],y=matrix[6];
    const Calculation lift=R(R(R(y+x)*0)+z);
    if(lift<std::bit_cast<float>(0x3f34fdf4u))return;
    render::FrontendQuadShape quad;
    constexpr float uv[4][2]{{0,0},{1,0},{1,1},{0,1}};
    std::memcpy(quad.uv[0],uv,sizeof uv);
    void* const texture=env.textures.Texture();
    auto& t=env.tuning;
    const Calculation x0=R(Calculation(t.centreX)-t.left0);
    const unsigned colour=t.colour;
    const Calculation y0=R(Calculation(t.centreY)-t.top0);
    quad.position[0][0]=F(x0);quad.colour[0]=colour;quad.position[0][1]=F(y0);
    quad.colour[1]=colour;
    const Calculation right1=t.right1;
    quad.colour[2]=colour;
    const Calculation x1=R(right1+t.centreX);
    quad.colour[3]=colour;
    const Calculation y1=R(Calculation(t.centreY)-t.top1);
    quad.position[1][0]=F(x1);quad.position[0][2]=0;quad.position[1][1]=F(y1);quad.position[1][2]=0;
    const Calculation centreX=t.centreX;
    quad.position[3][2]=0;
    const Calculation x3=R(centreX-t.left3);
    quad.position[2][2]=0;
    const Calculation y3=R(Calculation(t.bottom3)+t.centreY);
    quad.position[3][0]=F(x3);quad.position[3][1]=F(y3);
    const Calculation x2=R(Calculation(t.right2)+t.centreX);
    const Calculation y2=R(Calculation(t.bottom2)+t.centreY);
    quad.position[2][0]=F(x2);quad.position[2][1]=F(y2);
    render::PublishRecordQuad(env.pipeline,&quad,texture,matrix);
}
}
void CarHeadlightProjection::Render(CarHeadlightEnvironment& env,const void* pose) {
    math::WithPrecision([&]<class Real>(){::nfs::car::Render<Real>(env,pose);});
}
}
#endif
