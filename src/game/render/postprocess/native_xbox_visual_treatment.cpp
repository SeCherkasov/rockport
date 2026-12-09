#include "game/render/postprocess/native_xbox_visual_treatment.h"
#include "game/time/native_real_time.h"

#include "core/config.h"
#include "game/camera/views/camera_frame.h"
#include "game/sim/clock_storage.h"
#include "game/time/published_clock_ticks.h"
#include "game/render/postprocess/xbox360_motion.h"
#include "core/log.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/render/lighting/xbox360_environment_format.h"
#include "game/render/lighting/xbox360_light_materials.h"
#include "game/render/postprocess/xbox360_exposure.h"
#include "platform/fp_environment.h"
#include "game/render/resources/texture_archive.h"
#include "game/render/textures/xbox360_volume.h"
#include "game/math/scalar/random_state.h"
#include "platform/game_directory.h"
#include "platform/native_video_settings.h"
#include "platform/native_frontend_window.h"
#include "platform/render.h"
#include "platform/render/material_assets.h"
#include "platform/render/materials.h"
#include "platform/render/native.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <vector>

namespace nfs::render {
namespace {
namespace graphics=platform::render;
namespace native=graphics::native;
namespace gpu=graphics::gpu;
namespace xbox=xbox360;
using Look=xbox360_environment::PresetRecord<56>;
using Day=xbox360_environment::PresetRecord<31>;
void Release(void*& p) { if(p)graphics::ReleaseObject(p);p=nullptr; }
unsigned Word(const unsigned char* p) {
    return unsigned(p[0])|(unsigned(p[1])<<8)|(unsigned(p[2])<<16)|(unsigned(p[3])<<24);
}
unsigned Crc(std::span<const unsigned char> bytes) {
    unsigned crc=~0u;
    for(auto b:bytes) {crc^=b;for(unsigned i=0;i<8;++i)crc=(crc>>1)^(0xedb88320u&(0u-(crc&1u)));}
    return ~crc;
}
xbox::ShaderCode Code() {
    const auto shaders=graphics::assets::XboxShaders();
    if(shaders.size()<10)return {};
    const bool vk=ConfiguredRenderBackend()==RenderBackend::Vulkan;
    const auto at=[&](unsigned i){return vk?shaders[i].vulkan:shaders[i].opengl;};
    return {at(6),at(7),at(8),at(9)};
}
struct GpuOwner {
    void* device{};
    xbox::ProfileTreatment treatment;
    gpu::Extent size{};
    xbox::AdaptationState adaptation{.13f,true}; // ASI10053e74 initial exposure.
    std::array<unsigned,4096> luminance{};
    std::unique_ptr<Xbox360VolumeTextures> volumes;
    xbox::VisualLookInputs looks[2]{};
    NativeXboxTreatmentSubject subject;
    unsigned preparedLookKeys[2]{};
    std::vector<Day> days;
    std::array<float,4> carShadow{};
};
auto& Owners() { static auto* owners=new std::unordered_map<void*,GpuOwner*>;return *owners; }
void Lifecycle(void* payload,bool destroy) {
    auto* owner=static_cast<GpuOwner*>(payload);
    owner->treatment.Reset();owner->size={};owner->adaptation={.13f,true};
    if(owner->volumes)owner->volumes->ResetResources();
    if(destroy){Owners().erase(owner->device);delete owner;}
}

bool PublishCarTreatment(void* device,graphics::Material* material,bool garage) {
    const auto at=Owners().find(device);
    if(at==Owners().end()||!material||!at->second->volumes||!at->second->volumes->Ready())return false;
    auto& owner=*at->second;
    if(!owner.treatment.SynchronizeExposure(owner.adaptation))return false;
    auto look=owner.looks[garage];look.middleGray=.14f;look.adaptedLuminance=owner.adaptation.luminance;
    look.updatePulseParameters=false;
    xbox::TreatmentParameters treatment{};xbox::SetVisualLookParameters(treatment,look);
    bool okay=true;
    const auto scalar=[&](const char* name,float value) {
        if(auto* handle=graphics::FindMaterialParameter(material,name))okay=graphics::MaterialSetFloat(material,handle,value)>=0&&okay;
    };
    // ASI1003431c and10035037: the RVM gain and game-flow car-shadow flag.
    scalar("RVMWorldBrightness",1.4f);scalar("Desaturation",treatment.visual.z);
    scalar("CombinedBrightness",treatment.visual.w);
    if(auto* handle=graphics::FindMaterialParameter(material,"DoCarShadowMap"))
        okay=graphics::MaterialSetInt(material,handle,!garage)>=0&&okay;
    for(unsigned i=0;i<4;++i) {
        const auto name="Coeffs"+std::to_string(i);
        if(auto* handle=graphics::FindMaterialParameter(material,name.c_str()))
            okay=graphics::MaterialSetVector(material,handle,&treatment.curveCoeffs[i])>=0&&okay;
    }
    if(auto* handle=graphics::FindMaterialParameter(material,"VolumeMapTexture"))
        okay=graphics::MaterialSetTexture(material,handle,owner.volumes->NormalTexture())>=0&&okay;
    return okay;
}
GpuOwner* Acquire(void* device) {
    if(const auto at=Owners().find(device);at!=Owners().end())return at->second;
    auto owner=std::make_unique<GpuOwner>();owner->device=device;
    if(native::SetProfileLifecycleCallback(device,Lifecycle,owner.get())<0)return nullptr;
    auto* result=owner.release();Owners().emplace(device,result);return result;
}
struct Preparation {GpuOwner& owner;const xbox::ShaderCode& code;gpu::Extent size;};
bool PrepareGpu(gpu::Device& device,std::span<const gpu::Surface>,void* payload) {
    auto& call=*static_cast<Preparation*>(payload);
    if(!call.owner.treatment.Prepare(device,call.size,call.code))return false;
    call.owner.size=call.size;call.owner.adaptation={.13f,true};return true;
}
struct Invocation {GpuOwner& owner;const xbox::NativeFrame& frame;const xbox::LiveParameters& parameters;bool singlePrecision;};
bool Record(gpu::Device& device,std::span<const gpu::Surface> surfaces,void* payload) {
    if(surfaces.size()!=4)return false;
    for(const auto& s:surfaces)if(!s.image||s.level||s.layer)return false;
    auto& call=*static_cast<Invocation*>(payload);auto& owner=call.owner;const auto& p=call.parameters;
    auto& scene=*surfaces[0].image;auto& depth=*surfaces[1].image;
    if(scene.desc.format!=gpu::Format::BGRA8||scene.desc.samples!=1||depth.desc.samples!=1||
       scene.desc.size.width!=owner.size.width||scene.desc.size.height!=owner.size.height||
       depth.desc.size.width!=owner.size.width||depth.desc.size.height!=owner.size.height||
       (depth.desc.format!=gpu::Format::Depth16&&depth.desc.format!=gpu::Format::Depth24Stencil8)||
       surfaces[3].image->desc.size.width!=owner.size.width||surfaces[3].image->desc.size.height!=owner.size.height)return false;
    const auto base=xbox::HdrBaseExtent(owner.size);
    xbox::Kernels kernels{};kernels.defocus=xbox::Gaussian13Kernel(base.width/4,base.height/4);
    xbox::Bloom16Kernels(float(owner.size.width),kernels.bloomHorizontal,kernels.bloomVertical);
    xbox::FrameInputs frame{&scene,&depth,surfaces[2].image,call.frame.vertices};
    auto visual=p.visual;xbox::SetDepthOfFieldParameters(visual,p.cameraB4,p.cameraB8);
    const xbox::DefocusPreparation early{frame,visual,kernels,{},{},false};
    const bool measure=p.flowState!=1&&p.flowState!=4&&p.flowState!=5;
    xbox::GpuExposureInputs exposure{};
    const bool gpuExposure=xbox::PrepareFrameExposure(owner.treatment,owner.adaptation,p,
        !PerfCaptureEnabled() && ConfiguredRenderBackend()==RenderBackend::Vulkan && call.singlePrecision,exposure);
    if(!gpuExposure) {
        if(!owner.treatment.SynchronizeExposure(owner.adaptation))return false;
        owner.treatment.InvalidateGpuExposure();
    }
    if(!owner.treatment.ReadLuminance(scene,owner.luminance,measure,&early,gpuExposure?&exposure:nullptr))return false;
    if(!gpuExposure) {
        if(!measure)owner.adaptation.firstFrame=true;
        xbox::AdaptLuminance(owner.adaptation,xbox::CalculateLuminance(owner.luminance,p.flowState),p.deltaSeconds,p.overrideLuminance);
    }
    auto look=p.look;look.middleGray=p.middleGray;look.adaptedLuminance=owner.adaptation.luminance;
    xbox::SetVisualLookParameters(visual,look);
    // The final visual block is independent of early defocus preparation.
    // ASI RVA3CF20 must publish the real camera fields to this block too.
    xbox::SetDepthOfFieldParameters(visual,p.cameraB4,p.cameraB8);
    xbox::HdrParameters hdr{};hdr.tone.w=p.bloomScale;
    xbox::SetHdrParameters(visual,hdr,p.middleGray,owner.adaptation.luminance,p.brightThreshold,p.bloomScale);
    visual.hdr.z=p.bloomScale;
    if(!owner.treatment.Render(frame,visual,kernels,hdr.tone))return false;
    for(unsigned slot=0;slot<32;++slot)device.SetTexture(slot,nullptr);
    return surfaces[3].image->desc.samples>1?owner.treatment.Present(*owner.treatment.Output(),surfaces[3]):
        device.Copy({owner.treatment.Output()},nullptr,surfaces[3],nullptr,false);
}
}

void PublishNativeVisualTreatmentSubject(void* device,const NativeVisualTreatmentSubject& subject) {
    if(auto* owner=Acquire(device))owner->subject=subject;
}
NativeVisualTreatmentSubject ReadNativeVisualTreatmentSubject(void* device) {
    const auto at=Owners().find(device);return at==Owners().end()?NativeVisualTreatmentSubject{}:at->second->subject;
}
void PublishNativeXboxTreatmentSubject(void* device,const NativeXboxTreatmentSubject& subject) {
    PublishNativeVisualTreatmentSubject(device,subject);
}
bool PublishNativeXboxCarTreatment(void* device,graphics::Material* material,bool garage) {
    return PublishCarTreatment(device,material,garage);
}
bool ReadNativeXboxCarShadow(void* device,float (&shadow)[4]) {
    const auto owner=Owners().find(device);if(owner==Owners().end())return false;
    std::copy(owner->second->carShadow.begin(),owner->second->carShadow.end(),shadow);
    return true;
}
bool ReadNativeXboxCarLighting(void* device,unsigned key,float& scale,float (&shadow)[4]) {
    const auto owner=Owners().find(device);if(owner==Owners().end())return false;
    for(const auto& day:owner->second->days)if(day.key==key) {
        scale=day.values[4]; // CarSpecScale, named XEP4 time-of-day field.
        std::copy(owner->second->carShadow.begin(),owner->second->carShadow.end(),shadow);
        return true;
    }
    return false;
}
bool PublishNativeXboxGarageEnvironment(void* device,graphics::Material* material,unsigned key) {
    const auto owner=Owners().find(device);if(owner==Owners().end())return false;
    for(const auto& day:owner->second->days)if(day.key==key) {
        const auto vector=[&](const char* name,const float* value) {
            auto* handle=graphics::FindMaterialParameter(material,name);
            return !handle||graphics::MaterialSetVector(material,handle,value)>=0;
        };
        auto ambient=std::array<float,4>{day.values[0],day.values[1],day.values[2],4};
        auto diffuse=std::array<float,4>{day.values[5],day.values[6],day.values[7],1};
        bool okay=vector("AmbientColour",ambient.data())&&vector("DiffuseColour",diffuse.data())&&
            vector("SpecularColour",day.values.data()+21);
        const auto* handles=native::XboxMaterialParameterHandles(material);
        if(handles->fogDistanceScale)okay=graphics::MaterialSetFloat(material,handles->fogDistanceScale,day.values[14])>=0&&okay;
        // ASI10034da5..10034db2 publishes this exact global semantic.
        if(handles->standardBrightness)okay=graphics::MaterialSetFloat(material,handles->standardBrightness,2)>=0&&okay;
        return okay;
    }
    return false;
}

namespace xbox360 {
// The native application can consume this isolated stage before its complete
// Xbox material/geometry coordinator exists. No profile readiness is implied.
bool RenderNativeFrame(void* device,const ShaderCode& code,const NativeFrame& frame,const LiveParameters& parameters) {
    if(!device||!frame.isolatedNativeTreatment||ConfiguredGraphicsProfile()!=GraphicsProfile::Xbox360||
       !frame.depthEncodingVerified||!frame.scene||!frame.encodedDepth||!frame.vignette||!frame.destination||
       code.hdrVertex.empty()||code.hdrFragment.empty()||code.treatmentVertex.empty()||code.treatmentFragment.empty())return false;
    const auto at=Owners().find(device);if(at==Owners().end())return false;
    // The device selects PC24 and nearest rounding at creation. Keep the
    // denormal and rounding behaviour required by the shader reduction.
    const auto fp=platform::NativeFpMode::Capture();
    const bool singlePrecision=fp.precision==platform::NativeFpPrecision::Single &&
        (fp.mxcsr&0xffc0u)==0x1f80u;
    Invocation call{*at->second,frame,parameters,singlePrecision};
    void* handles[]{frame.scene,frame.encodedDepth,frame.vignette,frame.destination};
    return native::RunImagePass(device,handles,Record,&call)>=0;
}
}

struct NativeXboxVisualTreatment::State {
    void* device{};
    void* scene{},*sceneSurface{},*depth{},*depthSurface{},*display{},*displayDepth{},*vignette{};
    unsigned width{},height{},vignetteKey{},sourceSamples{};
    gpu::Format depthFormat{};
    attrib::NativeAttributeAccess attributes;
    const attrib::NativeAttributeImage::Collection* collections[3]{};
    bool cinematic=false;
    NativeXboxTreatmentProducer producer;
    std::vector<Look> looks;
    std::vector<Day> days;
    std::array<float,4> carShadow{};
    bool reported=false;
    ~State(){Reset();}
    void Reset() {
        for(void** p:{&sceneSurface,&depthSurface,&scene,&depth,&display,&displayDepth})Release(*p);
        width=height=0;
    }
    bool Load(const std::filesystem::path& root,std::string& error) {
        if(!attributes.image.Load(root/"GLOBAL/attributes.bin","db",error))return false;
        std::ifstream bindings(platform::BundledAssetPath("manifests/pc-visual-treatment.txt"));
        if(!bindings){error="cannot read native visual treatment bindings";return false;}
        std::string line;
        while(std::getline(bindings,line)) {
            std::istringstream row(line);std::string kind;row>>kind;if(kind.empty()||kind[0]=='#')continue;
            if(kind=="vignette") {
                std::string name;if(!(row>>name)){error="invalid native vignette binding";return false;}
                vignetteKey=~0u;for(unsigned char c:name)vignetteKey=vignetteKey*33+c;
            } else if(kind=="world"||kind=="garage"||kind=="cinematic") {
                unsigned owner,key;if(!(row>>std::hex>>owner>>key)||owner!=0x339f7d3du){error="invalid native Xbox look binding";return false;}
                collections[kind=="cinematic"?2:unsigned(kind=="garage")]=attributes.image.Find(owner,key);
            }
        }
        if(!collections[0]||!collections[1]||!collections[2]||!vignetteKey){error="incomplete native Xbox look bindings";return false;}
        // Reuse the shipped XEP4 format and authored records. Validate the full
        // envelope/CRC even though this consumer only reads the visual looks.
        std::ifstream file(platform::BundledAssetPath("profiles/xbox360/environment.bin"),std::ios::binary|std::ios::ate);
        if(!file||file.tellg()!=xbox360_environment::kEnvironmentPackBytes){error="invalid Xbox environment resource size";return false;}
        std::vector<unsigned char> bytes(xbox360_environment::kEnvironmentPackBytes);
        file.seekg(0);file.read(reinterpret_cast<char*>(bytes.data()),bytes.size());
        const unsigned counts[]{4,5,8,7,102,16,78,16,4,52,40};
        bool valid=bool(file)&&std::memcmp(bytes.data(),"XEP4",4)==0;
        for(unsigned i=0;i<std::size(counts);++i)valid=valid&&Word(bytes.data()+4+i*4)==counts[i];
        if(!valid||Crc(std::span(bytes).first(bytes.size()-4))!=Word(bytes.data()+bytes.size()-4)){error="invalid Xbox environment resource header/CRC";return false;}
        const unsigned char* p=bytes.data()+48;
        for(unsigned i=0;i<5;++i) {
            Look look{Word(p),{},Word(p+4)};p+=8;
            if(look.fieldMask!=~0u){error="incomplete Xbox visual look record";return false;}
            for(float& f:look.values){f=std::bit_cast<float>(Word(p));p+=4;if(!std::isfinite(f)){error="nonfinite Xbox visual look field";return false;}}
            for(const auto& prior:looks)if(prior.key==look.key){error="duplicate Xbox visual look record";return false;}
            looks.push_back(look);
        }
        for(unsigned i=0;i<8;++i) {
            Day day{Word(p),{},Word(p+4)};p+=8;
            if(day.fieldMask!=~0u){error="incomplete Xbox time-of-day record";return false;}
            for(float& f:day.values){f=std::bit_cast<float>(Word(p));p+=4;if(!std::isfinite(f)){error="nonfinite Xbox time-of-day field";return false;}}
            days.push_back(day);
        }
        // XEP4: effects, ambient scales, bloom/parallax keys, grass/tree
        // constants and grass/glass keys precede the four car-shadow words.
        std::array<xbox360_environment::PresetRecord<22>,7> effects;
        for (auto& effect : effects) {
            effect.key=Word(p);effect.fieldMask=Word(p+4);p+=8;
            for (float& value : effect.values) {value=std::bit_cast<float>(Word(p));p+=4;}
        }
        p+=102*8+16*4+78*4+16*4+4*4+52*4+40*4;
        for(float& f:carShadow){f=std::bit_cast<float>(Word(p));p+=4;if(!std::isfinite(f)||f<0||f>1){error="invalid Xbox car shadow colour";return false;}}
        for(const auto* collection:collections) {
            if(std::none_of(looks.begin(),looks.end(),[&](const Look& l){return l.key==collection->key;})){
                error="native scene look has no authored Xbox override";return false;
            }
            // Confirm that the selected real collection exposes every schema
            // field consumed by this stage before applying its authored override.
            for(const auto& field:xbox360_environment::kVisualLookFields) {
                const auto offset=attributes.Value(*collection,field.key);
                if(!attributes.image.Range(offset,field.count*sizeof(float))){error="missing native scene visual look field";return false;}
            }
        }
        return producer.Load(attributes,platform::BundledAssetPath("manifests/visual-treatment-bindings.txt"),
            looks,effects,error);
    }
    xbox::LiveParameters Parameters(bool garage,float b4,float b8) const {
        const auto key=collections[garage?1:(cinematic?2:0)]->key;
        const auto& look=*std::find_if(looks.begin(),looks.end(),[&](const Look& l){return l.key==key;});
        const auto* v=look.values.data();
        const auto curve=[&](unsigned offset){return xbox::Vector{v[offset+1],v[offset+5],v[offset+9],v[offset+13]};};
        xbox::LiveParameters p{};
        p.look.monochromeCurve=curve(0);p.look.colourCurve=curve(17);p.look.bloomCurve=curve(39);
        p.look.monochromeAmount=v[16];p.look.colourAmount=v[33];p.look.desaturation=v[38];
        p.look.colourTint={v[34],v[35],v[36],0};
        p.look.activeTreatment=platform::ReadNativeVisualTreatmentEnabled();p.look.updatePulseParameters=true;
        // Retail X360 settings: black bloom curve, middle gray .14, auto exposure.
        p.middleGray=.14f;p.overrideLuminance=0;p.brightThreshold=.5f;p.bloomScale=4;
        // FEManager::FinishFrame commits garage previews in state 3;
        // AdvanceFrameAnimation (0064A680) also services its idle camera there.
        // State 1 is startup, whose intentionally suppressed HDR measurement
        // must never be applied to the live frontend/garage scene.
        p.flowState=garage?3:6;p.deltaSeconds=time::NativeFrameElapsedSeconds();p.cameraB4=b4;p.cameraB8=b8;
        p.visual.hdr.x=1;
        p.visual.hdr.w=xbox::UseBranchingTreatment(true,{b8,b4,0,0})?1.0f:0.0f;
        return p;
    }
};
NativeXboxVisualTreatment::NativeXboxVisualTreatment()=default;
NativeXboxVisualTreatment::~NativeXboxVisualTreatment()=default;
bool NativeXboxVisualTreatment::Prepare(platform::frontend::Window& window,const std::filesystem::path& root,
        TextureArchive& textures,std::string& error,bool afterWorldLoad,bool cinematic) {
    if(ConfiguredGraphicsProfile()!=GraphicsProfile::Xbox360)return true;
    if(!state_) {
        auto next=std::make_unique<State>();next->device=window.Device();
        if(!next->Load(root,error))return false;state_=std::move(next);
    }
    auto& s=*state_;
    s.cinematic=cinematic;
    s.vignette=textures.Image(s.vignetteKey);
    if(!s.vignette){error="native Xbox vignette texture is not loaded";return false;}
    Release(s.display);Release(s.displayDepth);
    graphics::ImageInfo depthInfo{};
    if(graphics::GetBackBuffer(s.device,&s.display)<0||graphics::GetDepthSurface(s.device,&s.displayDepth)<0||
       graphics::GetSurfaceInfo(s.displayDepth,&depthInfo)<0){error="cannot acquire native Xbox scene surfaces";return false;}
    Release(s.display);Release(s.displayDepth);
    const unsigned w=window.Width(),h=window.Height();
    auto* owner=Acquire(s.device);if(!owner){error="cannot acquire native Xbox treatment lifecycle";return false;}
    // Prepare runs before each scene. Preserve the completed treatment for
    // vehicle draws until a different source look becomes active.
    for (unsigned garage=0;garage<2;++garage) {
        const unsigned key=s.collections[garage?1:(s.cinematic?2:0)]->key;
        if (owner->preparedLookKeys[garage]!=key || afterWorldLoad) {
            owner->looks[garage]=s.Parameters(garage!=0,0,0).look;
            owner->preparedLookKeys[garage]=key;
        }
    }
    owner->days=s.days;owner->carShadow=s.carShadow;
    const auto materialPath=platform::BundledAssetPath("profiles/xbox360/lightmaterials.bin").string();
    if(!xbox::PrepareLightMaterials(materialPath.c_str())){error="cannot prepare authored Xbox light materials";return false;}
    if(!owner->volumes)owner->volumes=std::make_unique<Xbox360VolumeTextures>(math::RandomSeed());
    if(!owner->volumes->Prepare(s.device)){error="cannot prepare native Xbox normal volume";return false;}
    if(s.width!=w||s.height!=h||s.depthFormat!=depthInfo.format) {
        Release(s.sceneSurface);Release(s.depthSurface);Release(s.scene);Release(s.depth);s.width=s.height=0;
        const gpu::ImageDesc colour{{w,h},gpu::Format::BGRA8,1,1,1,true};
        const gpu::ImageDesc depth{{w,h},depthInfo.format,1,1,1,true};
        if(graphics::CreateImage(s.device,colour,&s.scene)<0||graphics::GetTextureSurface(s.scene,0,&s.sceneSurface)<0||
           graphics::CreateImage(s.device,depth,&s.depth)<0||graphics::GetTextureSurface(s.depth,0,&s.depthSurface)<0){error="cannot create native Xbox scene/depth targets";return false;}
        s.width=w;s.height=h;s.depthFormat=depthInfo.format;
    }
    if(owner->size.width!=w||owner->size.height!=h) {
        const auto code=Code();Preparation call{*owner,code,{w,h}};
        if(native::PrepareImageResources(s.device,{},PrepareGpu,&call)<0){error="cannot prepare native Xbox HDR/VT shaders and targets";return false;}
    }
    // The final loading frame (flow 5) suppresses measurement and completes
    // first-frame adaptation at zero before the first driving materials draw.
    // The native loading UI does not run the HDR scene pass itself.
    if(afterWorldLoad) {
        if(!owner->treatment.SynchronizeExposure(owner->adaptation)){error="cannot finish Xbox exposure before world entry";return false;}
        owner->treatment.InvalidateGpuExposure();
        owner->adaptation={xbox::CalculateLuminance(owner->luminance,5),false};
    }
    if(!native::PrepareXboxGamma(s.device)){error="cannot prepare native Xbox presentation gamma";return false;}
    return true;
}
bool NativeXboxVisualTreatment::Render(platform::frontend::Window& window,bool garage,
        std::string& error,const NativeXboxMotionView& view,bool cinematicDirector) {
    if(ConfiguredGraphicsProfile()!=GraphicsProfile::Xbox360)return true;
    if(!state_||state_->device!=window.Device()){error="native Xbox stage was not prepared";return false;}
    auto& s=*state_;
    // BeginFrame may rebuild presentation after a screen-mode/VSync change.
    // Borrow the current frame's surfaces only after that transition.
    Release(s.display);Release(s.displayDepth);
    if(graphics::GetBackBuffer(s.device,&s.display)<0||graphics::GetDepthSurface(s.device,&s.displayDepth)<0){error="cannot acquire native Xbox frame surfaces";return false;}
    gpu::ImageDesc colourDescription{},depthDescription{};
    if(native::GetSurfaceDescription(s.display,&colourDescription)<0||
       native::GetSurfaceDescription(s.displayDepth,&depthDescription)<0||
       colourDescription.samples!=depthDescription.samples){error="native Xbox scene/depth sample counts differ";return false;}
    s.sourceSamples=colourDescription.samples;
    if(graphics::CopySurface(s.device,s.display,s.sceneSurface)<0||
       graphics::CopySurface(s.device,s.displayDepth,s.depthSurface)<0){error="cannot resolve native Xbox scene/depth";return false;}
    xbox::NativeFrame frame{s.scene,s.depth,s.vignette,s.display,true,{}};
    frame.isolatedNativeTreatment=true;
    auto p=s.Parameters(garage,std::bit_cast<float>(unsigned(view.frame.unknownB4)),
        std::bit_cast<float>(unsigned(view.frame.unknownB8)));
    auto* owner=Acquire(s.device);
    if(!owner){error="cannot acquire native Xbox subject";return false;}
    const auto kind=garage?NativeXboxTreatmentKind::Frontend:
        s.cinematic?NativeXboxTreatmentKind::Cinematic:NativeXboxTreatmentKind::Dynamic;
    const auto& subject=owner->subject;
    const NativeXboxTreatmentInput input{kind,copy::publishedWorldClockTicks,copy::publishedWallClockTicks,
        sim::worldClockState.seconds,cinematicDirector,view.primaryBlendActive,
        !garage&&subject.recoveringTime,garage?std::nullopt:subject.perpetrator,
        garage?std::nullopt:subject.engineNitrousActive};
    if(!s.producer.Update(input,error))return false;
    const auto v=s.producer.Channels();
    const auto curve=[&](unsigned offset){return xbox::Vector{v[offset/4],v[offset/4+4],v[offset/4+8],v[offset/4+12]};};
    p.look.monochromeCurve=curve(0x14);p.look.colourCurve=curve(0x54);p.look.bloomCurve=curve(0xb4);
    p.look.monochromeAmount=v[0x90/4];p.look.colourAmount=v[0x94/4];p.look.desaturation=v[0x98/4];
    p.look.colourTint={v[0xa0/4],v[0xa4/4],v[0xa8/4],0};
    p.look.brightnessPulse=v[0x174/4];p.look.vignettePulse=v[0x17c/4];
    xbox::MotionInputs motion{};
    motion.directionalStrength=1;
    motion.treatmentMotion=v[0x178/4];
    motion.renderAspect=static_cast<float>(s.width)/s.height;
    motion.edgeMode=xbox::MotionEdgeMode::FixDiagonal;
    const bool optionEnabled=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::OverBright)!=0;
    xbox::ApplyMotionControls(motion,optionEnabled,view.nisPermission,view.moverKind,view.outsidePov);
    xbox::CaptureMotionCamera(&view.frame,motion.camera);
    const auto blur=xbox::CalculateMotionBlur(motion);
    p.visual.blur.x=blur.bias;
    p.visual.blur.y=blur.radialStrength;
    if(!xbox::BuildTreatmentQuad({s.width,s.height,s.height,false,blur.edges},frame.vertices)) {
        error="invalid Xbox treatment viewport";return false;
    }
    if(!xbox::RenderNativeFrame(s.device,Code(),frame,p)){error="cannot render native Xbox HDR/VT stage";return false;}
    // Cars consume the completed frame's look at the next scene draw.
    owner->looks[garage]=p.look;
    if(native::EnableIsolatedXboxPresentationForFrame(s.device)<0){error="cannot mark native Xbox presentation gamma";return false;}
    if(!s.reported) {
        LogInfo("Native Xbox HDR/VT stage active: authored %08x look, %ux%u scene/depth resolve (source samples=%u, resolved samples=1), luminance adaptation and bloom before UI, console gamma after UI; material profile remains %u (full Xbox readiness pending)",
            s.collections[garage?1:(s.cinematic?2:0)]->key,s.width,s.height,s.sourceSamples,unsigned(native::ActiveGraphicsProfile(s.device)));
        s.reported=true;
    }
    return true;
}
}
