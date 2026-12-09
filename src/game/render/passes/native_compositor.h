#pragma once
#include "game/render/passes/native_postprocess_pass.h"
namespace nfs::render {
class SurfaceFilterServices {
public:
    virtual void Tap(void* target,void* texture,int count,const FullscreenTap*,int mode)=0;
    virtual void Copy(void* source,void* target)=0;
    virtual void ColourMask(unsigned)=0;
    virtual ~SurfaceFilterServices()=default;
};
struct SurfaceFilterState {
    SurfaceFilterServices& services;
    void* volatile* reducedSurfaces;
    void* volatile* reducedTextures;
    // The borrowed tables include every selector used by this frame, including
    // the predecessor at -1. Their cells retain pointer width on native hosts.
    void* volatile* surfaces;
    void* volatile* textures;
    void* volatile& displaySurface;
    void* volatile& reflectionPrimarySurface;
    void* volatile& reflectionPrimaryTexture;
    void* volatile& reflectionSecondarySurface;
    void* volatile& reflectionSecondaryTexture;
    volatile int& selection;
    const volatile int& grading;
    const volatile unsigned char& sceneEffect;
    const volatile int& sceneOption;
    const volatile unsigned char& alternateFilter;
    const volatile int& repetitions;
};
struct FrameCompositorView { bool enabled;float amount; };
class FrameCompositorServices {
public:
    virtual FrameCompositorView View()=0;
    virtual void BlendColour(unsigned)=0;
    virtual void Panel(void* target,void* const* textures,const unsigned* tint,unsigned source)=0;
    virtual void Restore()=0;
    virtual ~FrameCompositorServices()=default;
};
struct FrameCompositorState {
    SurfaceFilterState& filters;
    FrameCompositorServices& services;
    void* volatile& extraSurface;
    void* const* tintedTextures;
    const volatile int& tint;
    const volatile float& blendScale;
};
#if defined(__x86_64__)
class BorrowedSurfaceFilterServices final:public SurfaceFilterServices {
public:
    BorrowedSurfaceFilterServices(void* volatile& device,PostprocessPassState& state,PostprocessPassSink& sink)
        :device_(device),state_(state),sink_(sink){}
    void Tap(void*,void*,int,const FullscreenTap*,int)override;
    void Copy(void*,void*)override;
    void ColourMask(unsigned)override;
private:
    void* volatile& device_;
    PostprocessPassState& state_;
    PostprocessPassSink& sink_;
};
struct FrameCompositorOutput {
    void* context;
    FrameCompositorView (*view)(void*);
    void (*flush)(void*);
    void* volatile& device;
    void* volatile& colour;
    void* volatile& depth;
    const volatile int& width;
    const volatile int& height;
    void* volatile& currentFrame;
    void* volatile& currentShader;
    void* backbufferFrame;
};
class BorrowedFrameCompositorServices final:public FrameCompositorServices {
public:
    BorrowedFrameCompositorServices(FrameCompositorOutput& output,PostprocessPassState& state,PostprocessPassSink& sink)
        :output_(output),state_(state),sink_(sink){}
    FrameCompositorView View()override;
    void BlendColour(unsigned)override;
    void Panel(void*,void* const*,const unsigned*,unsigned)override;
    void Restore()override;
private:
    FrameCompositorOutput& output_;
    PostprocessPassState& state_;
    PostprocessPassSink& sink_;
};
#endif
} // namespace nfs::render
