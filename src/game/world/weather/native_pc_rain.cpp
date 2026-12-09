#include "game/world/weather/native_pc_rain.h"
#include "game/world/weather/rain_frame.h"
#include "game/world/weather/rain_render.h"
#include "game/world/weather/rain_levels.h"
#include "game/string/string.h"
#include "game/render/postprocess/screen_effect_geometry.h"
#include "game/render/resources/texture_archive.h"
#include "game/render/scene/native_race_environment.h"
#include "game/frontend/engine/native_garage_platform.h"
#include "game/camera/views/camera_frame.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/native_frontend_window.h"
#include "platform/native_video_settings.h"
#include "platform/render.h"
#include "platform/render/materials.h"
#include "core/config.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <vector>
namespace nfs::world {
namespace {
namespace graphics=platform::render;
namespace gpu=graphics::gpu;
using Matrix=std::array<float,16>;
const Matrix sceneryToSimulation{0,0,1,0,-1,0,0,0,0,1,0,0,0,0,0,1};
std::array<float,3> Scenery(const float* p){return {p[2],-p[0],p[1]};}
unsigned Word(const unsigned char* p){unsigned value;std::memcpy(&value,p,4);return value;}
short Short(const unsigned char* p){short value;std::memcpy(&value,p,2);return value;}
float Number(const unsigned char* p){return std::bit_cast<float>(Word(p));}
void Integer(graphics::Material* m,const char* name,unsigned value){if(auto* p=graphics::FindMaterialParameter(m,name))graphics::MaterialSetInt(m,p,value);}
bool Fail(std::string& error,const char* message){error=message;return false;}
void Release(void*& object){if(object)graphics::ReleaseObject(object);object=nullptr;}
}
struct NativePcRain::State final:RainFrameFocus,RainFrameServices,RainBatchServices,render::RainDropPass {
    RainFrameState frame{};
    std::array<RainFrameDrop,350> drops{};
    std::array<std::array<RainFramePoint,700>,2> points{};
    // Rain_Init73C6B0, tuning904A20..904A98. Resource names and data stay
    // external; these constants define the original emitter's algorithm.
    RainFrameParameters parameters{20,7,6,8,0,0,0,-.03f,1,.3f,
        {.01f,.45f,.05f},{.02f,.02f,.03f,0,0,0,0,0},{.35f,0}};
    RainFocusTarget focus{};
    Matrix focusBasis{},batchMatrix{},sceneryViewProjection{};
    std::array<float,3> focusPosition{},cameraEye{},heading{},motion{};
    struct Zone {
        RainCoverZone cover{};
        TrackBoundaryView boundary{};
        std::vector<TrackBoundaryPoint> points;
    };
    std::vector<Zone> zones;
    bool zonesLoaded=false,seeded=false,okay=true;
    int gameMode=6,paused=0,resetScatter=0,shelter=0,driftPhase=0;
    unsigned view=1,seed=0x23985727u;
    float seconds=0,shelterFraction=0,driftClock=0,previousScatterBase=-1;
    std::uint16_t headings[2]{};
    const render::NativeRaceEnvironment* environment=nullptr;
    graphics::Material* material=nullptr;
    void* device=nullptr;
    void* declaration=nullptr;
    void* texture=nullptr;
    RainDropList marks{};
    graphics::Material* lensMaterial=nullptr;
    void* lensTexture=nullptr;
    void* sceneTexture=nullptr;
    void* sceneSurface=nullptr;
    unsigned width=0,height=0;
    std::vector<RainVertex> vertices,triangles;
    ~State(){if(material)graphics::ReleaseMaterial(material);if(lensMaterial)graphics::ReleaseMaterial(lensMaterial);Release(declaration);Release(sceneSurface);Release(sceneTexture);}
    int Count()const override{return marks.count;}
    const RainDropRecord& Record(int index)const override{return marks.drops[index];}
    void SetFade(float value)override {
        okay=graphics::MaterialSetFloat(lensMaterial,graphics::FindMaterialParameter(lensMaterial,"raindropalpha"),value)>=0&&okay;
    }
    void SetLocalCenter(float (&value)[4])override {
        okay=graphics::MaterialSetVector(lensMaterial,graphics::FindMaterialParameter(lensMaterial,"raindropoffset"),value)>=0&&okay;
    }
    float Aspect()const override{return float(width)/float(height);}
    void Draw(const render::RainVertex (&quad)[4])override {
        if(!okay)return;
        if(graphics::BeginMaterialPass(lensMaterial,0)<0){okay=false;return;}
        okay=graphics::CommitMaterial(lensMaterial)>=0&&
            graphics::SetVertexDeclaration(device,declaration)>=0&&
            graphics::SubmitVertices(device,gpu::Primitive::TriangleStrip,4,quad,sizeof quad[0])>=0;
        okay=graphics::EndMaterialPass(lensMaterial)>=0&&okay;
    }
    const RainFocusTarget* Target() override {return &focus;}
    int Kind()const override{return 1;}
    unsigned short Flag()override{return 0;}
    const RainCoverZone* FindZone(const float* point,int kind)override {
        // FindZone727480: bounds first, then the authored polygon.
        for(const auto& zone:zones){
            if(zone.cover.kind!=kind||point[0]<zone.cover.bounds[0]||point[0]>zone.cover.bounds[2]||
               point[1]<zone.cover.bounds[1]||point[1]>zone.cover.bounds[3])continue;
            if(math::PointInsideRingOnStack(point,zone.points.data(),int(zone.points.size())))return &zone.cover;
        }
        return nullptr;
    }
    bool WindDegrees(const float* eye,float& degrees)override{return environment->WindDegreesAt(eye,degrees);}
    float* AllocateMatrix()override{return batchMatrix.data();}
    std::span<RainVertex> Begin(unsigned,void*,const float*,unsigned quads)override {
        vertices.resize(quads*4);return vertices;
    }
    void End(unsigned written)override {
        if(!written||!okay)return;
        Matrix matrix;graphics::MatrixMultiply(matrix.data(),batchMatrix.data(),sceneryViewProjection.data());
        if(auto* p=graphics::FindMaterialParameter(material,"WorldViewProj"))okay=graphics::MaterialSetMatrix(material,p,matrix.data())>=0;
        if(auto* p=graphics::FindMaterialParameter(material,"diffusemap"))okay=graphics::MaterialSetTexture(material,p,texture)>=0&&okay;
        triangles.clear();triangles.reserve(written/4*6);
        for(unsigned i=0;i+3<written;i+=4)for(unsigned at:{3u,0u,1u,1u,2u,3u})triangles.push_back(vertices[i+at]);
        const auto saved=graphics::GetPipelineState(device);
        unsigned passes=0;
        if(graphics::BeginMaterial(material,&passes,0)<0){okay=false;return;}
        for(unsigned pass=0;pass<passes&&okay;++pass){
            if(graphics::BeginMaterialPass(material,pass)<0){okay=false;break;}
            auto pipeline=graphics::GetPipelineState(device);
            pipeline.depth.test=true;pipeline.depth.write=false;
            pipeline.raster.cull=gpu::CullMode::None;
            // Publish_6C68B0 selects the authored TextureInfo blend mode.
            // RAINDROP uses mode 1 (SRCALPHA/INVSRCALPHA), not additive mode 2.
            pipeline.blend.enabled=true;pipeline.blend.colourMask=7;
            okay=graphics::SetPipelineState(device,pipeline)>=0&&
                graphics::SetVertexDeclaration(device,declaration)>=0&&
                graphics::SubmitVertices(device,gpu::Primitive::Triangles,unsigned(triangles.size()),triangles.data(),sizeof(RainVertex))>=0;
            okay=graphics::EndMaterialPass(material)>=0&&okay;
        }
        okay=graphics::EndMaterial(material)>=0&&okay;
        okay=graphics::SetPipelineState(device,saved)>=0&&okay;
    }
    bool LoadZones(std::span<const unsigned char> bytes,std::string& error){
        if(zonesLoaded)return true;
        while(!bytes.empty()){
            if(bytes.size()<0x44)return Fail(error,"truncated rain shelter zone");
            const unsigned kind=Word(bytes.data());
            const int size=Short(bytes.data()+0x42),count=Short(bytes.data()+0x40);
            if(size<0x44||unsigned(size)>bytes.size()||count<0||std::size_t(count)*8>unsigned(size)-0x44)
                return Fail(error,"invalid rain shelter zone layout");
            if((kind==3||kind==4||kind==5||kind==7)&&count>=3){
                Zone zone;zone.cover.kind=short(kind);zone.cover.height=Number(bytes.data()+0x14);
                std::memcpy(zone.cover.bounds,bytes.data()+0x20,16);
                zone.points.resize(count);std::memcpy(zone.points.data(),bytes.data()+0x44,count*8);
                zones.push_back(std::move(zone));
            }
            bytes=bytes.subspan(size);
        }
        for(auto& zone:zones){zone.boundary.points=zone.points;zone.cover.boundary=&zone.boundary;}
        zonesLoaded=true;return true;
    }
    void Seed(){
        SeedRainDropList(marks,seed);
        frame.drops=drops;frame.front=0;frame.rear=1;
        frame.points={std::span(points[0]),std::span(points[1])};frame.counts[1]=350;
        frame.weights[0]=.3f;frame.weights[1]=.15f;frame.weights[2]=frame.weights[3]=1;
        std::copy_n(parameters.emitterDirection,3,frame.direction);
        for(unsigned i=0;i<drops.size();++i){
            drops[i]={2,1,static_cast<unsigned char>(static_cast<unsigned>(math::RandomScaledFrom_45d9e0(2,&seed))),0};
            auto& at=points[0][i*2];
            at.value[0]=float(math::RandomScaledFrom_45d9e0(20,&seed))-10+8;
            at.value[1]=float(math::RandomScaledFrom_45d9e0(7,&seed))-3.5f;
            at.value[2]=float(math::RandomScaledFrom_45d9e0(6,&seed));
            points[1][i*2]=at;
        }
        seeded=true;
    }
};
NativePcRain::NativePcRain():state_(std::make_unique<State>()){}
NativePcRain::~NativePcRain()=default;
bool NativePcRain::InTunnelStrict()const{return state_->frame.solidRoof!=0||state_->frame.otherRoof!=0;}
bool NativePcRain::Prepare(platform::frontend::Window& window,render::TextureArchive& worldTextures,
        const render::TextureArchive* shared,std::span<const unsigned char> zones,std::string& error){
    if(ConfiguredGraphicsProfile()!=GraphicsProfile::PC)return true;
    auto& s=*state_;
    if(!s.LoadZones(zones,error))return false;
    if(!s.seeded)s.Seed();
    s.device=window.Device();
    if(!s.material){
        const unsigned key=str::Hash("RAINDROP");
        const render::TextureAsset* asset=worldTextures.Find(key);
        if(asset){if(!worldTextures.EnsureImage(s.device,key,error))return false;s.texture=worldTextures.Image(key);}
        else if(shared){asset=shared->Find(key);s.texture=shared->Image(key);}
        if(!asset||!s.texture)return Fail(error,"missing authored PC RAINDROP texture");
        if(graphics::CreateMaterial(s.device,"particles",nullptr,&s.material)<0)return Fail(error,"cannot create native PC rain material");
        const graphics::VertexElement elements[]{
            {{0,0,0,3,gpu::VertexAttribute::Type::Float,false,false},0,0},
            {{0,12,1,4,gpu::VertexAttribute::Type::Byte,true,true},10,0},
            {{0,16,2,2,gpu::VertexAttribute::Type::Float,false,false},5,0}};
        if(graphics::CreateVertexDeclaration(s.device,elements,&s.declaration)<0)return Fail(error,"cannot create native PC rain declaration");
        frontend::native::PublishNativeGaragePlatformSurface(s.material,*asset);
        Integer(s.material,"ColorWriteMode",7);Integer(s.material,"Cull_Mode",unsigned(gpu::CullMode::None));
    }
    if(!s.lensMaterial){
        const unsigned key=str::Hash("RAINDROPPC");
        if(worldTextures.Find(key)){if(!worldTextures.EnsureImage(s.device,key,error))return false;s.lensTexture=worldTextures.Image(key);}
        else if(shared)s.lensTexture=shared->Image(key);
        if(!s.lensTexture)return Fail(error,"missing authored PC RAINDROPPC texture");
        if(graphics::CreateMaterial(s.device,"rain_drop",nullptr,&s.lensMaterial)<0)return Fail(error,"cannot create native PC lens-rain material");
    }
    if(s.width!=window.Width()||s.height!=window.Height()){
        Release(s.sceneSurface);Release(s.sceneTexture);
        const gpu::ImageDesc desc{{window.Width(),window.Height()},gpu::Format::BGRA8,1,1,1,true};
        if(graphics::CreateImage(s.device,desc,&s.sceneTexture)<0||graphics::GetTextureSurface(s.sceneTexture,0,&s.sceneSurface)<0)
            return Fail(error,"cannot create native PC lens-rain scene target");
        s.width=window.Width();s.height=window.Height();
    }
    return true;
}
bool NativePcRain::Render(platform::frontend::Window&,const camera::CameraFrame& camera,const float body[16],
        const float viewProjection[16],const render::NativeRaceEnvironment& environment,
        float seconds,bool paused,std::string& error){
    if(ConfiguredGraphicsProfile()!=GraphicsProfile::PC)return true;
    auto& s=*state_;
    if(!s.material)return Fail(error,"native PC rain was not prepared");
    s.environment=&environment;s.seconds=seconds;s.paused=paused;
    s.focusPosition=Scenery(body+12);
    s.focusBasis={};s.focusBasis[15]=1;
    const auto forward=Scenery(body+8),up=Scenery(body+4),right=Scenery(body);
    for(unsigned i=0;i<3;++i){s.focusBasis[i]=forward[i];s.focusBasis[4+i]=-right[i];s.focusBasis[8+i]=up[i];}
    s.focus={s.focusBasis.data(),s.focusPosition.data()};
    float eye[3],heading[3],motion[3];
    std::memcpy(eye,reinterpret_cast<const char*>(&camera)+0x40,12);
    std::memcpy(heading,reinterpret_cast<const char*>(&camera)+0x50,12);
    std::memcpy(motion,reinterpret_cast<const char*>(&camera)+0x200,12);
    s.cameraEye=Scenery(eye);s.heading=Scenery(heading);s.motion=Scenery(motion);
    if(!paused){
        AdvanceRainMarks(s.marks,s.frame.drift.fraction,{seconds,s.motion.data(),1,false,
            !platform::ReadNativeVideoDetail(platform::NativeVideoDetail::Rain),s.seed,.0001f,.2f,.0025f});
        float intensity=environment.RainIntensityAt(s.cameraEye.data());
        // The native route has one main view (layout mode 1), independent
        // of the close/far chase POV. The split-view reduction is inapplicable.
        if(!platform::ReadNativeVideoDetail(platform::NativeVideoDetail::Rain))intensity=0;
        math::WithPrecision([&]<class Real>(){
            const auto r=[](math::Calculation value){return math::RoundCalculation<Real>(value);};
            const auto inverse=r(math::Calculation(1)/(seconds==0?.001f:seconds));
            const auto next=r(r(r(math::Calculation(intensity)-s.frame.drift.fraction)/inverse)+s.frame.drift.fraction);
            s.frame.drift.fraction=math::StoreCalculation32(next);
            if(intensity==0&&next<.01f)s.frame.drift.fraction=0;
            if(s.frame.drift.fraction>1)s.frame.drift.fraction=1;
        });
        SetRainFraction(s.frame.drift,s.frame.drift.fraction);
        s.frame.quotas[1]=unsigned(s.frame.drift.angles[1]);
        RainFrameRuntime runtime{s.gameMode,s.paused,s.seconds,s.focusBasis.data(),s.cameraEye.data(),s.motion.data(),s.view,
            s,s,s.parameters,s.resetScatter,s.shelterFraction,s.shelter,s.headings,s.driftPhase,s.driftClock,s.previousScatterBase,s.seed};
        if(!s.frame.scatterBases[0])ResetRainScatter(s.frame,runtime);
        UpdateRainFrame(s.frame,runtime);
    }
    graphics::MatrixMultiply(s.sceneryViewProjection.data(),sceneryToSimulation.data(),viewProjection);
    s.okay=true;
    if(platform::ReadNativeVideoDetail(platform::NativeVideoDetail::Rain))
        PublishFallingRainBatch(s.frame,s.heading.data(),0x80808080u,1,s.texture,s);
    return s.okay||Fail(error,"cannot submit native PC rain batch");
}
bool NativePcRain::RenderLens(platform::frontend::Window&,std::string& error){
    if(ConfiguredGraphicsProfile()!=GraphicsProfile::PC||!platform::ReadNativeVideoDetail(platform::NativeVideoDetail::Rain))return true;
    auto& s=*state_;
    if(!s.marks.count)return true;
    // RainDropRenderer6D4620 resolves the completed scene before sampling it
    // through the authored RAINDROPPC displacement texture; HUD follows it.
    void* display=nullptr;void* depth=nullptr;
    if(graphics::GetBackBuffer(s.device,&display)<0||graphics::GetDepthSurface(s.device,&depth)<0){
        Release(display);Release(depth);return Fail(error,"cannot borrow PC lens-rain view");
    }
    const auto saved=graphics::GetPipelineState(s.device);
    s.okay=graphics::CopySurface(s.device,display,s.sceneSurface)>=0&&
        graphics::SetRenderTarget(s.device,0,display)>=0&&graphics::SetDepthSurface(s.device,nullptr)>=0;
    unsigned passes=0;
    const bool begun=graphics::BeginMaterial(s.lensMaterial,&passes,0)>=0;
    s.okay=begun&&s.okay;
    if(begun){
        s.okay=graphics::MaterialSetTexture(s.lensMaterial,graphics::FindMaterialParameter(s.lensMaterial,"diffusemap"),s.sceneTexture)>=0&&s.okay;
        s.okay=graphics::MaterialSetTexture(s.lensMaterial,graphics::FindMaterialParameter(s.lensMaterial,"displacemap"),s.lensTexture)>=0&&s.okay;
        render::RenderRainDrops(s);
        s.okay=graphics::EndMaterial(s.lensMaterial)>=0&&s.okay;
    }
    s.okay=graphics::SetDepthSurface(s.device,depth)>=0&&s.okay;
    s.okay=graphics::SetPipelineState(s.device,saved)>=0&&s.okay;
    Release(display);Release(depth);
    return s.okay||Fail(error,"cannot render native PC lens-rain drops");
}
}
