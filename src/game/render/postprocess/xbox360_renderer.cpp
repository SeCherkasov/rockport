#include "game/render/postprocess/xbox360_exposure.h"
#include "game/render/postprocess/xbox360_renderer.h"
#include "platform/render/native.h"
#include <array>
#include <cstring>
#include "core/config.h"
#include "platform/perf_capture.h"
#include "platform/win32/render_fp_environment.h"
#include <unordered_map>
#include "platform/render/material_assets.h"
#include "game/render/textures/surface_binding.h"
#include "game/render/textures/postprocess_targets.h"
#include "game/render/shaders/shader_texture_state.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/shaders/xbox360_exclusive.h"
#include "game/render/scene/xbox360_geometry_overlay.h"
#include "game/render/postprocess/xbox360_rain.h"
#include "game/render/textures/profile_textures.h"
#include "game/render/scene/scene_view.h"
#include "game/camera/views/camera_frame.h"
#include "game/render/textures/xbox360_volume.h"
#include "game/math/scalar/random_state.h"
#include "game/render/postprocess/xbox360_motion.h"
#include "game/render/postprocess/motion_blur_permission.h"
#include "game/render/postprocess/visual_treatment.h"
#include "game/render/postprocess/colour_treatment_renderer.h"
#include "game/render/passes/effect_draw_queue.h"
#include "game/render/lighting/xbox360_environment.h"
#include "game/runtime/frame_time.h"
#include "game/render/profiles/graphics_profile_runtime.h"
#include "game/runtime/flow/manager.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"
#include "core/log.h"
#include <memory>
#include <cerrno>
#include <bit>

namespace nfs::render::xbox360 {
void CaptureMotionControls(MotionInputs& input, bool optionEnabled,
                           const void* ringSentinel, const void* lastMoverNode) {
    input.cameraMoverSuppressesBias = false;
    const auto node = reinterpret_cast<std::uintptr_t>(lastMoverNode);
    if (lastMoverNode != ringSentinel && node != 0 && node != 4) {
        auto* const mover = reinterpret_cast<unsigned char*>(node - 4);
        unsigned kind;
        std::memcpy(&kind, mover + 0xc, sizeof(kind));
        if (kind == 1) {
            // SceneView's embedded ring node begins four bytes into its mover.
            // The existing camera mode query consumes the same callback's AL.
            using Query = unsigned char __attribute__((thiscall)) (void*);
            void* table;
            std::memcpy(&table, mover, sizeof(table));
            Query* query;
            std::memcpy(&query, static_cast<unsigned char*>(table) + 0x24, sizeof(query));
            input.cameraMoverSuppressesBias = query(mover) != 0;
        }
    }
    input.enabled = optionEnabled && NISMotionBlurPermission() != 0;
}


namespace {
namespace gpu=platform::render::gpu;
namespace native=platform::render::native;
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
struct Owner {
    void* handle;
    ProfileTreatment treatment;
    gpu::Extent size{};
    unsigned samples=1;
    // ASI10053e74 starts at float bits3e051eb8 before the first HDR readback;
    // the preceding car-reflection pass consumes this initial state too.
    AdaptationState adaptation{0.13f,true};
    std::array<std::uint32_t,4096> luminance{};
    std::unique_ptr<Xbox360VolumeTextures> volumes;
    std::unique_ptr<ExclusiveShaderBank> exclusive;
    std::unique_ptr<RainOwner> rain;
    void* sceneTexture=nullptr;
    void* sceneSurface=nullptr;
    void* depthTexture=nullptr;
    void* depthSurface=nullptr;
    void* sceneResolveTexture=nullptr;
    void* sceneResolveSurface=nullptr;
    void* depthResolveTexture=nullptr;
    void* depthResolveSurface=nullptr;
    void* colourResolveTexture=nullptr;
    void* colourResolveSurface=nullptr;
    SurfaceBinding* binding=nullptr;
    void* savedColour=nullptr;
    void* savedDepth=nullptr;
    void* vignette=nullptr;
    void* savedBackbuffer=nullptr;
    std::array<void*,6> bankTextures{},bankSurfaces{},bankSources{},savedTextures{},savedSurfaces{};
    bool bankCommitted=false;
    bool bankInitialized=false;
    void RestoreBinding() {
        if(binding) { binding->colour=savedColour; binding->depth=savedDepth; binding=nullptr; }
        if(bankCommitted) {
            NFS_OBJ(bss_00982A28)=savedBackbuffer;
            for(unsigned i=0;i<2;++i) {
                *reinterpret_cast<void**>(shader_texture_state::TextureAddress(i))=savedTextures[i];
                *reinterpret_cast<void**>(shader_texture_state::SurfaceAddress(i))=savedSurfaces[i];
            }
            for(unsigned i=0;i<4;++i) {
                PostprocessTargets::ReducedTextures()[i]=savedTextures[i+2];
                PostprocessTargets::ReducedSurfaces()[i]=savedSurfaces[i+2];
            }
            bankCommitted=false;
        }
    }
    void Reset() {
        RestoreBinding(); treatment.Reset(); size={}; adaptation={0.13f,true}; bankInitialized=false;
        if(volumes) volumes->ResetResources();
        if(exclusive) exclusive->Reset();
        rain.reset();
        for(void** object:{&sceneSurface,&depthSurface,&sceneTexture,&depthTexture,
                          &sceneResolveSurface,&sceneResolveTexture,&depthResolveSurface,&depthResolveTexture,
                          &colourResolveSurface,&colourResolveTexture})
            if(*object) { native::ReleaseObject(*object); *object=nullptr; }
        for(unsigned i=0;i<6;++i) {
            if(bankSurfaces[i]) native::ReleaseObject(bankSurfaces[i]);
            if(bankTextures[i]) native::ReleaseObject(bankTextures[i]);
            bankSurfaces[i]=bankTextures[i]=bankSources[i]=nullptr;
        }
    }
};
std::unordered_map<void*,Owner*>*& OwnerStorage() {
    // Native destruction, rather than static destructor order, releases GPU objects.
    static std::unordered_map<void*,Owner*>* owners=nullptr;
    return owners;
}
std::unordered_map<void*,Owner*>& Owners() {
    static auto* owners=[] {
        auto* value=new std::unordered_map<void*,Owner*>;
        OwnerStorage()=value;
        return value;
    }();
    return *owners;
}
void Lifecycle(void* payload, bool destroy) {
    auto* owner=static_cast<Owner*>(payload);
    owner->Reset();
    if(destroy) { Owners().erase(owner->handle); delete owner; }
}
struct Invocation {
    Owner& owner;
    const ShaderCode& code;
    const NativeFrame& frame;
    const LiveParameters& parameters;
    unsigned short callerCw;
};


unsigned HdrWord(const float* value) {
    unsigned word;
    std::memcpy(&word,value,sizeof(word));
    return word;
}

// Capture-only locals stay outside the ordinary adaptation call site.
__attribute__((noinline)) void CaptureAdaptation(Owner& owner, const LiveParameters& p) {
    const unsigned firstBefore=owner.adaptation.firstFrame;
    const unsigned previous=HdrWord(&owner.adaptation.luminance);
    if(p.flowState==1 || p.flowState==4 || p.flowState==5) owner.adaptation.firstFrame=true;
    const unsigned firstReset=owner.adaptation.firstFrame;
    const float current=CalculateLuminance(owner.luminance,p.flowState);
    AdaptLuminance(owner.adaptation,current,p.deltaSeconds,p.overrideLuminance);
    const unsigned currentWord=HdrWord(&current),adapted=HdrWord(&owner.adaptation.luminance);
    const unsigned delta=HdrWord(&p.deltaSeconds),overrideWord=HdrWord(&p.overrideLuminance);
    const unsigned middle=HdrWord(&p.middleGray);
    // Logging must not leak CRT FP flags into the remaining treatment work.
    platform::render::detail::ScopedNativeFpEnvironment saved;
    const auto& frame=platform::perf::CurrentFrame();
    LogInfo("HDR_ADAPT frame=%016llx stamp=%08x profile=%08x context_profile=%08x owner=%p flow=%08x measure=%08x active=%08x first_before=%08x first_reset=%08x first_after=%08x current=%08x previous=%08x adapted=%08x delta=%08x override=%08x middle=%08x",
        static_cast<unsigned long long>(frame.frame),frame.renderStamp,
        static_cast<unsigned>(GraphicsProfile::Xbox360),frame.profile,owner.handle,p.flowState,
        unsigned(p.flowState!=1 && p.flowState!=4 && p.flowState!=5),unsigned(p.look.activeTreatment),
        firstBefore,firstReset,unsigned(owner.adaptation.firstFrame),currentWord,
        previous,adapted,delta,overrideWord,middle);
}

__attribute__((noinline)) void CaptureCoefficients(const Owner& owner, const LiveParameters& p,
        const TreatmentParameters& visual, const HdrParameters& hdr) {
    const unsigned adapted=HdrWord(&owner.adaptation.luminance),visualW=HdrWord(&visual.visual.w);
    const unsigned hdrY=HdrWord(&visual.hdr.y),toneY=HdrWord(&hdr.tone.y);
    platform::render::detail::ScopedNativeFpEnvironment saved;
    const auto& frame=platform::perf::CurrentFrame();
    LogInfo("HDR_COEFFICIENTS frame=%016llx stamp=%08x profile=%08x context_profile=%08x owner=%p flow=%08x adapted=%08x visual_w=%08x hdr_y=%08x tone_y=%08x",
        static_cast<unsigned long long>(frame.frame),frame.renderStamp,
        static_cast<unsigned>(GraphicsProfile::Xbox360),frame.profile,owner.handle,p.flowState,
        adapted,visualW,hdrY,toneY);
}

bool Record(gpu::Device& device, std::span<const gpu::Surface> surfaces, void* payload) {
    auto& call=*static_cast<Invocation*>(payload);
    if(surfaces.size()!=(call.frame.depthSource?5u:4u)) return false;
    for(const auto& surface:surfaces)
        if(!surface.image || surface.level!=0 || surface.layer!=0) return false;
    auto& scene=*surfaces[0].image;
    const auto size=scene.desc.size;
    const auto& depth=*surfaces[1].image;
    if(scene.desc.format!=gpu::Format::BGRA8 || scene.desc.samples!=1 ||
       depth.desc.samples!=1 || depth.desc.size.width!=size.width || depth.desc.size.height!=size.height ||
       (depth.desc.format!=gpu::Format::Depth16 && depth.desc.format!=gpu::Format::Depth24Stencil8 &&
        depth.desc.format!=gpu::Format::R32F && depth.desc.format!=gpu::Format::RGBA16F &&
        depth.desc.format!=gpu::Format::RGBA32F) ||
       surfaces[3].image->desc.size.width!=size.width || surfaces[3].image->desc.size.height!=size.height)
        return false;
    auto& owner=call.owner;
    if(owner.size.width!=size.width || owner.size.height!=size.height) return false;
    const auto& p=call.parameters;
    // CalculateLuminance returns zero before reading pixels in these states.
    // Keep HDR source production and adaptation, omitting only the unused
    // measurement draw and its synchronous GPU readback.
    const bool measure=p.flowState!=1 && p.flowState!=4 && p.flowState!=5;
    Kernels kernels{};
    const auto hdrSize=HdrBaseExtent(size);
    kernels.defocus=Gaussian13Kernel(hdrSize.width/4,hdrSize.height/4);
    Bloom16Kernels(static_cast<float>(size.width),kernels.bloomHorizontal,kernels.bloomVertical);
    FrameInputs frame{surfaces[0].image,surfaces[1].image,surfaces[2].image,call.frame.vertices};
    auto earlyVisual=p.visual;
    SetDepthOfFieldParameters(earlyVisual,p.cameraB4,p.cameraB8);
    const DefocusPreparation early{frame,earlyVisual,kernels,
        call.frame.depthSource?surfaces[4]:gpu::Surface{},surfaces[1],false};
    native::SetPerfPass(owner.handle,::nfs::platform::perf::Pass::Luminance);
    const bool capture=PerfCaptureEnabled();
    GpuExposureInputs exposure{};
    const bool gpuExposure=PrepareFrameExposure(owner.treatment,owner.adaptation,p,
        !capture && ConfiguredRenderBackend()==RenderBackend::Vulkan && call.callerCw==0x007f,exposure);
    if(!gpuExposure) {
        if(!owner.treatment.SynchronizeExposure(owner.adaptation)) return false;
        owner.treatment.InvalidateGpuExposure();
    }
    if(!owner.treatment.ReadLuminance(scene,owner.luminance,measure,&early,gpuExposure?&exposure:nullptr)) return false;
    if(capture) CaptureAdaptation(owner,p);
    else if(!gpuExposure) {
        // ASI1003659f..100365b3 resets adaptation before the menu/loading update.
        if(p.flowState==1 || p.flowState==4 || p.flowState==5) owner.adaptation.firstFrame=true;
        AdaptLuminance(owner.adaptation,CalculateLuminance(owner.luminance,p.flowState),
            p.deltaSeconds,p.overrideLuminance);
    }
    TreatmentParameters visual=p.visual;
    auto look=p.look;
    look.middleGray=p.middleGray;
    look.adaptedLuminance=owner.adaptation.luminance;
    SetVisualLookParameters(visual,look);
    SetDepthOfFieldParameters(visual,p.cameraB4,p.cameraB8);
    HdrParameters hdr{};
    hdr.tone.w=p.bloomScale;
    SetHdrParameters(visual,hdr,p.middleGray,owner.adaptation.luminance,p.brightThreshold,p.bloomScale);
    visual.hdr.z=p.bloomScale;
    if(capture) CaptureCoefficients(owner,p,visual,hdr);

    native::SetPerfPass(owner.handle,::nfs::platform::perf::Pass::Postprocess);
    if(!owner.treatment.Render(frame,visual,kernels,hdr.tone)) return false;
    // Stop sampling before copying the final attachment into the native target.
    for(unsigned slot=0;slot<32;++slot) device.SetTexture(slot,nullptr);
    return surfaces[3].image->desc.samples>1 ?
        owner.treatment.Present(*owner.treatment.Output(),surfaces[3]) :
        device.Copy({owner.treatment.Output()},nullptr,surfaces[3],nullptr,false);
}
} // namespace

void ReleaseGameResources(void* nativeDevice) {
    auto* owners=OwnerStorage();
    if(!owners) return;
    const auto found=owners->find(nativeDevice);
    if(found!=owners->end()) found->second->Reset();
}

bool RenderNativeFrame(void* nativeDevice, const ShaderCode& code,
                       const NativeFrame& frame, const LiveParameters& parameters) {
    if(!nativeDevice || native::ActiveGraphicsProfile(nativeDevice)!=GraphicsProfile::Xbox360 ||
       !frame.depthEncodingVerified ||
       !frame.scene || !frame.encodedDepth || !frame.vignette || !frame.destination ||
       code.hdrVertex.empty() || code.hdrFragment.empty() ||
       code.treatmentVertex.empty() || code.treatmentFragment.empty()) return false;
    auto& owners=Owners();
    auto found=owners.find(nativeDevice);
    Owner* owner;
    if(found==owners.end()) {
        owner=new Owner{nativeDevice};
        if(native::SetProfileLifecycleCallback(nativeDevice,&Lifecycle,owner)!=0) { delete owner; return false; }
        owners.emplace(nativeDevice,owner);
    } else owner=found->second;
    unsigned short callerCw=0;
    asm volatile("fnstcw %0" : "=m"(callerCw));
    Invocation invocation{*owner,code,frame,parameters,callerCw};
    void* handles[]{frame.scene,frame.encodedDepth,frame.vignette,frame.destination,frame.depthSource};
    // RunImagePass pins every handle and invalidates the destination's native
    // CPU shadow before recording. A null optional source preserves old callers.
    return native::RunImagePass(nativeDevice,std::span<void* const>(handles,frame.depthSource?5u:4u),&Record,&invocation)==0;
}
namespace {
template<class T> T Read(const void* object,unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(object)+offset);
}
ShaderCode TreatmentCode() {
    const auto shaders=platform::render::assets::XboxShaders();
    if(shaders.size()<10) return {};
    const bool vulkan=ConfiguredRenderBackend()==RenderBackend::Vulkan;
    auto code=[&](unsigned i) { return vulkan?shaders[i].vulkan:shaders[i].opengl; };
    return {code(6),code(7),code(8),code(9)}; // combined catalogue121..124
}
Owner* AcquireOwner(void* device) {
    auto& owners=Owners();
    auto found=owners.find(device);
    if(found!=owners.end()) return found->second;
    auto* owner=new Owner{device};
    if(native::SetProfileLifecycleCallback(device,&Lifecycle,owner)!=0) { delete owner; return nullptr; }
    owners.emplace(device,owner);
    return owner;
}
bool ImagePair(void* device,gpu::Extent extent,gpu::Format format,void*& texture,void*& surface,
               unsigned samples=1) {
    gpu::ImageDesc description{extent,format};
    description.target=true;
    description.samples=samples;
    return native::CreateImage(device,description,&texture)==0 &&
           native::GetTextureSurface(texture,0,&surface)==0;
}
bool TreatmentEnabled() {
    return Global<int>(NFS_AT(data_00901828))!=0 && ColourTreatmentRenderer::Enabled();
}
void* SourceTexture(unsigned index) {
    return index<2?shader_texture_state::Texture(index):PostprocessTargets::ReadReducedTexture(index-2);
}
void* SourceSurface(unsigned index) {
    return index<2?shader_texture_state::Surface(index):PostprocessTargets::ReadReducedSurface(index-2);
}
struct PrepareInvocation {Owner& owner;const ShaderCode& code;gpu::Extent extent;};
bool PrepareTreatment(gpu::Device& device,std::span<const gpu::Surface> surfaces,void* payload) {
    if(surfaces.size()!=2 || !surfaces[0].image || !surfaces[1].image ||
       surfaces[0].image->desc.samples!=1 || surfaces[1].image->desc.samples!=1) return false;
    auto& call=*static_cast<PrepareInvocation*>(payload);
    if(!call.owner.treatment.Prepare(device,call.extent,call.code)) return false;
    call.owner.size=call.extent;
    return true;
}
bool PresentTreatment(gpu::Device&,std::span<const gpu::Surface> surfaces,void* payload) {
    if(surfaces.size()!=2 || !surfaces[0].image || !surfaces[1].image) return false;
    return static_cast<Owner*>(payload)->treatment.Present(*surfaces[0].image,surfaces[1]);
}
} // namespace

void* NormalVolumeTexture(void* device) {
    auto found=Owners().find(device);
    return found!=Owners().end() && found->second->volumes?found->second->volumes->NormalTexture():nullptr;
}
void* NoiseVolumeTexture(void* device) {
    auto found=Owners().find(device);
    return found!=Owners().end() && found->second->volumes?found->second->volumes->NoiseTexture():nullptr;
}
RainOwner* GetRainOwner(void* device) {
    const auto found=Owners().find(device);
    return found==Owners().end()?nullptr:found->second->rain.get();
}
bool ReadProfileAdaptedLuminance(void* device,float& value) {
    const auto found=Owners().find(device);
    if(found==Owners().end()) return false;
    if(found->second->treatment.HasPendingExposure()) {
    const int savedErrno=errno;
    bool synchronized;
    {
        platform::render::detail::ScopedNativeFpEnvironment fp;
        synchronized=found->second->treatment.SynchronizeExposure(found->second->adaptation);
    }
    errno=savedErrno;
    if(!synchronized) return false;
    }
    value=found->second->adaptation.luminance;
    return true;
}
GeometryShaderBinding ResolveGeometryShader(void* device,const GeometrySource& source,unsigned incomingType) {
    // Existing PC records retain their exact registry owner and declaration.
    if(source.profile==GraphicsProfile::PC ||
       (source.profile==GraphicsProfile::Xbox360 && source.generation!=0 &&
        (incomingType<24 || incomingType>28))) {
        if(incomingType>=ShaderRegistry::SlotCount) return {};
        return {ShaderRegistry::Read(incomingType),source.generation,0};
    }
    const auto found=Owners().find(device);
    return found!=Owners().end() && found->second->exclusive ?
        found->second->exclusive->Resolve(source,incomingType):GeometryShaderBinding{};
}
bool IsGeometryShaderBindingCurrent(void* device,const GeometryShaderBinding& binding) {
    if(binding.ownerGeneration==0) {
        for(unsigned i=0;i<ShaderRegistry::SlotCount;++i)
            if(binding.shader==ShaderRegistry::Read(i)) return binding.shader!=nullptr;
        return false;
    }
    const auto found=Owners().find(device);
    return found!=Owners().end() && found->second->exclusive &&
        found->second->exclusive->IsCurrent(binding);
}

native::ProfilePreparation PrepareProfileTargets(void* device) {
    using Result=native::ProfilePreparation;
    auto* current=static_cast<SurfaceBinding*>(SceneViewRegistry::Primary().unknown60);
    void* const treatment=VisualTreatment::Publication();
    if(!device || !current) return Result::Pending;
    auto& binding=*current;
    if(!binding.colour || !binding.depth || binding.width<=0 || binding.height<=0) return Result::Pending;
    const bool treatmentEnabled=TreatmentEnabled();
    if(treatmentEnabled && !treatment) return Result::Pending;
    void* const record=treatment?Read<void*>(treatment,0x1f0):nullptr;
    void* const textureInfo=record?Read<void*>(record,0):nullptr;
    void* const vignette=textureInfo?Read<void*>(textureInfo,0x18):nullptr;
    if(treatmentEnabled && !vignette) return Result::Pending;
    const auto code=TreatmentCode();
    if(code.hdrVertex.empty() || code.hdrFragment.empty() ||
       code.treatmentVertex.empty() || code.treatmentFragment.empty()) {
        LogWarn("Xbox target preparation failed: treatment shader code is missing");
        return Result::Failed;
    }
    auto* owner=AcquireOwner(device);
    if(!owner || owner->bankCommitted) {
        LogWarn("Xbox target preparation failed: device owner unavailable or frame bank still committed");
        return Result::Failed;
    }
    const gpu::Extent extent{static_cast<unsigned>(binding.width),static_cast<unsigned>(binding.height)};
    gpu::ImageDesc colourDescription{},depthDescription{};
    if(native::GetSurfaceDescription(binding.colour,&colourDescription)!=0 ||
       native::GetSurfaceDescription(binding.depth,&depthDescription)!=0 ||
       colourDescription.samples!=depthDescription.samples) return Result::Failed;
    bool sourcesChanged=false;
    for(unsigned i=0;i<6;++i) {
        void* const source=SourceTexture(i);
        void* const surface=SourceSurface(i);
        // Full-size postprocess targets are legitimately absent when all six
        // requesting options are off. Reduced targets are always allocated.
        if((source==nullptr)!=(surface==nullptr)) return Result::Pending;
        if(!source && (i>=2 || treatmentEnabled)) return Result::Pending;
        sourcesChanged|=owner->bankSources[i]!=source;
    }
    if(owner->size.width!=extent.width || owner->size.height!=extent.height ||
       owner->samples!=colourDescription.samples || !owner->sceneTexture || sourcesChanged) {
        owner->Reset();
        owner->samples=colourDescription.samples;
        platform::render::ImageInfo depthInfo{};
        platform::render::ImageInfo colourInfo{};
        if(native::GetSurfaceInfo(binding.depth,&depthInfo)!=0 ||
           native::GetSurfaceInfo(binding.colour,&colourInfo)!=0 ||
           (depthInfo.format!=gpu::Format::Depth16 && depthInfo.format!=gpu::Format::Depth24Stencil8)) {
            LogWarn("Xbox target preparation failed: source surface description or depth format is unsupported");
            return Result::Failed;
        }
        // ASI100353fa/10035409 creates the full-size colour target as
        // D3DFMT_A8R8G8B8 (0x15), retaining UNORM saturation at scene writes.
        if(!ImagePair(device,extent,gpu::Format::BGRA8,owner->sceneTexture,owner->sceneSurface,owner->samples) ||
           !ImagePair(device,extent,depthInfo.format,owner->depthTexture,owner->depthSurface,owner->samples) ||
           !ImagePair(device,extent,gpu::Format::BGRA8,owner->sceneResolveTexture,owner->sceneResolveSurface) ||
           !ImagePair(device,extent,depthInfo.format,owner->depthResolveTexture,owner->depthResolveSurface) ||
           !ImagePair(device,extent,colourInfo.format,owner->colourResolveTexture,owner->colourResolveSurface)) {
            LogWarn("Xbox target preparation failed: scene/depth/resolve image allocation (%ux%u)",
                extent.width,extent.height);
            owner->Reset(); return Result::Failed;
        }
        for(unsigned i=0;i<6;++i) {
            void* source=SourceTexture(i);
            platform::render::gpu::ImageDesc description{};
            if(!source) continue;
            if(native::GetImageDescription(source,&description)!=0 ||
               !ImagePair(device,description.size,gpu::Format::BGRA8,
                          owner->bankTextures[i],owner->bankSurfaces[i])) {
                LogWarn("Xbox target preparation failed: postprocess bank slot %u description or allocation",i);
                owner->Reset(); return Result::Failed;
            }
            owner->bankSources[i]=source;
        }
        PrepareInvocation prepare{*owner,code,extent};
        // Geometry retains the requested MSAA; treatment samples resolved images.
        void* handles[]{owner->sceneResolveSurface,owner->depthResolveSurface};
        const long preparation=native::PrepareImageResources(device,handles,&PrepareTreatment,&prepare);
        if(preparation!=0) {
            LogWarn("Xbox HDR private target preparation failed (%ld, %ux%u)",
                preparation,extent.width,extent.height);
            owner->Reset(); return Result::Failed;
        }
    }
    if(!owner->volumes) owner->volumes=std::make_unique<Xbox360VolumeTextures>(math::RandomSeed());
    if(!owner->volumes->Prepare(device)) {
        LogWarn("Xbox target preparation failed: volume textures");
        return Result::Failed;
    }
    if(!owner->exclusive) owner->exclusive=std::make_unique<ExclusiveShaderBank>();
    if(!owner->exclusive->Prepare(device,
        Global<platform::render::SharedMaterialParameters*>(NFS_AT(bss_00982C84)))) {
        LogWarn("Xbox target preparation failed: exclusive material/declaration bank");
        return Result::Failed;
    }
    if(!owner->rain) owner->rain=std::make_unique<RainOwner>(device);
    if(!owner->rain->Prepare(
        Global<platform::render::SharedMaterialParameters*>(NFS_AT(bss_00982C84)))) {
        LogWarn("Xbox target preparation failed: rain material/declaration");
        return Result::Failed;
    }
    owner->vignette=vignette;
    return Result::Ready;
}

native::ProfilePreparation PrepareProfileMaterialTextures(void* device) {
    using Result=native::ProfilePreparation;
    const auto state=ProfileTexturesState();
    if(state==ProfileTextureState::Empty || state==ProfileTextureState::Loading) return Result::Pending;
    if(state!=ProfileTextureState::Ready) {
        LogWarn("Xbox material texture preparation failed: profile texture state %u",static_cast<unsigned>(state));
        return Result::Failed;
    }
    const auto found=Owners().find(device);
    if(found==Owners().end() || !found->second->exclusive || !found->second->rain) {
        LogWarn("Xbox material texture preparation failed: exclusive/rain owner is unavailable");
        return Result::Failed;
    }
    auto& owner=*found->second;
    if(!owner.exclusive->PrepareGrassTextures(device)) {
        LogWarn("Xbox material texture preparation failed: grass inputs");
        return Result::Failed;
    }
    if(!owner.exclusive->PrepareWaterTextures()) {
        LogWarn("Xbox material texture preparation failed: water inputs");
        return Result::Failed;
    }
    if(!owner.rain->PrepareTextures()) {
        LogWarn("Xbox material texture preparation failed: rain inputs");
        return Result::Failed;
    }
    return Result::Ready;
}

bool ProfileTargetsReady(void* device) {
    const auto found=Owners().find(device);
    const auto* binding=static_cast<SurfaceBinding*>(SceneViewRegistry::Primary().unknown60);
    return found!=Owners().end() && binding && binding->width>0 && binding->height>0 &&
        found->second->sceneTexture && found->second->depthTexture &&
        (!TreatmentEnabled() || (VisualTreatment::Publication() && found->second->vignette &&
            found->second->bankTextures[0] && found->second->bankTextures[1])) &&
        found->second->volumes && found->second->volumes->Ready() &&
        found->second->exclusive && found->second->exclusive->Ready() &&
        found->second->size.width==static_cast<unsigned>(binding->width) &&
        found->second->size.height==static_cast<unsigned>(binding->height);
}

bool BeginMainScene(void* device,SurfaceBinding& binding,void*) {
    if(!device || native::ActiveGraphicsProfile(device)!=GraphicsProfile::Xbox360) return false;
    if(!ProfileTargetsReady(device)) {
        profiles::FailGraphicsProfileRuntime(device,"Xbox HDR frame bank is unavailable");
        return false;
    }
    auto* owner=Owners().find(device)->second;
    if(owner->bankCommitted) return false;
    // The original frame clear, rear view and frontend background have already
    // run. Preserve those pixels and the freshly cleared depth before swapping.
    // Resolve in the original colour format before copying to the private
    // colour bank matching the supplied ASI's UNORM targets.
    // A transfer cannot both resolve MSAA and change the image format.
    void* initialColour[]{owner->colourResolveSurface,owner->sceneSurface};
    if(native::CopySurface(device,binding.colour,owner->colourResolveSurface)!=0 ||
       native::RunImagePass(device,initialColour,&PresentTreatment,owner)!=0 ||
       native::CopySurface(device,binding.depth,owner->depthSurface)!=0) {
        profiles::FailGraphicsProfileRuntime(device,"Xbox HDR scene initialization failed");
        return false;
    }
    if(!owner->bankInitialized) {
        for(unsigned i=0;i<6;++i) {
            if(!owner->bankSurfaces[i]) continue;
            void* source=SourceSurface(i);
            if(native::CopySurface(device,source,owner->bankSurfaces[i])!=0) {
                profiles::FailGraphicsProfileRuntime(device,"Xbox HDR history initialization failed");
                return false;
            }
        }
        owner->bankInitialized=true;
    }
    // Publish only after every image, shader, UBO and volume is ready.
    owner->binding=&binding; owner->savedColour=binding.colour; owner->savedDepth=binding.depth;
    owner->savedBackbuffer=NFS_OBJ(bss_00982A28);
    for(unsigned i=0;i<6;++i) {
        owner->savedTextures[i]=i<2?shader_texture_state::Texture(i):PostprocessTargets::ReadReducedTexture(i-2);
        owner->savedSurfaces[i]=i<2?shader_texture_state::Surface(i):PostprocessTargets::ReadReducedSurface(i-2);
        if(i<2) {
            *reinterpret_cast<void**>(shader_texture_state::TextureAddress(i))=owner->bankTextures[i];
            *reinterpret_cast<void**>(shader_texture_state::SurfaceAddress(i))=owner->bankSurfaces[i];
        } else {
            PostprocessTargets::ReducedTextures()[i-2]=owner->bankTextures[i];
            PostprocessTargets::ReducedSurfaces()[i-2]=owner->bankSurfaces[i];
        }
    }
    binding.colour=owner->sceneSurface; binding.depth=owner->depthSurface;
    NFS_OBJ(bss_00982A28)=owner->sceneSurface;
    owner->bankCommitted=true;
    return true;
}

void EndMainScene(void* device) {
    auto found=Owners().find(device);
    if(found==Owners().end() || !found->second->bankCommitted) return;
    auto& owner=*found->second;
    // ComposeFrame's final direct pass writes the private UNORM backbuffer. Copy
    // only here, after rain, pixelation, grading, VT and frame composition.
    // The native backbuffer may retain MSAA. A fullscreen source-copy shader
    // writes its samples; the normal native Present later resolves them.
    void* handles[]{owner.sceneResolveSurface,owner.savedBackbuffer};
    if(native::CopySurface(device,owner.sceneSurface,owner.sceneResolveSurface)!=0 ||
       native::RunImagePass(device,handles,&PresentTreatment,&owner)!=0)
        profiles::FailGraphicsProfileRuntime(device,"Xbox HDR display copy failed");
    // ASI10030254..1003026b copies colour only from its separate INTZ scene.
    // No world draw follows this frame tail. Restore the original depth binding
    // without an unsupported single-sample -> MSAA depth copy or clearing it.
    RestoreMainScene(device);
}

void RestoreMainScene(void* device) {
    auto found=Owners().find(device);
    if(found==Owners().end() || !found->second->bankCommitted) return;
    auto& owner=*found->second;
    // Restore game globals first: no native API failure may leave the HDR bank
    // published into a subsequent PC/Enhanced frame.
    owner.RestoreBinding();
    native::SetRenderTarget(device,0,owner.savedColour);
    native::SetDepthSurface(device,owner.savedDepth);
}

static bool TryRenderBlendedTreatment(void* device,Owner& owner,void* treatment,unsigned char direct) {
    if(!owner.bankCommitted || !treatment) return false;
    auto& view=SceneViewRegistry::Primary();
    if(!view.camera) return false;
    auto* camera=static_cast<camera::CameraFrame*>(view.camera);
    const int index=*reinterpret_cast<const int*>(NFS_AT(bss_00982C60));
    if(index<0 || index>1) return false;
    const unsigned next=(static_cast<unsigned>(index)+1u)%2u;
    LiveParameters p{};
    const auto settings=xbox360_environment::ReadXbox360PostprocessSettings();
    p.middleGray=settings.middleGrayValue; p.overrideLuminance=settings.forcedLuminance;
    // ASI10030365/1003036f and100365bf/100365c9 publish these each frame.
    p.brightThreshold=0.5f; p.bloomScale=4.0f;
    p.flowState=*reinterpret_cast<const unsigned*>(NFS_AT(publishedGameFlow,
        __builtin_offsetof(::nfs::game::GameFlowManager,state)));
    p.deltaSeconds=game::ElapsedFrameSeconds();
    auto curve=[&](unsigned offset) { return Vector{Read<float>(treatment,offset),
        Read<float>(treatment,offset+0x10),Read<float>(treatment,offset+0x20),Read<float>(treatment,offset+0x30)}; };
    p.look.monochromeCurve=curve(0x14); p.look.colourCurve=curve(0x54); p.look.bloomCurve=curve(0xb4);
    p.look.colourTint={Read<float>(treatment,0xa0),Read<float>(treatment,0xa4),Read<float>(treatment,0xa8),0};
    p.look.monochromeAmount=Read<float>(treatment,0x90);
    p.look.colourAmount=Read<float>(treatment,0x94); p.look.desaturation=Read<float>(treatment,0x98);
    p.look.brightnessPulse=Read<float>(treatment,0x174); p.look.vignettePulse=Read<float>(treatment,0x17c);
    p.look.useColourBloomCurve=settings.useColourBloomCurve;
    p.look.activeTreatment=*reinterpret_cast<const int*>(NFS_AT(data_00901828))!=0 && ColourTreatmentRenderer::Enabled();
    p.look.updatePulseParameters=true;
    MotionInputs motion{};
    motion.angularStrength=0; motion.directionalStrength=1;
    motion.renderAspect=static_cast<float>(owner.size.width)/owner.size.height;
    motion.treatmentMotion=Read<float>(treatment,0x178);
    *reinterpret_cast<float*>(NFS_AT(bss_00982C74))=motion.treatmentMotion;
    motion.edgeMode=MotionEdgeMode::FixDiagonal;
    CaptureMotionControls(motion,*reinterpret_cast<const int*>(NFS_AT(data_009017FC))!=0,
        const_cast<const void*>(static_cast<const volatile void*>(&view.firstCameraMover)),view.lastCameraMover);
    camera=static_cast<camera::CameraFrame*>(view.camera);
    if(!CaptureMotionCamera(camera,motion.camera)) return false;
    const auto blur=CalculateMotionBlur(motion);
    p.visual.blur.x=blur.bias; p.visual.blur.y=blur.radialStrength;
    p.cameraB4=Read<float>(camera,0xb4); p.cameraB8=Read<float>(camera,0xb8);
    SetDepthOfFieldParameters(p.visual,p.cameraB4,p.cameraB8);
    // ASI view-base+b0/+120 are the primary/secondary camera publications.
    // The supplied4.2 [VIDEO] DOF=1 gates selection on both raw cameras,
    // independently of the current view's scaled DOF shader parameters.
    const void* secondaryCamera=SceneViewRegistry::Secondary().camera;
    p.visual.hdr.w=UseBranchingTreatment(true,{p.cameraB8,p.cameraB4,
        secondaryCamera?Read<float>(secondaryCamera,0xb8):0.0f,
        secondaryCamera?Read<float>(secondaryCamera,0xb4):0.0f})?1.0f:0.0f;
    // ASI1003de07..1003de3a uses scale2 for a split-screen gameplay viewport.
    p.visual.hdr.x=p.flowState==6 && NFS_OBJ(bss_00988E04)==1?2.0f:1.0f;
    NativeFrame frame{owner.bankTextures[index],owner.depthResolveTexture,owner.vignette,
        direct?owner.sceneSurface:owner.bankSurfaces[next],true,{}};
    const unsigned height=p.visual.hdr.x==2.0f?owner.size.height/2:owner.size.height;
    if(!BuildTreatmentQuad({owner.size.width,owner.size.height,height,false,blur.edges},frame.vertices)) return false;
    EffectDrawQueue::SortAndFlush();
    frame.depthSource=owner.depthSurface;
    if(!RenderNativeFrame(device,TreatmentCode(),frame,p)) return false;
    *reinterpret_cast<int*>(NFS_AT(bss_00982C60))=static_cast<int>(next);
    // Preserve BlendedPassRenderer::Finish's main-target publication; the raw
    // GPU callback itself restores the native state it borrowed on entry.
    native::SetRenderTarget(device,0,owner.sceneSurface);
    native::SetDepthSurface(device,owner.depthSurface);
    native::SetViewport(device,{0,0,owner.size.width,owner.size.height,0,1});
    *reinterpret_cast<unsigned*>(NFS_AT(bss_00982C80))=0;
    return true;
}

bool RenderBlendedTreatment(void* device,void* treatment,unsigned char direct) {
    if(!device || native::ActiveGraphicsProfile(device)!=GraphicsProfile::Xbox360) return false;
    auto& owners=Owners();
    const auto found=owners.find(device);
    // Startup can compose an ordinary frame before RenderFrame acquires the
    // private scene bank. Its original targets are still published: let the
    // caller render that frame's normal treatment instead of rolling back a
    // successfully prepared profile. Once acquired, failures remain fatal.
    if(found!=owners.end() && !found->second->bankCommitted) return false;
    if(found==owners.end() || !TryRenderBlendedTreatment(device,*found->second,treatment,direct))
        profiles::FailGraphicsProfileRuntime(device,"Xbox visual treatment submission failed");
    // A committed Xbox frame cannot fall through to the PC treatment shader.
    // The frame owner restores its bank; the coordinator rolls back next frame.
    return true;
}

unsigned ExclusiveGeometryReadiness() {
    if(GeometryOverlayReadiness()!=0) return MissingProfileGeometry;
    void* const device=Global<void*>(NFS_AT(bss_00982BDC));
    const auto found=Owners().find(device);
    return found!=Owners().end() && found->second->exclusive &&
           found->second->exclusive->Ready() ? 0u : MissingProfileGeometry;
}
} // namespace nfs::render::xbox360
