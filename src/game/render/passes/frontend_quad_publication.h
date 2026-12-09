#pragma once
#include "game/render/passes/frontend_quad_vertices.h"
namespace nfs::render {
    struct FrontendTexture {
        void* object;
        unsigned hash;
        QuadTextureSize size;
    };
    struct FrontendQuadGpu {
        virtual void BindTexture(void*)=0;
        virtual void BindPendingTexture(void*)=0;
        virtual void ConfigureLayout(bool xbox)=0;
        virtual void ForgetVertexBuffer()=0;
        virtual void ConfigureStencil(bool hashed,unsigned char kind)=0;
        virtual void CommitMaterial()=0;
        virtual void BeginPass()=0;
        virtual void SubmitTriangleFan(const FrontendQuadVertex(&)[4])=0;
        virtual void EndPass()=0;
        virtual void DisableStencil()=0;
        virtual void IncrementCounter()=0;
        virtual void RestoreTextureProjection()=0;
        virtual ~FrontendQuadGpu()=default;
    };
    struct FrontendQuadEnvironment {
        const volatile float& horizontalScale;
        const volatile float& verticalScale;
        const volatile unsigned& stencilEnabled;
        const volatile bool& xboxProfile;
        const volatile unsigned char& drawEnabled;
        const FrontendTexture* const volatile& secondaryTexture;
        void* const volatile& pendingTexture;
        FrontendQuadGpu& gpu;
    };
    struct FrontendQuadArguments {
        const FrontendQuadShape* volatile quad;
        const FrontendTexture* volatile texture;
        volatile unsigned mode;
    };
    void PublishFrontendQuad(FrontendQuadEnvironment&,FrontendQuadArguments&);
}
namespace nfs::render {
    class FrontendQuadRenderer final {
        public:static void Render(FrontendQuadEnvironment& env,FrontendQuadArguments& args) {
            PublishFrontendQuad(env,args);
        }
    };
}
