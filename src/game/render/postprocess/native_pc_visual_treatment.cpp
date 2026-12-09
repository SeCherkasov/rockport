#include "game/render/postprocess/native_pc_visual_treatment.h"
#if defined(__x86_64__)
#include "game/attrib/images/native_attribute_access.h"
#include "game/render/postprocess/native_pc_motion_frame.h"
#include "game/render/postprocess/borrowed_postprocess_passes.h"
#include "game/render/postprocess/accumulation_buffer.h"
#include "core/config.h"
#include "game/render/postprocess/native_visual_treatment_producer.h"
#include "game/time/published_clock_ticks.h"
#include "game/sim/clock_storage.h"
#include "game/sim/cinematic_storage.h"
#include "game/render/lighting/blended_shader_parameters.h"
#include "game/render/passes/blended_frame.h"
#include "game/render/passes/native_compositor.h"
#include "game/render/passes/frame_compositor.h"
#include "game/render/passes/postprocess_material_sink.h"
#include "game/render/postprocess/surface_filter_passes.h"
#include "game/render/resources/texture_archive.h"
#include "platform/game_directory.h"
#include "platform/native_frontend_window.h"
#include "platform/native_video_settings.h"
#include "platform/render.h"
#include "platform/render/materials.h"
#include "platform/render/native.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <fstream>
#include <optional>
#include <sstream>

namespace nfs::render {
namespace {
namespace graphics=platform::render;
namespace gpu=graphics::gpu;
using Collection=attrib::NativeAttributeImage::Collection;
unsigned TextureKey(std::string_view name) { unsigned key=~0u;for(unsigned char c:name)key=key*33+c;return key; }
void Release(void*& p) { if(p)graphics::ReleaseObject(p);p=nullptr; }
void PrepareFilter(PostprocessShader& shader) {
    // ResolveScene sets the PC colour mask to RGBA before downsampling.
    graphics::MaterialSetInt(shader.material,graphics::FindMaterialParameter(shader.material,"ColorWriteMode"),15);
}
void FinishFilter(PostprocessShader&) {}
void Flush(void*) {} // Material submissions already preserve native queue order.
}
struct NativePcVisualTreatment::State final : BlendedShaderServices, ColourTableTarget, BlendedFramePass {
    void* device{};
    unsigned width{},height{};
    void* fullTextures[2]{},*fullSurfaces[2]{},*reducedTextures[4]{},*reducedSurfaces[4]{};
    void* display{},*depth{},*strip{},*vignette{};
    graphics::Material* material{};
    PostprocessShader filter{},overbright{};
    BlendedShaderTarget target{};
    attrib::NativeAttributeAccess attributes;
    const Collection *worldLook{},*garageLook{},*cinematicLook{},*effect{};
    BlendedShaderParameters parameters{};
    NativeVisualTreatmentProducer producer;
    // 9018F4..901928, initialized by the original PC publication globals.
    float tuning[14]{.5f,.9f,.8f,.9f,1,.3f,.6f,.9f,1,.55f,.6f,.5f,.8f,.5f};
    float blend=1;
    float motionStrength=0;
    int counter=std::bit_cast<int>(platform::ReadNativeVisualTreatmentMode()),selection{};
    unsigned publishedTrailing{},stripReady{},stripCount=256;
    // The i686 publisher enables this branch independently of the VTMode
    // registry value, which is read without changing its DWORD bit pattern.
    unsigned char tuningEnabled=1,direct=1;
    gpu::PipelineState savedPipeline{};
    bool drawOk=true;
    ~State() {
        for(auto& p:fullSurfaces)Release(p);for(auto& p:fullTextures)Release(p);
        for(auto& p:reducedSurfaces)Release(p);for(auto& p:reducedTextures)Release(p);
        Release(strip);Release(display);Release(depth);
        if(material)graphics::ReleaseMaterial(material);
        if(filter.material)graphics::ReleaseMaterial(filter.material);
        if(overbright.material)graphics::ReleaseMaterial(overbright.material);
    }
    bool SecondPass() override { return graphics::TechniquePassCount(graphics::TechniqueAt(material,technique))==2; }
    unsigned technique{};
    BlendedShaderTarget& Target() override { return target; }
    void* OpenAttribute() override { return const_cast<Collection*>(effect); }
    unsigned AttributeWord(void* owner) override {
        const auto at=attributes.Value(*static_cast<Collection*>(owner),0x8bc39288u);
        return attributes.image.Range(at,4)?attributes.image.Word(at):0;
    }
    void CloseAttribute(void*) override {}
    unsigned PendingFlush() override { return AccumulationBuffer::PendingFlush(); }
    void* SourceTexture() override { return vignette; }
    std::array<unsigned,256> stripPixels{};
    volatile unsigned* Map(void*) override { return stripPixels.data(); }
    unsigned Unmap(void* texture,bool) override {
        graphics::ImageMapping mapped{};
        if(graphics::MapTexture(texture,0,&mapped,graphics::MapAccess::Write)<0){drawOk=false;return 0;}
        std::memcpy(mapped.bits,stripPixels.data(),sizeof(stripPixels));
        graphics::SubmitTextureWrite(texture,0);
        const bool ok=graphics::UnlockTexture(texture,0)>=0;drawOk=ok&&drawOk;return ok;
    }
    void* Surface(int i) override { return fullSurfaces[i]; }
    void* Display() override { return display; }
    void SetTarget(void* surface) override {
        drawOk=graphics::SetRenderTarget(device,0,surface)>=0 && drawOk;
    }
    void Begin(void* surface,unsigned& w,unsigned& h) override {
        graphics::ImageInfo info{};graphics::GetSurfaceInfo(surface,&info);w=info.size.width;h=info.size.height;
        SetTarget(surface);graphics::SetDepthSurface(device,nullptr);
        graphics::SetViewport(device,{0,0,w,h,0,1});
        unsigned passes;drawOk=graphics::BeginMaterial(material,&passes,0)>=0 && drawOk;
    }
    void BindSource(int i) override { graphics::MaterialSetTexture(material,graphics::FindMaterialParameter(material,"tex0"),fullTextures[i]); }
    void BindReduced() override { graphics::MaterialSetTexture(material,graphics::FindMaterialParameter(material,"tex1"),reducedTextures[0]); }
    void DisableDepthTest() override { graphics::SetPipelineProperty(device,gpu::PipelineProperty::DepthTest,0); }
    void ForgetVertexBuffer() override {}
    void Draw(unsigned pass,const BlendedVertex (&quad)[4]) override {
        // The PC declaration consumes a packed colour word at +12; BlendedQuad
        // deliberately carries the original 1.0f bit pattern in that cell.
        graphics::SetSurfaceVertexLayout(device,graphics::SurfaceVertexLayout::PositionColourUv2);
        drawOk=graphics::BeginMaterialPass(material,pass)>=0 && drawOk;
        drawOk=graphics::CommitMaterial(material)>=0 && drawOk;
        drawOk=graphics::SubmitVertices(device,gpu::Primitive::TriangleFan,4,quad,sizeof(BlendedVertex))>=0 && drawOk;
        graphics::EndMaterialPass(material);
    }
    void Finish() override {
        graphics::EndMaterial(material);graphics::SetRenderTarget(device,0,display);
        graphics::SetDepthSurface(device,depth);graphics::SetViewport(device,{0,0,width,height,0,1});
        graphics::SetPipelineState(device,savedPipeline);
    }
    static const float* Block(void* self,const void* collection,unsigned offset) {
        auto& image=static_cast<State*>(self)->attributes.image;
        return reinterpret_cast<const float*>(image.bytes.data()+static_cast<const Collection*>(collection)->base+offset);
    }
    static const float* Value(void* self,const void* collection,unsigned key,unsigned size) {
        auto& owner=*static_cast<State*>(self);const auto at=owner.attributes.Value(*static_cast<const Collection*>(collection),key);
        static const float zero[4]{};
        return owner.attributes.image.Range(at,size)?reinterpret_cast<const float*>(owner.attributes.image.bytes.data()+at):zero;
    }
    bool Load(const std::filesystem::path& root,std::string& error) {
        if(!attributes.image.Load(root/"GLOBAL/attributes.bin","db",error))return false;
        std::ifstream file(platform::BundledAssetPath("manifests/pc-visual-treatment.txt"));
        if(!file){error="cannot open PC visual treatment manifest";return false;}
        std::string line;unsigned found=0;
        while(std::getline(file,line)) {
            std::istringstream row(line);std::string kind;row>>kind;if(kind.empty()||kind[0]=='#')continue;
            if(kind=="vignette") {std::string name;if(!(row>>name)){error="invalid PC vignette binding";return false;}vignetteKey=TextureKey(name);continue;}
            unsigned owner,key;if(!(row>>std::hex>>owner>>key)){error="invalid PC visual treatment binding";return false;}
            const auto* c=attributes.image.Find(owner,key);
            if(!c||!attributes.image.Range(c->base,owner==0x339f7d3du?0xe0:0x50)){error="missing PC visual treatment collection";return false;}
            if(kind=="world"){worldLook=c;found|=1;}else if(kind=="garage"){garageLook=c;found|=2;}
            else if(kind=="cinematic"){cinematicLook=c;found|=8;}
            else if(kind=="effect"){effect=c;found|=4;}else{error="unknown PC visual treatment binding";return false;}
        }
        if(found!=15||!vignetteKey){error="incomplete PC visual treatment bindings";return false;}
        if(!producer.LoadBaseline(attributes,platform::BundledAssetPath("manifests/visual-treatment-bindings.txt"),error))return false;
        return true;
    }
    bool Materials(std::string& error) {
        if(materialsReady)return true;
        if(graphics::CreateMaterial(device,"visualtreatment",nullptr,&material)<0 ||
           graphics::CreateMaterial(device,"filter",nullptr,&filter.material)<0){error="cannot create PC visual treatment materials";return false;}
        for(unsigned i=0;i<graphics::TechniqueCount(material);++i) {
            auto* t=graphics::TechniqueAt(material,i);
            if(graphics::ValidateMaterialTechnique(material,t)>=0 && graphics::SelectTechnique(material,t)>=0){technique=i;break;}
        }
        target.material=material;
        const char* names[]{"BlackBloomIntensity","ColourBloomIntensity","ColourBloomTint","Desaturation",
            "DetailMapIntensity","VisualEffectBrightness","VisualEffectVignette","VisualEffectRadialBlur",
            "RadialBlurOffset","BlackBloomIntensity_0","BlackBloomIntensity_1","Desaturation_0","Desaturation_1","tex2","spline"};
        for(unsigned i=0;i<std::size(names);++i)target.handles[i]=graphics::FindMaterialParameter(material,names[i]);
        filter.prepare=PrepareFilter;filter.finish=FinishFilter;
        filter.weights=graphics::FindMaterialParameter(filter.material,"FilterWeights");
        filter.samples=graphics::FindMaterialParameter(filter.material,"ColorWriteMode");
        filter.alphaStates=graphics::FindMaterialParameter(filter.material,"BlendState");
        for(unsigned i=0;i<4;++i){const auto name="FilterTexture"+std::to_string(i);filter.textures[31+i]=graphics::FindMaterialParameter(filter.material,name.c_str());}
        // ShaderRegistry12 is the original OverBright contrast pass used by
        // FrameCompositor6DC040 before its two horizontal/vertical filters.
        if(graphics::CreateMaterial(device,"overbright",nullptr,&overbright.material)<0){error="cannot create native PC overbright material";return false;}
        overbright.prepare=FinishFilter;overbright.finish=FinishFilter;
        overbright.weights=graphics::FindMaterialParameter(overbright.material,"FilterWeights");
        overbright.alphaStates=graphics::FindMaterialParameter(overbright.material,"BlendState");
        overbright.tapVector=graphics::FindMaterialParameter(overbright.material,"OverBrightGreyScale");
        overbright.tapLevel=graphics::FindMaterialParameter(overbright.material,"OverBrightOffset");
        for(unsigned i=0;i<4;++i){const auto name="FilterTexture"+std::to_string(i);overbright.textures[31+i]=graphics::FindMaterialParameter(overbright.material,name.c_str());}
        if(graphics::CreateImage(device,{{256,1},gpu::Format::BGRA8},&strip)<0){error="cannot create PC colour strip";return false;}
        materialsReady=true;return true;
    }
    bool materialsReady=false;
    unsigned vignetteKey{};
    bool Targets(unsigned w,unsigned h,std::string& error) {
        if(w==width&&h==height)return true;
        for(auto& p:fullSurfaces)Release(p);for(auto& p:fullTextures)Release(p);
        for(auto& p:reducedSurfaces)Release(p);for(auto& p:reducedTextures)Release(p);
        for(unsigned i=0;i<6;++i) {
            const gpu::ImageDesc desc{{i<2?w:std::max(1u,w/4),i<2?h:std::max(1u,h/4)},gpu::Format::BGRA8,1,1,1,true};
            void*& texture=i<2?fullTextures[i]:reducedTextures[i-2];
            void*& surface=i<2?fullSurfaces[i]:reducedSurfaces[i-2];
            if(graphics::CreateImage(device,desc,&texture)<0 || graphics::GetTextureSurface(texture,0,&surface)<0){error="cannot create PC postprocess targets";return false;}
        }
        width=w;height=h;return true;
    }
    bool Parameters(bool garage,bool cinematic,bool primaryBlendActive,std::string& error) {
        if(!garage&&!cinematic){
            const auto subject=ReadNativeVisualTreatmentSubject(device);
            const NativeVisualTreatmentInput input{NativeVisualTreatmentKind::Dynamic,
                copy::publishedWorldClockTicks,copy::publishedWallClockTicks,sim::worldClockState.seconds,
                sim::cinematicDirectorStorage.director!=nullptr,primaryBlendActive,subject.recoveringTime,
                subject.perpetrator,subject.engineNitrousActive};
            if(!producer.Update(input,error))return false;
            parameters={};const auto channels=producer.Channels();
            std::memcpy(&parameters,channels.data(),channels.size_bytes());return true;
        }
        const auto* look=cinematic?cinematicLook:(garage?garageLook:worldLook);
        // Fixed look 73E2F0 and the zero-heat 74BC20 branch share these
        // authored channels. Scene kind 2 selects the fixed cinematic collection.
        parameters={};
        const auto copy=[&](unsigned to,unsigned from,unsigned size){std::memcpy(reinterpret_cast<char*>(&parameters)+to,Block(this,look,from),size);};
        copy(0x10,0x40,0x40);copy(0x50,0x80,0x40);copy(0xb0,0,0x40);
        copy(0xa0,0xc0,16);copy(0x90,0xdc,4);copy(0x94,0xd0,4);copy(0x98,0xd4,4);copy(0x170,0xd8,4);
        return true;
    }
    bool Motion(platform::frontend::Window& window,const camera::CameraFrame& camera,
                bool permission,unsigned dofDetail,std::string& error) {
        drawOk=true;
        struct LazyPasses final : MotionBlurPasses {
            State& owner;platform::frontend::Window& window;std::string& error;
            PostprocessMaterialState materials{};PostprocessPassState pass{};
            BorrowedPostprocessTargets targets{};
            std::optional<PostprocessMaterialSink> sink;
            std::optional<BorrowedMotionBlurPasses> borrowed;
            gpu::PipelineState pipeline{};bool active=false;
            LazyPasses(State& s,platform::frontend::Window& w,std::string& e):owner(s),window(w),error(e){}
            ~LazyPasses(){Restore();}
            void CopyScene() override {
                //6DBB20 has already resolved speed/level before its first GPU call.
                if(!owner.Materials(error)||!owner.Targets(window.Width(),window.Height(),error)) {
                    owner.drawOk=false;return;
                }
                Release(owner.display);Release(owner.depth);
                if(graphics::GetBackBuffer(owner.device,&owner.display)<0 ||
                   graphics::GetDepthSurface(owner.device,&owner.depth)<0) {
                    error="cannot borrow PC motion-blur primary view";owner.drawOk=false;return;
                }
                pipeline=graphics::GetPipelineState(owner.device);active=true;
                owner.drawOk=graphics::SetPipelineProperty(owner.device,gpu::PipelineProperty::DepthTest,0)>=0&&owner.drawOk;
                owner.drawOk=graphics::SetPipelineProperty(owner.device,gpu::PipelineProperty::DepthWrite,0)>=0&&owner.drawOk;
                materials.device=owner.device;materials.shaders[11]=&owner.filter;
                materials.restoredTarget=owner.display;materials.restoredDepth=owner.depth;
                materials.restoredViewport={0,0,owner.width,owner.height,0,1};materials.flush=Flush;
                pass.displayWidth=owner.width;pass.displayHeight=owner.height;
                targets={owner.device,owner.display,
                    {nullptr,owner.fullSurfaces[0],owner.fullSurfaces[1]},
                    {nullptr,owner.fullTextures[0],owner.fullTextures[1]},false};
                sink.emplace(materials);borrowed.emplace(targets,pass,*sink,&owner.drawOk);
                if(owner.drawOk)borrowed->CopyScene();
            }
            void FourTaps(unsigned index,float(&weights)[4],float(&corners)[4]) override {
                if(borrowed&&owner.drawOk)borrowed->FourTaps(index,weights,corners);
            }
            void Compose(unsigned colour,unsigned source,unsigned destination) override {
                if(borrowed&&owner.drawOk)borrowed->Compose(colour,source,destination);
            }
            void Restore() {
                if(!active)return;
                active=false;
                owner.drawOk=graphics::SetRenderTarget(owner.device,0,owner.display)>=0&&owner.drawOk;
                owner.drawOk=graphics::SetDepthSurface(owner.device,owner.depth)>=0&&owner.drawOk;
                owner.drawOk=graphics::SetViewport(owner.device,{0,0,owner.width,owner.height,0,1})>=0&&owner.drawOk;
                owner.drawOk=graphics::SetPipelineState(owner.device,pipeline)>=0&&owner.drawOk;
            }
        } passes(*this,window,error);
        NativePcMotionFrame captured;
        //6DBB20 reads the PREVIOUS completed74C000 publication at+178.
        captured.Capture(camera,parameters.trailing,motionStrength,permission,dofDetail,
            AccumulationBuffer::PendingFlush()!=0);
        RenderMotionBlur(captured.frame,passes);motionStrength=captured.frame.strength;
        passes.Restore();
        if(!drawOk){if(error.empty())error="cannot render PC motion blur";return false;}
        return true;
    }
    bool Render(platform::frontend::Window& window,TextureArchive& textures,std::string& error) {
        if(!Materials(error)||!Targets(window.Width(),window.Height(),error))return false;
        vignette=textures.Image(vignetteKey);
        if(!vignette){error="PC visual treatment vignette texture is not loaded";return false;}
        Release(display);Release(depth);
        if(graphics::GetBackBuffer(device,&display)<0 || graphics::GetDepthSurface(device,&depth)<0){error="cannot borrow PC postprocess view";return false;}
        savedPipeline=graphics::GetPipelineState(device);drawOk=true;selection=0;
        graphics::SetPipelineProperty(device,gpu::PipelineProperty::DepthTest,0);
        graphics::SetPipelineProperty(device,gpu::PipelineProperty::DepthWrite,0);
        PostprocessMaterialState materials{};materials.device=device;materials.shaders[11]=&filter;materials.shaders[12]=&overbright;
        materials.restoredTarget=display;materials.restoredDepth=depth;materials.restoredViewport={0,0,width,height,0,1};materials.flush=Flush;
        PostprocessMaterialSink sink(materials);PostprocessPassState pass{};pass.displayWidth=width;pass.displayHeight=height;
        struct CheckedFilters final : SurfaceFilterServices {
            State& owner;PostprocessPassState& pass;PostprocessPassSink& sink;
            CheckedFilters(State& o,PostprocessPassState& p,PostprocessPassSink& s):owner(o),pass(p),sink(s){}
            void Tap(void* target,void* source,int count,const FullscreenTap* taps,int mode) override {
                owner.drawOk=RenderTapPass(pass,sink,target,source,count,taps,mode)>=0&&owner.drawOk;
            }
            void Copy(void* source,void* target) override {
                owner.drawOk=graphics::CopySurface(owner.device,source,target)>=0&&owner.drawOk;
            }
            void ColourMask(unsigned mask) override {graphics::SetPipelineProperty(owner.device,gpu::PipelineProperty::ColourMask,mask);}
        } service(*this,pass,sink);
        const bool visualTreatment=platform::ReadNativeVisualTreatmentEnabled();
        const unsigned char bright=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::OverBright)!=0;
        direct=bright?0:1;
        void* unused{};const int grade=visualTreatment?1:0,option=0,repetitions=2;const unsigned char disabled=0;
        SurfaceFilterState filters{service,reducedSurfaces,reducedTextures,fullSurfaces,fullTextures,display,
            unused,unused,unused,unused,selection,grade,disabled,option,bright,repetitions};
        // 6DBEC0 resolve/downsample, 6DBFE0 separable bloom, then the PC
        // BlendedPassRenderer. All reads happen before the first UI draw.
        SurfaceFilterPasses::ResolveScene(filters);
        if(visualTreatment)SurfaceFilterPasses::FilterRepeatedly(filters);
        BlendedShaderEnvironment environment{*this,tuningEnabled,blend,counter,tuning,publishedTrailing,
            stripReady,strip,stripCount,*this};
        if(visualTreatment)RenderBlendedFrame(selection,direct,*this,environment,parameters);
        if(bright) {
            struct Compositor final : FrameCompositorServices {
                State& owner;PostprocessPassState& pass;PostprocessPassSink& sink;
                Compositor(State& o,PostprocessPassState& p,PostprocessPassSink& s):owner(o),pass(p),sink(s){}
                FrameCompositorView View() override {return {false,0};}
                void BlendColour(unsigned colour) override {graphics::SetPipelineProperty(owner.device,gpu::PipelineProperty::BlendColour,colour);}
                void Panel(void* target,void* const* textures,const unsigned* tint,unsigned source) override {
                    owner.drawOk=RenderPanelPass(pass,sink,target,1,textures,tint,1,source,2,~0u)>=0&&owner.drawOk;
                }
                void Restore() override {
                    graphics::SetRenderTarget(owner.device,0,owner.display);
                    graphics::SetDepthSurface(owner.device,owner.depth);
                    graphics::SetViewport(owner.device,{0,0,owner.width,owner.height,0,1});
                    graphics::SetPipelineState(owner.device,owner.savedPipeline);
                }
            } compositor(*this,pass,sink);
            const int tint=0;const float blendScale=1;
            FrameCompositorState frame{filters,compositor,unused,nullptr,tint,blendScale};
            const unsigned char composite=1;
            FrameCompositor::Render(composite,frame);
        }
        if(!drawOk){error="cannot render PC visual treatment";return false;}
        return true;
    }
};
NativePcVisualTreatment::NativePcVisualTreatment()=default;
NativePcVisualTreatment::~NativePcVisualTreatment()=default;
bool NativePcVisualTreatment::RenderMotion(platform::frontend::Window& window,const std::filesystem::path& root,
        const camera::CameraFrame& camera,bool permission,unsigned dofDetail,std::string& error) {
    if(platform::render::native::ActiveGraphicsProfile(window.Device())!=GraphicsProfile::PC)return true;
    // 6DE300 keeps all three gates outside6DBB20. Permission is a numeric
    // strength target inside that renderer, never a gate for speed blur.
    if(!MotionBlurEnabled() || !platform::ReadNativeMotionBlurEnabled() || copy::data_008F9218==0)return true;
    if(!state_) {auto state=std::make_unique<State>();state->device=window.Device();if(!state->Load(root,error))return false;state_=std::move(state);}
    return state_->Motion(window,camera,permission,dofDetail,error);
}
bool NativePcVisualTreatment::Render(platform::frontend::Window& window,const std::filesystem::path& root,
    TextureArchive& textures,bool garage,std::string& error,bool cinematic,bool primaryBlendActive) {
    if(platform::render::native::ActiveGraphicsProfile(window.Device())!=GraphicsProfile::PC)return true;
    // Late publication also runs with colour grading disabled: motion consumes
    // these channels at its earlier scene stage on the following frame.
    if(!state_) {auto state=std::make_unique<State>();state->device=window.Device();if(!state->Load(root,error))return false;state_=std::move(state);}
    if(!state_->Parameters(garage,cinematic,primaryBlendActive,error))return false;
    // SceneRenderer::ComposeFrame gates both bloom filtering (6DBFE0) and
    // the blended pass on g_VisualTreatment. Other scene passes have separate owners.
    if(!platform::ReadNativeVisualTreatmentEnabled() &&
       !platform::ReadNativeVideoDetail(platform::NativeVideoDetail::OverBright))return true;
    return state_->Render(window,textures,error);
}
}
#else
namespace nfs::render {
struct NativePcVisualTreatment::State {};
NativePcVisualTreatment::NativePcVisualTreatment()=default;
NativePcVisualTreatment::~NativePcVisualTreatment()=default;
bool NativePcVisualTreatment::RenderMotion(platform::frontend::Window&,const std::filesystem::path&,const camera::CameraFrame&,bool,unsigned,std::string&){return true;}
bool NativePcVisualTreatment::Render(platform::frontend::Window&,const std::filesystem::path&,TextureArchive&,bool,std::string&,bool,bool){return true;}
}
#endif
