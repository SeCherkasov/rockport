#if defined(__x86_64__)
#include "game/render/passes/frontend_quad_publication.h"
namespace nfs::render {
    void PublishFrontendQuad(FrontendQuadEnvironment& env,FrontendQuadArguments& args) {
        const unsigned stencil=env.stencilEnabled;
        const FrontendTexture* const texture=args.texture;
        const FrontendQuadShape* const quad=args.quad;
        bool hashed=false,kinded=false;
        unsigned char kind=0;
        if (stencil) {
            if (texture)hashed=texture->hash==0x40cdc515u||texture->hash==0x1149c7dau;
            kind=quad->kind;
            kinded=kind==0x72||kind==0x73;
        }
        FrontendQuadVertex vertices[4];
        BuildFrontendQuad(*quad,env.horizontalScale,env.verticalScale,vertices);
        const unsigned mode=args.mode;
        if (texture) {
            if (mode!=0x61) {
                const auto* const second=env.secondaryTexture;
                AdjustFrontendTexels(vertices,texture->size,second?&second->size:nullptr);
            }
            env.gpu.BindTexture(texture->object);
        }
        if (void* const pending=env.pendingTexture)env.gpu.BindPendingTexture(pending);
        if (mode==0x61||env.xboxProfile)env.gpu.ConfigureLayout(env.xboxProfile);
        env.gpu.ForgetVertexBuffer();
        env.gpu.ConfigureStencil(hashed,kinded?kind:0);
        if (env.drawEnabled) {
            env.gpu.CommitMaterial();
            env.gpu.BeginPass();
            env.gpu.SubmitTriangleFan(vertices);
            env.gpu.EndPass();
        }
        if (hashed||kinded)env.gpu.DisableStencil();
        env.gpu.IncrementCounter();
        if (mode==0x61)env.gpu.RestoreTextureProjection();
    }
}
#endif
