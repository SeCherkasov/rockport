#if defined(__x86_64__)
#include "game/render/passes/native_compositor.h"
#include "game/render/passes/frame_compositor.h"
#include "game/render/passes/effect_draw_numeric.h"
#include "game/render/postprocess/surface_filter_passes.h"
#include "game/render/postprocess/surface_filter_kernels.h"
#include "platform/render.h"
namespace nfs::render {
namespace {
void Filter(SurfaceFilterState& state,void* volatile& target,void* volatile& texture,
            const FullscreenTap* taps,int count,int mode) {
    void* const source=texture;
    void* const destination=target;
    state.services.Tap(destination,source,count,taps,mode);
}
void Panel(FrameCompositorState& state,void* target,bool tinted,const unsigned* token) {
    void* const* const textures=tinted?state.tintedTextures:const_cast<void* const*>(state.filters.reducedTextures);
    state.services.Panel(target,textures,token,tinted?2:14);
}
}
void SurfaceFilterPasses::ResolveScene(SurfaceFilterState& state) {
    if(state.grading==0&&state.sceneEffect==0&&state.sceneOption==0) {
        void* const target=state.reducedSurfaces[0];
        state.services.Copy(state.displaySurface,target);
        Filter(state,state.reducedSurfaces[2],state.reducedTextures[0],&SurfaceFilterKernels::Copy(),1,3);
        state.selection=-1;
    } else {
        void* const target=state.surfaces[0];
        state.services.Copy(state.displaySurface,target);
        const bool grade=state.grading!=0;
        state.selection=0;
        if(grade||state.alternateFilter!=0) {
            state.services.ColourMask(15);
            if(state.grading!=0)
                Filter(state,state.reducedSurfaces[0],state.textures[0],SurfaceFilterKernels::HalfPixelGrid(),4,2);
            if(state.alternateFilter!=0)
                Filter(state,state.reducedSurfaces[2],state.textures[0],SurfaceFilterKernels::HalfPixelGrid(),4,3);
        }
    }
    state.services.ColourMask(7);
}
void SurfaceFilterPasses::FilterPair(SurfaceFilterState& state) {
    Filter(state,state.reflectionSecondarySurface,state.reflectionPrimaryTexture,SurfaceFilterKernels::HorizontalBlur(),4,0);
    Filter(state,state.reflectionPrimarySurface,state.reflectionSecondaryTexture,SurfaceFilterKernels::VerticalBlur(),4,0);
}
void SurfaceFilterPasses::FilterRepeatedly(SurfaceFilterState& state) {
    for(int index=0;index<state.repetitions;++index) {
        Filter(state,state.reducedSurfaces[1],state.reducedTextures[0],SurfaceFilterKernels::HorizontalBlur(),4,0);
        Filter(state,state.reducedSurfaces[0],state.reducedTextures[1],SurfaceFilterKernels::VerticalBlur(),4,0);
    }
}
void FrameCompositor::Render(const volatile unsigned char& blend,FrameCompositorState& state) {
    auto& filters=state.filters;
    // 6DC040 reads texture before target for every filtering call.
    Filter(filters,filters.reducedSurfaces[0],filters.reducedTextures[2],&SurfaceFilterKernels::QuarterWeight(),1,1);
    SurfaceFilterPasses::FilterRepeatedly(filters);
    unsigned token=0xffffffffu;
    const auto view=state.services.View();
    const unsigned factor=view.enabled?CompositorBlendColour(true,view.amount,state.blendScale,false)
        :CompositorBlendColour(false,0,0,filters.grading!=0);
    state.services.BlendColour(factor);
    int tint=state.tint;
    if(tint!=0) {
        Panel(state,state.extraSurface,false,&token);
        tint=state.tint;
    }
    if(blend!=0) {
        const int selection=filters.selection;
        if(selection==-1) Panel(state,filters.displaySurface,false,&token);
        else {
            Panel(state,filters.surfaces[selection],tint!=0,&token);
            // The panel can replace the selector, texture and display target.
            void* const source=filters.textures[filters.selection];
            void* const target=filters.displaySurface;
            filters.services.Tap(target,source,1,&SurfaceFilterKernels::Copy(),0);
        }
    } else Panel(state,filters.surfaces[filters.selection],tint!=0,&token);
    state.services.Restore();
}
void BorrowedSurfaceFilterServices::Tap(void* target,void* texture,int count,const FullscreenTap* taps,int mode) {
    RenderTapPass(state_,sink_,target,texture,count,taps,mode);
}
void BorrowedSurfaceFilterServices::Copy(void* source,void* target) {
    platform::render::CopySurface(device_,source,target);
}
void BorrowedSurfaceFilterServices::ColourMask(unsigned mask) {
    platform::render::SetPipelineProperty(device_,platform::render::gpu::PipelineProperty::ColourMask,mask);
}
FrameCompositorView BorrowedFrameCompositorServices::View() {return output_.view(output_.context);}
void BorrowedFrameCompositorServices::BlendColour(unsigned colour) {
    platform::render::SetPipelineProperty(output_.device,platform::render::gpu::PipelineProperty::BlendColour,colour);
}
void BorrowedFrameCompositorServices::Panel(void* target,void* const* textures,const unsigned* token,unsigned source) {
    RenderPanelPass(state_,sink_,target,1,textures,token,1,source,2,0xffffffffu);
}
void BorrowedFrameCompositorServices::Restore() {
    output_.flush(output_.context);
    void* const colour=output_.colour;
    platform::render::SetRenderTarget(output_.device,0,colour);
    void* const depth=output_.depth;
    platform::render::SetDepthSurface(output_.device,depth);
    const unsigned height=static_cast<unsigned>(output_.height);
    const unsigned width=static_cast<unsigned>(output_.width);
    const platform::render::gpu::Viewport viewport{0,0,width,height,0,1};
    platform::render::SetViewport(output_.device,viewport);
    output_.currentFrame=output_.backbufferFrame;
    output_.currentShader=nullptr;
}
} // namespace nfs::render
#endif
