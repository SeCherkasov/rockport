#include "game/render/lighting/native_sun_flare.h"
#include "game/render/lighting/sun_flare_native.h"
#include "game/render/lighting/outer_flare.h"
#include "game/car/render/native_vehicle_flares.h"
#include "game/render/scene/native_race_environment.h"
#include "game/render/scene/scene_view.h"
#include "game/render/scene/view_projection.h"
#include "game/render/resources/texture_archive.h"
#include "game/file/archives/resource_bundle.h"
#include "game/frontend/engine/native_garage_platform.h"
#include "game/camera/views/camera_frame.h"
#include "platform/native_frontend_window.h"
#include "platform/game_directory.h"
#include "platform/render/native.h"
#include "platform/render/materials.h"
#include "core/config.h"
#include "core/log.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <vector>

namespace nfs::render {
namespace {
namespace graphics=platform::render;
namespace native=graphics::native;
namespace gpu=graphics::gpu;
using Bytes=std::span<const unsigned char>;
unsigned Word(const void* p){unsigned w;std::memcpy(&w,p,4);return w;}
unsigned Hash(std::string_view text){unsigned h=~0u;for(unsigned char c:text)h=h*33u+c;return h;}
bool Fail(std::string& error,const char* text){error=text;return false;}
const std::array<float,16> identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
void Integer(graphics::Material*m,const char*name,unsigned x){if(auto*p=graphics::FindMaterialParameter(m,name))graphics::MaterialSetInt(m,p,x);}
void Matrix(graphics::Material*m,const char*name,const void*x){if(auto*p=graphics::FindMaterialParameter(m,name))graphics::MaterialSetMatrix(m,p,x);}
bool ReadRecords(Bytes bytes,std::size_t offset,std::map<unsigned,SunFlareResource>& out,
        std::map<unsigned,std::array<float,3>>& points,std::string& error){
    while(!bytes.empty()){
        if(bytes.size()<8||Word(bytes.data()+4)>bytes.size()-8)return Fail(error,"truncated sun resource chunk");
        const unsigned tag=Word(bytes.data()),size=Word(bytes.data()+4);auto payload=bytes.subspan(8,size);
        if(tag==0x34202u){
            // MeasureBlock4FD330 aligns the first 0x110-byte record, not its header.
            const auto skip=(0-(offset+8))&15;
            if(skip>size||(size-skip)%0x110)return Fail(error,"invalid authored sun record table");
            for(auto at=skip;at+0x110<=size;at+=0x110){const auto*p=payload.data()+at;
                if(Word(p)!=2)continue;
                SunFlareResource record;std::memcpy(&record,p+0x38,sizeof record);
                for(const auto& f:record.flares)if(f.textureIndex>=5)return Fail(error,"sun flare texture index exceeds table");
                out[Word(p+4)]=record;
                std::memcpy(points[Word(p+4)].data(),p+0x20,12);
            }
        }else if(tag==0x80034150u||tag==0x80135000u||tag==0x80135100u){
            if(!ReadRecords(payload,offset+8,out,points,error))return false;
        }
        bytes=bytes.subspan(size+8);offset+=size+8;
    }
    return true;
}
}
struct NativeSunFlare::State final : SunFlareServices,FrontendQuadGpu,FrameMatrixServices {
    void* device=nullptr;
    const TextureArchive* shared=nullptr;
    TextureArchive xboxTextures;
    struct Binding {
        FrontendTexture texture{};
        TextureAsset asset;
        void* retainedSurface=nullptr;
        ~Binding(){if(retainedSurface)graphics::ReleaseObject(retainedSurface);}
    };
    std::array<Binding,5> textures{};
    Binding white{},console{};
    std::map<unsigned,SunFlareResource> records;
    std::map<unsigned,std::array<float,3>> points;
    std::array<float,3> currentPoint{};
    PooledFlareState marks;
    car::NativeVehicleFlares reflected;
    SunFlareResource* current=nullptr;
    unsigned selectKey=0;
    unsigned consoleKey=0;
    std::filesystem::path xboxPack;
    std::string consoleName;
    struct Query final : SunProbeQuery {
        void* object=nullptr;State* owner=nullptr;bool active=false;
        ~Query() override {if(object)graphics::ReleaseObject(object);}
        unsigned Result() override {unsigned count=0;const auto status=native::GetOcclusionQueryResult(object,&count);if(status<0)owner->okay=false;return count;}
        void Issue(unsigned flags) override {
            if(!owner->okay&&flags==2)return;
            if(native::IssueOcclusionQuery(object,flags)<0)owner->okay=false;
            else active=flags==2;
        }
    };
    std::array<Query,4> queries;
    SunProbe probe{};
    SunFlareWorkspace workspace{};
    graphics::Material *pc=nullptr,*xbox=nullptr,*material=nullptr;
    FrameShaderBinding shader{};
    unsigned colourMask=0;
    bool depth=true,okay=true,begun=false,passBegun=false,reported=false,consoleProfile=false;
    const Binding* bound=nullptr;
    bool Bind(Binding& out,const TextureArchive& archive,unsigned key) {
        const auto* asset=archive.Find(key);auto* object=archive.Image(key);
        if(!key||!asset||!object||asset->width>32767||asset->height>32767)return false;
        // The surface retains the native texture across shared archive append,
        // UnloadAfter and ReleaseImages. No borrowed metadata survives Prepare.
        if(native::GetTextureSurface(object,0,&out.retainedSurface)<0)return false;
        out.asset=*asset;std::vector<unsigned char>().swap(out.asset.pixels);
        out.texture={object,key,{short(asset->width),short(asset->height)}};
        return true;
    }
    bool PrepareXbox(std::string& error) {
        if(xbox)return true;
        if(xboxPack.empty()||!xboxTextures.Load(xboxPack,error)||!xboxTextures.Upload(device,error))return false;
        const auto* authored=xboxTextures.Find(consoleKey);
        if(!authored||!Bind(console,xboxTextures,consoleKey))
            return Fail(error,"missing authored SUNCOMBINED sun texture");
        if(graphics::CreateNativeXboxMaterial(device,"fe",&xbox)<0)
            return Fail(error,"cannot prepare Xbox sun shader9 owner");
        ::nfs::render::Matrix(xbox,"WorldViewProj",identity.data());
        return true;
    }
    ~State() override {
        // Queries retain the device and may still reference the last depth draw.
        for(auto& q:queries){if(q.object){graphics::ReleaseObject(q.object);q.object=nullptr;}}
        if(pc)graphics::ReleaseMaterial(pc);if(xbox)graphics::ReleaseMaterial(xbox);
    }
    const Binding* FindBinding(void*object)const {
        for(const auto& t:textures)if(t.texture.object==object)return &t;
        if(white.texture.object==object)return &white;
        return console.texture.object==object?&console:nullptr;
    }
    void SelectCurrent() override {current=&records.at(selectKey);currentPoint=points.at(selectKey);}
    const FrontendTexture* Texture(unsigned index) override {
        if(index>=textures.size()){okay=false;return nullptr;}
        return consoleProfile&&index==0?&console.texture:&textures[index].texture;
    }
    const FrontendTexture* WhiteTexture() override {return &white.texture;}
    const volatile float* Opacity(SceneView&) override {return &opacity;}
    float opacity=0;
    void Begin() override {
        unsigned passes=0;begun=passBegun=false;
        if(graphics::BeginMaterial(material,&passes,0)<0)return void(okay=false);
        begun=true;
        if(!passes||graphics::BeginMaterialPass(material,0)<0){okay=false;return;}
        passBegun=true;
        depth=true;colourMask=0;
        auto state=graphics::GetPipelineState(device);state.depth.test=true;state.depth.write=false;
        state.depth.compare=gpu::Compare::LessEqual;state.blend.colourMask=0;
        if(graphics::SetPipelineState(device,state)<0)okay=false;
    }
    void SetPassCount(unsigned mask) override {colourMask=mask;Integer(material,"FEColorWriteFlag",mask);Integer(material,"ColorWriteMode",mask);}
    long DepthTest(bool enabled) override {depth=enabled;return 0;}
    void End() override {
        if(passBegun){okay=graphics::EndMaterialPass(material)>=0&&okay;passBegun=false;}
        if(begun){okay=graphics::EndMaterial(material)>=0&&okay;begun=false;}
    }
    void BindTexture(void* object) override {
        bound=FindBinding(object);
        if(!bound){okay=false;return;}
        if(auto*p=graphics::FindMaterialParameter(material,"diffusemap"))okay=graphics::MaterialSetTexture(material,p,object)>=0&&okay;
        frontend::native::PublishNativeGaragePlatformSurface(material,bound->asset);
    }
    void BindPendingTexture(void*) override {}
    void ConfigureLayout(bool) override {}
    void ForgetVertexBuffer() override {}
    void ConfigureStencil(bool,unsigned char) override {}
    void CommitMaterial() override {if(graphics::CommitMaterial(material)<0)okay=false;}
    void BeginPass() override {}
    void SubmitTriangleFan(const FrontendQuadVertex(&v)[4]) override {
        if(!okay)return;
        auto state=graphics::GetPipelineState(device);state.depth.test=depth;state.depth.write=false;
        state.depth.compare=gpu::Compare::LessEqual;state.blend.colourMask=colourMask;
        state.raster.cull=gpu::CullMode::None;
        okay=graphics::SetPipelineState(device,state)>=0&&
            graphics::SetSurfaceVertexLayout(device,graphics::SurfaceVertexLayout::PositionColourUv2)>=0&&
            graphics::SubmitVertices(device,gpu::Primitive::TriangleFan,4,v,sizeof(v[0]))>=0;
    }
    void EndPass() override {}
    void DisableStencil() override {}
    void IncrementCounter() override {}
    void RestoreTextureProjection() override {}
    FrameShaderBinding& CurrentShader() override {return shader;}
    void DeviceMatrix(graphics::SceneMatrix kind,const void*m) override {graphics::SetSceneMatrix(device,kind,0,m);}
    void Matrix(FrameMatrixParameter p,const void*m) override {
        if(p==FrameMatrixParameter::WorldViewProjection) ::nfs::render::Matrix(material,"WorldViewProj",m);
    }
    void Vector(FrameMatrixParameter,const void*) override {}
};
NativeSunFlare::NativeSunFlare()=default;
NativeSunFlare::~NativeSunFlare()=default;
bool NativeSunFlare::Prepare(platform::frontend::Window& window,const std::filesystem::path& root,
        const TextureArchive& shared,std::string& error){
    const bool consoleProfile=ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360;
    if(state_&&state_->device==window.Device()&&state_->shared==&shared)
        return !consoleProfile||state_->PrepareXbox(error);
    auto next=std::make_unique<State>();next->device=window.Device();next->shared=&shared;
    std::ifstream file(platform::BundledAssetPath("manifests/sun-flare.txt"));
    if(!file)return Fail(error,"cannot open sun-flare.txt");
    std::filesystem::path recordsPath;std::array<unsigned,5> keys{};unsigned initial=0,white=0;
    std::string line;
    while(std::getline(file,line)){std::istringstream row(line);std::string kind,value;if(!(row>>kind)||kind[0]=='#')continue;
        if(kind=="texture"){unsigned index,key;if(!(row>>index>>std::hex>>key)||index>=keys.size()||keys[index])return Fail(error,"invalid sun texture binding");keys[index]=key;continue;}
        if(!(row>>value))return Fail(error,"invalid sun manifest record");
        if(kind=="records")recordsPath=root/value;
        else if(kind=="initial")initial=Hash(value);
        else if(kind=="select")next->selectKey=Hash(value);
        else if(kind=="white")white=Hash(value);
        else if(kind=="xbox-pack")next->xboxPack=platform::BundledAssetPath(value);
        else if(kind=="xbox-texture"){
            next->consoleName=value;
            if(!(row>>std::hex>>next->consoleKey))return Fail(error,"invalid authored Xbox sun texture key");
        }
        else return Fail(error,"unknown sun manifest record");
    }
    file::ResourceBundle bundle;
    if(recordsPath.empty()||!bundle.Read(recordsPath,error)||!ReadRecords(bundle.Bytes(),0,next->records,next->points,error))return false;
    if(!next->records.contains(initial)||!next->records.contains(next->selectKey))return Fail(error,"missing selected authored sun record");
    next->current=&next->records.at(initial);
    next->currentPoint=next->points.at(initial);
    if(!next->reflected.Load(root,error,0,&shared)||!next->reflected.PrepareGpu(window,error))return false;
    for(unsigned i=0;i<keys.size();++i)if(!next->Bind(next->textures[i],shared,keys[i]))return Fail(error,"missing authored PC sun flare texture");
    if(!next->Bind(next->white,shared,white))return Fail(error,"missing authored WHITE16X16 sun probe texture");
    if(graphics::CreateMaterial(window.Device(),"fe",nullptr,&next->pc)<0)return Fail(error,"cannot prepare PC sun shader9 owner");
    Matrix(next->pc,"WorldViewProj",identity.data());
    if(consoleProfile&&!next->PrepareXbox(error))return false;
    for(unsigned i=0;i<next->queries.size();++i){auto& query=next->queries[i];query.owner=next.get();
        // InitOcclusionQueries6C00D0 leaves failed slots null; Probe6D0350
        // keeps visibility zero and stops the ring at an unavailable query.
        if(native::CreateOcclusionQuery(window.Device(),&query.object)>=0&&query.object)
            next->probe.queries[i]=&query;
    }
    // InitOcclusionQueries6C00D0: enabled, smoothing, completion/index, visibility.
    next->probe.enabled=1;next->probe.smoothing=.5f;next->probe.completed=0;next->probe.index=0;next->probe.opacityScale=1;
    state_=std::move(next);return true;
}
void NativeSunFlare::PlotEnvironmentMarks(const camera::CameraFrame& camera,const NativeRaceEnvironment& sky){
    if(!state_)return;
    auto& s=*state_;s.marks.control.count=0;
    const auto* native=sky.SunPosition();
    const float sun[]{native[2],-native[0],native[1]};
    float eye[3];std::memcpy(eye,camera.unknown00+0x40,12);
    const float anchor[]{eye[2],-eye[0],eye[1]};
    PlotSunAnchorMarks(s.marks,sun,s.currentPoint.data(),anchor);
}
bool NativeSunFlare::RenderEnvironmentMarks(platform::frontend::Window& window,SceneView& view,std::string& error){
    if(!state_)return Fail(error,"pooled sun owner was not prepared");
    // ResolveAmount507770 uses the main view's attached owner. This session
    // has no such owner yet: preserve its null-source exits, not sky_.key.
    return state_->reflected.RenderPooled(window,state_->marks,view,nullptr,false,error);
}
bool NativeSunFlare::Render(platform::frontend::Window& window,const camera::CameraFrame& camera,
        const float vp[16],const NativeRaceEnvironment& sky,std::string& error){
    if(!state_||state_->device!=window.Device())return Fail(error,"sun owner was not prepared");
    auto& s=*state_;s.okay=true;s.consoleProfile=ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360;
    s.material=s.consoleProfile?s.xbox:s.pc;s.opacity=sky.SkyOpacity();
    s.shader={9,true,s.material,{}};
    SceneView view{};view.index=1;view.camera=const_cast<camera::CameraFrame*>(&camera);
    ViewProjectionPrefix projection{};std::memcpy(&projection.viewProjection,vp,64);view.platform=&projection;
    SceneView screen{};ViewProjectionPrefix screenProjection{};
    std::memcpy(&screenProjection.view,identity.data(),64);std::memcpy(&screenProjection.viewProjection,identity.data(),64);
    std::memcpy(&screenProjection.projection,identity.data(),64);screen.platform=&screenProjection;
    FrameMatrixCache cache{};FrameMatrixCounters counters{};
    FrameMatrixEnvironment matrices{&screen,1,identity.data(),nullptr,s.consoleProfile,sky.SunDirection(),identity.data(),cache,counters,s};
    const float width=float(window.Width()),height=float(window.Height()),extent=height?width/height*480.f:640.f;
    const float sx=2/extent,sy=2/480.f;const unsigned stencil=0;const unsigned char enabled=1;
    const FrontendTexture* secondary=nullptr;void* pending=nullptr;
    FrontendQuadEnvironment frontend{sx,sy,stencil,s.consoleProfile,enabled,secondary,pending,s};
    const int flow=6,w=int(window.Width()),h=int(window.Height());const float opacity=s.opacity;
    SunFlareEnvironment environment{s.current,flow,s.consoleProfile,sky.SunPosition(),opacity,w,h,extent,matrices,frontend,s};
    SunFlareArguments args{&view};const auto saved=graphics::GetPipelineState(window.Device());
    RenderSunFlare(environment,s.probe,args,s.workspace);
    // Pair cleanup even if a backend rejects an issued probe draw.
    for(auto& q:s.queries)if(q.active)q.Issue(1);
    if(s.begun)s.End();
    s.okay=graphics::SetPipelineState(window.Device(),saved)>=0&&s.okay;
    if(!s.okay)return Fail(error,"cannot render authored sun flare/query");
    if(!s.reported){LogInfo("Native sun flare: shader9, authored records/textures, four GPU occlusion queries, before visual treatment");s.reported=true;}
    return true;
}
}
