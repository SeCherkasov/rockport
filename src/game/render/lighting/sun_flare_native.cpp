#if defined(__x86_64__)
#include "game/render/lighting/sun_flare_native.h"
#include "game/render/scene/point_projection.h"
#include "game/render/scene/scene_view.h"
#include "game/math/geometry/rotated_quad.h"
#include "game/math/precision_arithmetic.h"
#include "platform/render/math.h"
#include <bit>
#include <cstring>
namespace nfs::render {
    namespace {
        void Initialize(FrontendQuadShape& q) {
            constexpr float positions[4][3]{
                {
                    0,0,0
                },{
                    64,0,0
                },{
                    64,64,0
                },{
                    0,64,0
                }
            };
            constexpr float uv[4][2]{
                {
                    0,0
                },{
                    1,0
                },{
                    1,1
                },{
                    0,1
                }
            };
            for (unsigned i=0;i<4;++i) {
                std::memcpy(q.position[i],positions[i],12);
                q.colour[i]=0x80808080;
            }
            std::memcpy(q.uv[0],uv,sizeof uv);
            q.flags=0;
        }
        template<class Real>struct Numeric {
            using Wide=math::Calculation;
            static Wide R(Wide x) {
                return math::RoundCalculation<Real>(x);
            }
            static float F(Wide x) {
                return math::StoreCalculation32(x);
            }
            static void Probe(SunFlareEnvironment& env,SunProbe& p,float across,float down,SunFlareWorkspace& work) {
                Initialize(work.quad);
                work.quad.flags|=2;
                auto& r=p.testRecord;
                r.textureIndex=0;
                r.lean=0;
                r.span=32;
                r.visible=1;
                r.offsetY=0;
                r.offsetX=0;
                r.angle=0;
                r.unknown1e=0;
                math::BuildRotatedFlareQuad(&work.quad,&r,p.opacityScale,32,across,down,1,env.horizontalExtent);
                const auto* const white=env.services.WhiteTexture();
                if (p.completed) {
                    const int previous=std::bit_cast<int>(unsigned(p.index)+3u)%4;
                    const unsigned count=p.queries[previous]->Result();
                    Wide quantity=std::bit_cast<int>(count);
                    if (count&0x80000000u)quantity=R(quantity+Wide(4294967296.0));
                    Wide scale=R(quantity/R(Wide(r.span)*r.span));
                    if (scale>1)scale=1;
                    const Wide retained=R(R(Wide(1)-p.smoothing)*p.opacityScale);
                    p.opacityScale=F(R(R(scale*p.smoothing)+retained));
                } else p.opacityScale=0;
                if (!p.enabled)return;
                SunProbeQuery* const query=p.queries[p.index];
                if (!query)return;
                query->Issue(2);
                env.services.SetPassCount(0);
                env.services.DepthTest(true);
                FrontendQuadArguments draw{
                    &work.quad,white,0
                };
                PublishFrontendQuad(env.frontend,draw);
                p.queries[p.index]->Issue(1);
                const int next=std::bit_cast<int>(unsigned(p.index)+1u);
                p.index=next;
                if (next==4) {
                    p.index=0;
                    p.completed=1;
                }
            }
            static long Render(SunFlareEnvironment& env,SunProbe& p,SunFlareArguments& args,SunFlareWorkspace& work) {
                SunFlareResource* const sun=env.currentSun;
                env.services.SelectCurrent();
                const int state=env.flowState;
                if (state!=6)return state;
                const bool xbox=env.xboxProfile;
                float point[4];
                std::memcpy(point,env.skyDirection,16);
                point[1]=F(point[1]);
                point[2]=F(point[2]);
                SceneView* const view=args.view;
                const void* const camera=view->camera;
                float screen[3],transformed[4];
                ProjectScenePoint(*view,screen,point,env.width,env.height);
                platform::render::Vec4Transform(transformed,point,static_cast<const float*>(camera));
                float across=F(R(R(Wide(screen[0])/env.width)*env.horizontalExtent));
                float down=F(R(R(Wide(screen[1])/env.height)*480));
                if (p.overrideX!=0||p.overrideY!=0) {
                    across=p.overrideX;
                    down=p.overrideY;
                }
                if (xbox&&!(transformed[2]>=0))return 0;
                float identity[16]{
                };
                for (unsigned i=0;i<4;++i)identity[i*5]=1;
                env.services.Begin();
                FrameMatrixArguments matrices{
                    identity,0
                };
                PublishFrameMatrices(env.matrices,matrices);
                Probe(env,p,across,down,work);
                env.services.DepthTest(false);
                float span=0;
                for (unsigned i=0;i<4;++i) {
                    auto& flare=sun->flares[xbox&&i==0?1:i];
                    if (sun->flares[i].visible>0&&flare.textureIndex==0&&flare.span>span)span=flare.span;
                }
                env.services.SetPassCount(15);
                unsigned remaining=xbox?1:4,index=xbox?1:0;
                do{
                    auto& flare=sun->flares[index];
                    const auto* const texture=env.services.Texture(xbox?0:flare.textureIndex);
                    if (texture) {
                        Initialize(work.quad);
                        const float opacity=xbox?float(env.skyOpacity):*env.services.Opacity(*args.view);
                        math::BuildRotatedFlareQuad(&work.quad,&flare,p.opacityScale,span,across,down,opacity,env.horizontalExtent);
                        FrontendQuadArguments draw{
                            &work.quad,texture,0
                        };
                        PublishFrontendQuad(env.frontend,draw);
                    }
                    ++index;
                }while (--remaining);
                env.services.End();
                return env.services.DepthTest(true);
            }
        };
    }
    void UpdateSunProbe(SunFlareEnvironment& env,SunProbe& p,float across,float down,SunFlareWorkspace& work) {
        math::WithPrecision([&]<class Real>() {
            Numeric<Real>::Probe(env,p,across,down,work);
        });
    }
    long RenderSunFlare(SunFlareEnvironment& env,SunProbe& p,SunFlareArguments& args,SunFlareWorkspace& work) {
        return math::WithPrecision([&]<class Real>() {
            return Numeric<Real>::Render(env,p,args,work);
        });
    }
}
#endif
