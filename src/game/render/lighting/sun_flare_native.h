#pragma once
#include "game/render/passes/frontend_quad_publication.h"
#include "game/render/scene/frame_matrix_publication.h"
namespace nfs::render {
    struct SunFlareRecord {
        unsigned textureIndex,unknown04;
        float visible,span,offsetX,offsetY;
        unsigned colour;
        unsigned short angle,unknown1e;
        float lean;
    };
    static_assert(sizeof(SunFlareRecord)==36);
    struct SunFlareResource {
        SunFlareRecord flares[4];
    };
    struct SunProbeQuery {
        virtual unsigned Result()=0;
        virtual void Issue(unsigned flags)=0;
        virtual ~SunProbeQuery()=default;
    };
    struct SunProbe {
        volatile int enabled;
        volatile float smoothing;
        volatile unsigned char completed;
        volatile int index;
        volatile float opacityScale;
        volatile float overrideX,overrideY;
        SunProbeQuery* queries[4];
        SunFlareRecord testRecord;
    };
    struct SunFlareServices {
        virtual void SelectCurrent()=0;
        virtual const FrontendTexture* Texture(unsigned)=0;
        virtual const FrontendTexture* WhiteTexture()=0;
        virtual const volatile float* Opacity(SceneView&)=0;
        virtual void Begin()=0;
        virtual void SetPassCount(unsigned)=0;
        virtual long DepthTest(bool)=0;
        virtual void End()=0;
        virtual ~SunFlareServices()=default;
    };
    struct SunFlareEnvironment {
        SunFlareResource* const volatile& currentSun;
        const volatile int& flowState;
        const volatile bool& xboxProfile;
        const float* skyDirection;
        const volatile float& skyOpacity;
        const volatile int& width;
        const volatile int& height;
        const volatile float& horizontalExtent;
        FrameMatrixEnvironment& matrices;
        FrontendQuadEnvironment& frontend;
        SunFlareServices& services;
    };
    // Reused owner scratch retains packet cells not initialized by 0x6D04E0.
    struct SunFlareWorkspace {
        FrontendQuadShape quad;
    };
    struct SunFlareArguments {
        SceneView* volatile view;

    };
    long RenderSunFlare(SunFlareEnvironment&,SunProbe&,SunFlareArguments&,SunFlareWorkspace&);
    void UpdateSunProbe(SunFlareEnvironment&,SunProbe&,float across,float down,SunFlareWorkspace&);
}
namespace nfs::render {
    class SunFlareRenderer final {
        public:static long Render(SunFlareEnvironment& env,SunProbe& probe,SunFlareArguments& args,SunFlareWorkspace& work) {
            return RenderSunFlare(env,probe,args,work);
        }
    };
}
