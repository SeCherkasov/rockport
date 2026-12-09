#include "game/car/render/native_vehicle_flares.h"
#include "game/render/lighting/vehicle_flare_trail.h"
#include "platform/framepacing.h"
#include "game/car/render/car_flare_native.h"
#include "game/sim/clock.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/render/lighting/flare_numeric.h"
#include "game/render/lighting/outer_flare.h"
#include "game/render/lighting/xbox360_environment_format.h"
#include "game/render/scene/scene_view.h"
#include "game/render/scene/view_projection.h"
#include "game/render/resources/texture_archive.h"
#include "game/world/collision/world_queries.h"
#include "game/math/precision_arithmetic.h"
#include "platform/native_frontend_window.h"
#include "platform/render/native.h"
#include "platform/render/materials.h"
#include "platform/game_directory.h"
#include "core/config.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>

namespace nfs::car {
namespace {
namespace graphics=platform::render;
namespace gpu=graphics::gpu;
unsigned Word(const void* p){unsigned v;std::memcpy(&v,p,4);return v;}
unsigned Crc(std::span<const unsigned char> bytes){unsigned crc=~0u;for(auto b:bytes){crc^=b;for(unsigned i=0;i<8;++i)crc=(crc>>1)^(0xedb88320u&(0u-(crc&1u)));}return ~crc;}
struct Configuration {
    // UpdateLightTextures505350 publishes three entries at915114. These
    // are independent of SunResources503790's five shader9 textures915A18.
    std::array<unsigned,3> textureKeys{};
    std::array<render::FlareGlowParameters,22> pc{},xbox{};
    bool Load(const std::filesystem::path& root,std::string& error){
        std::ifstream manifest(platform::BundledAssetPath("manifests/vehicle-light-flares.txt"));
        if(!manifest){error="cannot open installed vehicle flare bindings";return false;}
        std::map<unsigned,unsigned> collections;std::string line;bool pooled=false;
        while(std::getline(manifest,line)){
            std::istringstream row(line);std::string tag;if(!(row>>tag)||tag[0]=='#')continue;
            if(tag=="pooled-sun"){
                auto& p=pc[21];std::string extra;
                if(pooled||!(row>>p.minimumSize>>p.maximumSize>>p.red>>p.green>>p.blue>>p.opacity>>
                    p.facingExponent>>p.eyeOffset>>p.minimumDepthScale>>p.maximumDepthScale>>p.textureIndex)||(row>>extra)){
                    error="invalid pooled sun glow binding";return false;
                }
                pooled=true;xbox[21]=p;continue;
            }
            unsigned index,key;std::string extra;
            if(!(row>>index>>std::hex>>key)||(row>>extra)||!key){error="invalid flare resource binding";return false;}
            if(tag=="texture"&&index<textureKeys.size()&&!textureKeys[index])textureKeys[index]=key;
            else if(tag=="flare"&&(index==1||index==2||index==3||index==5||index==6||index==7||index==10||index==11||index==12)&&!collections.contains(index))collections[index]=key;
            else {error="unknown or duplicate vehicle flare binding";return false;}
        }
        if(!pooled||pc[21].textureIndex<0||unsigned(pc[21].textureIndex)>=textureKeys.size()||
           collections.size()!=9||std::find(textureKeys.begin(),textureKeys.end(),0)!=textureKeys.end()){
            error="incomplete installed vehicle flare bindings";return false;
        }
        attrib::NativeAttributeAccess attributes;
        if(!attributes.image.Load(root/"GLOBAL/attributes.bin","db",error))return false;
        std::map<unsigned,std::array<unsigned char,0x2c>> records;
        for(const auto& [type,key]:collections){
            const auto* c=attributes.image.Find(0xc7c5806du,key);
            if(!c||!attributes.image.Range(c->base,0x2c)){error="missing authored lightflare collection";return false;}
            std::memcpy(records[key].data(),attributes.image.bytes.data()+c->base,0x2c);
        }
        const auto publish=[&](auto& target){
            for(const auto& [type,key]:collections){const auto* r=records[key].data();auto& p=target[type];
                const auto f=[&](unsigned at){return std::bit_cast<float>(Word(r+at));};
                p={f(0x10),f(0x24),f(0)*255.f,f(4)*255.f,f(8)*255.f,f(12)*255.f,
                   f(0x18),f(0x28),f(0x14),f(0x20),std::bit_cast<int>(Word(r+0x1c))};
            }
        };
        publish(pc);
        // Apply only the assigned class's original Part1 number commands to
        // private serialized copies. PC and existing VLT records remain intact.
        using namespace render::xbox360_environment;
        std::ifstream file(platform::BundledAssetPath("profiles/xbox360/environment.bin"),std::ios::binary|std::ios::ate);
        if(!file||file.tellg()!=kEnvironmentPackBytes){error="invalid flare Xbox environment size";return false;}
        std::vector<unsigned char> bytes(kEnvironmentPackBytes);file.seekg(0);file.read(reinterpret_cast<char*>(bytes.data()),bytes.size());
        const unsigned counts[]{4,5,8,7,102,16,78,16,4,52,40};
        bool valid=bool(file)&&std::memcmp(bytes.data(),"XEP4",4)==0;
        for(unsigned i=0;i<std::size(counts);++i)valid=valid&&Word(bytes.data()+4+i*4)==counts[i];
        if(!valid||Crc(std::span(bytes).first(bytes.size()-4))!=Word(bytes.data()+bytes.size()-4)){
            error="invalid flare Xbox environment header/CRC";return false;
        }
        // The old fixed pack's4596 bytes included its trailing CRC. XEP4
        // places Part1's count in that old CRC cell, after car-shadow words.
        constexpr unsigned operationsAt=4592;
        if(Word(bytes.data()+operationsAt)!=kPart1OperationCount){error="invalid flare Xbox operation count";return false;}
        for(unsigned i=0;i<kPart1OperationCount;++i){const auto* op=bytes.data()+operationsAt+4+i*32;
            if(Word(op)!=0xc7c5806du||!records.contains(Word(op+4)))continue;
            const auto* c=attributes.image.Find(0xc7c5806du,Word(op+4));
            const auto at=attributes.Value(*c,Word(op+8));const unsigned component=Word(op+16);
            if(Word(op+12)!=~0u||Word(op+20)>1||component>3||at<c->base||
               !attributes.image.Range(at,std::size_t(component)*4+4)||
               at-c->base>0x2c-std::size_t(component)*4-4){
                error="invalid lightflare Xbox numeric command";return false;
            }
            const auto offset=at-c->base+component*4;
            const unsigned value=Word(op+(offset==0x1c?28:24));
            std::memcpy(records[c->key].data()+offset,&value,4);
        }
        publish(xbox);
        for(const auto* set:{&pc,&xbox})for(const auto& [type,key]:collections){
            const auto& p=(*set)[type];
            if(p.textureIndex<0||unsigned(p.textureIndex)>=textureKeys.size()){
                error="invalid authored flare texture index";return false;
            }
        }
        return true;
    }
};
std::shared_ptr<Configuration> Resources(const std::filesystem::path& root,std::string& error){
    static std::map<std::filesystem::path,std::weak_ptr<Configuration>> cache;
    auto& entry=cache[root];if(auto owner=entry.lock())return owner;
    auto next=std::make_shared<Configuration>();if(!next->Load(root,error))return {};
    entry=next;return next;
}
float Intensity(unsigned name,unsigned on,unsigned broken){
    float value=0;unsigned mask=0;
    switch(name){
    case 0x31a66786u:mask=8;value=(on&mask)?16.5f:.5f;break;
    case 0xbf700a79u:mask=16;value=(on&mask)?16.5f:.5f;break;
    case 0xa2a2fc7cu:mask=32;value=(on&mask)?16.5f:0;break;
    case 0x7a5b2f25u:mask=64;value=(on&64)?17.f:0;break;
    case 0x7adf7ef8u:mask=128;value=((on&64)&&!(broken&64)?1.f:0)+((on&128)?16.f:0);break;
    }
    return broken&mask?0:std::min(value,1.f);
}
}
struct NativeVehicleFlares::Impl {
    struct Marker {unsigned name,partSlot,drawIndex;render::FlareRecord record;NativeVehicleMatrix localToBody;};
    std::vector<Marker> markers;
    std::vector<std::uint8_t> visibleDraws;
    std::vector<unsigned> activeMarkers;
    void SelectVisibleMarkers(){
        activeMarkers.clear();policeOrder.clear();
        for(unsigned i=0;i<markers.size();++i){
            const auto& marker=markers[i];
            if(!visibleDraws.empty()&&
               (marker.drawIndex>=visibleDraws.size()||!visibleDraws[marker.drawIndex]))continue;
            if(marker.record.type==3){
                const auto prior=std::find_if(activeMarkers.begin(),activeMarkers.end(),[&](unsigned j){
                    return markers[j].record.type==3&&markers[j].name==marker.name;
                });
                if(prior!=activeMarkers.end()){
                    if(markers[*prior].partSlot<=marker.partSlot)*prior=i;
                    continue;
                }
            }
            activeMarkers.push_back(i);
        }
        if(std::none_of(activeMarkers.begin(),activeMarkers.end(),[&](unsigned i){
            return markers[i].record.type>=5&&markers[i].record.type<12;
        }))return;
        auto sorted=activeMarkers;
        std::stable_sort(sorted.begin(),sorted.end(),[&](unsigned a,unsigned b){
            return markers[a].partSlot>markers[b].partSlot;
        });
        for(unsigned ordinal=0;ordinal<sorted.size();++ordinal){
            const auto i=sorted[ordinal];const auto type=markers[i].record.type;
            if(type>=5&&type<12)policeOrder.emplace_back(ordinal,i);
        }
    }
    // Authored ordinal and marker index; marker storage can reallocate during load.
    std::vector<std::pair<unsigned,unsigned>> policeOrder;
    std::shared_ptr<Configuration> resources;
    const render::TextureArchive* textures=nullptr;
    unsigned renderKind=0;
    graphics::Material* materials[2]{};
    void* declaration=nullptr;
    ~Impl(){for(auto* material:materials)if(material)graphics::ReleaseMaterial(material);if(declaration)graphics::ReleaseObject(declaration);}
};
NativeVehicleFlares::NativeVehicleFlares():impl_(std::make_unique<Impl>()){}
NativeVehicleFlares::~NativeVehicleFlares()=default;
bool NativeVehicleFlares::Load(const std::filesystem::path& root,std::string& error,unsigned kind,const render::TextureArchive* textures){
    impl_->resources=Resources(root,error);impl_->renderKind=kind;impl_->textures=textures;
    return bool(impl_->resources);
}
bool NativeVehicleFlares::PrepareGpu(platform::frontend::Window& window,std::string& error){
    auto& s=*impl_;void* device=window.Device();
    if(!device||!s.resources){error="vehicle flare preparation requires a loaded owner and device";return false;}
    for(unsigned profile=0;profile<2;++profile)if(!s.materials[profile]){
        const long created=profile?graphics::CreateNativeXboxMaterial(device,"worldprelit",&s.materials[profile]):
            graphics::CreateMaterial(device,"worldprelit",nullptr,&s.materials[profile]);
        if(created<0){error="cannot prepare authored vehicle flare material before frame";return false;}
        if(profile){
            // ASI1002E9A0 initializes gWorldPrelit's DIFFUSECOLOUR to ones;
            //10034DA5/1003747E publishes STANDARD_BRIGHTNESS=2 globally.
            // Private native owners do not enter the legacy registry writer.
            const float white[]{1,1,1,1};
            auto* diffuse=graphics::FindMaterialParameter(s.materials[profile],"DiffuseColour");
            auto* brightness=graphics::FindMaterialParameter(s.materials[profile],"Brightness");
            if(!diffuse||!brightness||graphics::MaterialSetVector(s.materials[profile],diffuse,white)<0||
                graphics::MaterialSetFloatWords(s.materials[profile],brightness,0x40000000u)<0){
                error="cannot publish authored Xbox worldprelit flare constants";return false;
            }
        }
    }
    if(!s.declaration){
        const graphics::VertexElement elements[]{
            {{0,0,0,3,gpu::VertexAttribute::Type::Float,false,false},0,0},
            {{0,12,1,4,gpu::VertexAttribute::Type::Byte,true,true},10,0},
            {{0,16,2,2,gpu::VertexAttribute::Type::Float,false,false},5,0}};
        if(graphics::CreateVertexDeclaration(device,elements,&s.declaration)<0){error="cannot prepare vehicle flare declaration before frame";return false;}
    }
    return true;
}
void NativeVehicleFlares::AddModel(const render::SolidModel& model,unsigned slot,unsigned drawIndex,const NativeVehicleMatrix* localToBody){
    AddModel(model,slot,drawIndex,localToBody,false);
}
void NativeVehicleFlares::AddModel(const render::SolidModel& model,unsigned slot,unsigned drawIndex,const NativeVehicleMatrix* localToBody,bool conditional){
    for(const auto& bytes:model.markers){
        const unsigned name=Word(bytes.data());
        unsigned type=0;
        if(name==0x31a66786u||name==0xbf700a79u||name==0xa2a2fc7cu)type=impl_->renderKind==2?2:1;
        else if(name==0x7a5b2f25u||name==0x7adf7ef8u)type=3;
        else if(name==0x1e4150b4u)type=5;
        else if(name==0xe662c161u)type=6;
        else if(name==0xb4348dbau)type=7;
        else if(name==0x41489594u)type=10;
        else if(name==0x6a52a241u)type=11;
        else if(name==0x28cd78f5u)type=12;
        else if(name==0x7a5bcf69u||name==0x9db90133u||name==0xd09091c6u)type=0;
        else continue;
        const NativeVehicleMatrix identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        Impl::Marker marker{name,slot,drawIndex,{},localToBody?*localToBody:identity};
        std::memcpy(marker.record.position,bytes.data()+0x40,12);
        std::memcpy(marker.record.axis,bytes.data()+0x30,12);
        marker.record.type=static_cast<signed char>(type);marker.record.flags=type>=5?2:4;
        if(type==3&&!conditional){
            auto prior=std::find_if(impl_->markers.begin(),impl_->markers.end(),[&](const auto& p){return p.name==name;});
            if(prior!=impl_->markers.end()){if(prior->partSlot<=slot)*prior=marker;continue;}
        }
        impl_->markers.push_back(marker);
    }
    //74DF10 counts only selected, visible markers toward police ordinals.
    impl_->SelectVisibleMarkers();
}
void NativeVehicleFlares::SetModelVisibility(std::span<const std::uint8_t> visible){
    if(visible.size()==impl_->visibleDraws.size()&&std::equal(visible.begin(),visible.end(),impl_->visibleDraws.begin()))return;
    impl_->visibleDraws.assign(visible.begin(),visible.end());impl_->SelectVisibleMarkers();
}
unsigned NativeVehicleFlares::MarkerCount()const{return unsigned(impl_->activeMarkers.size());}
bool NativeVehicleFlares::Emit(std::span<const NativeVehicleMatrix> worlds,const float* view,const float* vp,const float* eye,
        unsigned width,unsigned height,unsigned wanted,unsigned held,bool xbox,std::vector<NativeVehicleFlareQuad>& out,std::string& error,float projectionScale,
        render::PooledFlareState* pool,int viewIndex,const float* opacity,bool hidden,float blinkOffset,int filter,const NativeVehicleMatrix* trailPose)const{
    out.clear();if(!impl_->resources||!impl_->textures||!view||!vp||!eye||!width||!height){error="invalid native vehicle flare frame or race texture owner";return false;}
    auto& resources=*impl_->resources;
    struct Producer final:render::FlareServices {
        Configuration& resources;const render::TextureArchive& textures;std::vector<NativeVehicleFlareQuad>& output;
        Producer(Configuration& r,const render::TextureArchive& t,std::vector<NativeVehicleFlareQuad>& o):resources(r),textures(t),output(o){}
        render::FlareViewer* FirstViewer(render::SceneView&)override{return nullptr;}
        void* Texture(int index)override{
            if(index<0||unsigned(index)>=resources.textureKeys.size())return nullptr;
            auto& key=resources.textureKeys[index];
            return textures.Find(key)?&key:nullptr;
        }
        void* ReflectionTexture()override{return nullptr;}
        void Quad(render::SceneView&,const void* polygon,void* texture)override{
            const auto* p=static_cast<const unsigned char*>(polygon);NativeVehicleFlareQuad q;q.textureKey=*static_cast<unsigned*>(texture);
            for(unsigned i=0;i<4;++i){auto& v=q.vertices[i];std::memcpy(&v,p+i*16,12);unsigned colour=Word(p+0x80+i*4);
                v.colour=(colour&0xff000000u)|((colour&255u)<<16)|(colour&0xff00u)|((colour>>16)&255u);
                std::memcpy(&v.u,p+0x40+i*8,8);
            }
            output.push_back(q);
        }
    } producer(resources,*impl_->textures,out);
    render::ViewProjectionPrefix projection{};std::memcpy(const_cast<float*>(projection.view.elements),view,64);
    std::memcpy(const_cast<float*>(projection.viewProjection.elements),vp,64);render::ViewProjection::ExtractFrustumPlanes(projection);
    std::array<float,20> camera{};std::copy_n(view,16,camera.begin());std::copy_n(eye,3,camera.begin()+16);
    render::SceneView scene{};scene.platform=&projection;scene.camera=camera.data();scene.index=viewIndex;scene.enabled=1;
    if(projectionScale>0)scene.projectionScale=projectionScale;
    else {
        NativeVehicleMatrix inverseView,perspective;
        graphics::MatrixInverse(inverseView.data(),nullptr,view);
        graphics::MatrixMultiply(perspective.data(),inverseView.data(),vp);
        scene.projectionScale=math::WithPrecision([&]<class Real>(){
            return math::StoreCalculation32(Real(perspective[0])*Real(width)*Real(.5f));
        });
    }
    const auto& parameters=xbox?resources.xbox:resources.pc;
    render::FlareGlowLayerPair layers[22]{};
    for(unsigned type:{1u,2u,3u,5u,6u,7u,10u,11u,12u,21u})layers[type][0]=&parameters[type];
    const int enabled=1,flow=6,w=int(width),h=int(height);
    const float lower=1.2f,upper=10,radius=50,facing=.96f,near=32000,far=40000,nearOrdinary=3900,farOrdinary=4000,stretch=4,rotation=240;
    float reflectionRadius=10,currentIntensity=0,currentRotation=0;
    const world::WorldQueryScene world{};
    render::FlareEnvironment environment{enabled,flow,nullptr,lower,upper,reflectionRadius,radius,facing,near,far,nearOrdinary,farOrdinary,
        stretch,rotation,currentIntensity,currentRotation,w,h,layers,22,world,producer};
    if(pool){
        struct Source final:render::PooledFlareSource {
            const float* opacity;bool hidden;
            Source(const float* p,bool h):opacity(p),hidden(h){}
            const float* Opacity()override{return opacity;}
            bool Hidden(int)override{return hidden;}
        } source(opacity,hidden);
        const NativeVehicleMatrix identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        render::PooledFlareEnvironment pooled{*pool,source,identity.data(),environment};
        render::PooledFlareRenderer::Render(pooled,scene);return true;
    }
    for(unsigned markerIndex:impl_->activeMarkers){
        const auto& marker=impl_->markers[markerIndex];
        if(!trailPose&&marker.drawIndex>=worlds.size()){error="vehicle flare marker has no selected solid frame";return false;}
        if((filter&2)&&marker.record.type!=1)continue;
        if(marker.record.type>=5&&marker.record.type!=12)continue;
        if((filter&1) && (marker.record.type<5 || marker.record.type>12))continue;
        //7431DD: type12 is permanently full, independently of pursuit flags.
        const float intensity=marker.record.type==12?1.f:Intensity(marker.name,wanted,held);if(!(intensity>0))continue;
        auto record=marker.record;
        NativeVehicleMatrix transformed;
        const float* matrix;
        if(trailPose){
            graphics::MatrixMultiply(transformed.data(),marker.localToBody.data(),trailPose->data());
            matrix=transformed.data();
        }else matrix=worlds[marker.drawIndex].data();
        render::FlareArguments args{&scene,&record,matrix,intensity,0,filter&1,0,0,(filter&1)?10.f:1.f};
        render::RenderFlare(environment,args);
    }
    if((filter&2)||!(wanted&0x7000u)||impl_->policeOrder.empty())return true;
    //742DD8..74323D and startup callbacks88B7B0/88B7C0/88B7D0.
    const float multiplier=12.f,scale=1.5f,swing=std::bit_cast<float>(0x3e860a92u),
        phase=std::bit_cast<float>(0x3f490fdbu),redPhase=0,
        bluePhase=std::bit_cast<float>(0x40490fdbu),whiteAmplitude=3;
    const int period=19;int flickerCounter=0,lampCounter=0;
    const float levels[]{1,1,1};
    PoliceFlareTuning police{multiplier,scale,period,flickerCounter,lampCounter,
        swing,phase,redPhase,bluePhase,whiteAmplitude,levels};
    float red=(wanted&0x1000)&&!(held&0x1000)?levels[0]:0,
        blue=(wanted&0x2000)&&!(held&0x2000)?levels[1]:0,
        white=(wanted&0x4000)&&!(held&0x4000)?levels[2]:0;
    const float seconds=math::WithPrecision([&]<class Real>(){return math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(sim::SimulationClock::ElapsedSeconds())+blinkOffset));});
    for(const auto& [index,markerIndex]:impl_->policeOrder){
        const auto& marker=impl_->markers[markerIndex];
        float intensity=0;
        ResolvePoliceFlare(police,marker.name,seconds,int(index),red,blue,white,intensity);
        if(!(intensity>0))continue;
        auto record=marker.record;
        render::FlareArguments args{&scene,&record,worlds[marker.drawIndex].data(),intensity,0,filter&1,0,0,(filter&1)?10.f:1.f};
        render::RenderFlare(environment,args);
    }
    return true;
}
bool NativeVehicleFlares::Render(platform::frontend::Window& window,std::span<const NativeVehicleMatrix> worlds,
        const float* view,const float* vp,const float* eye,unsigned wanted,unsigned held,std::string& error,float projectionScale,float blinkOffset,int viewIndex,int filter,unsigned width,unsigned height){
    const unsigned profile=ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360?1:0;
    std::vector<NativeVehicleFlareQuad> quads;
    if(!Emit(worlds,view,vp,eye,width?width:window.Width(),height?height:window.Height(),wanted,held,profile!=0,quads,error,projectionScale,nullptr,viewIndex,nullptr,false,blinkOffset,filter))return false;
    return RenderQuads(window,quads,view,vp,false,error);
}
bool NativeVehicleFlares::EmitTrail(const render::VehicleFlareHistory& history,
        const float* view,const float* vp,const float* eye,unsigned width,unsigned height,
        unsigned wanted,unsigned held,bool xbox,std::vector<NativeVehicleFlareQuad>& out,
        std::string& error,float projectionScale,float blinkOffset,int viewIndex,float refreshRate)const{
    out.clear();
    const int steps=8; // data_00903694: eight samples in each of three segments.
    bool okay=true;
    std::vector<NativeVehicleFlareQuad> sample;
    math::WithPrecision([&]<class Real>(){
        float position[4];
        render::VisitVehicleFlareTrail<Real>(history.slot,history.positions,history.matrices,
            steps,refreshRate,[&]{return okay?position:nullptr;},
            [&](const float* at,const float* basis){
                NativeVehicleMatrix pose;
                std::copy_n(basis,16,pose.begin());
                std::copy_n(at,3,pose.begin()+12);pose[15]=1;
                okay=Emit({},view,vp,eye,width,height,wanted,held,xbox,sample,error,
                    projectionScale,nullptr,viewIndex,nullptr,false,blinkOffset,2,&pose);
                if(okay)out.insert(out.end(),sample.begin(),sample.end());
            });
    });
    return okay;
}
bool NativeVehicleFlares::RenderTrail(platform::frontend::Window& window,
        const render::VehicleFlareHistory& history,const float* view,const float* vp,
        const float* eye,unsigned wanted,unsigned held,std::string& error,
        float projectionScale,float blinkOffset,int viewIndex,unsigned width,unsigned height){
    std::vector<NativeVehicleFlareQuad> quads;
    if(!EmitTrail(history,view,vp,eye,width?width:window.Width(),height?height:window.Height(),
        wanted,held,ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360,quads,error,
        projectionScale,blinkOffset,viewIndex,float(platform::SelectedSimulationRate())))return false;
    return RenderQuads(window,quads,view,vp,false,error);
}
bool NativeVehicleFlares::RenderPooled(platform::frontend::Window& window,render::PooledFlareState& pool,
        render::SceneView& scene,const float* opacity,bool hidden,std::string& error){
    const auto* projection=static_cast<const render::ViewProjectionPrefix*>(scene.platform);
    const auto* eye=reinterpret_cast<const float*>(static_cast<const char*>(scene.camera)+64);
    const auto* view=const_cast<const float*>(projection->view.elements);
    const auto* vp=const_cast<const float*>(projection->viewProjection.elements);
    std::vector<NativeVehicleFlareQuad> quads;
    if(!Emit({},view,vp,eye,window.Width(),window.Height(),0,0,
        ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360,quads,error,scene.projectionScale,&pool,scene.index,opacity,hidden))return false;
    return RenderQuads(window,quads,view,vp,true,error);
}
bool NativeVehicleFlares::RenderQuads(platform::frontend::Window& window,std::span<const NativeVehicleFlareQuad> quads,
        const float* view,const float* vp,bool pooled,std::string& error){
    if(quads.empty())return true;
    const unsigned profile=ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360?1:0;
    auto& s=*impl_;auto& material=s.materials[profile];void* device=window.Device();
    if(!material||!s.declaration){error="native vehicle flare GPU owner was not prepared before frame";return false;}
    if(auto* p=graphics::FindMaterialParameter(material,"WorldViewProj"))graphics::MaterialSetMatrix(material,p,vp);
    const NativeVehicleMatrix identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    NativeVehicleMatrix inverseView,projection;
    graphics::MatrixInverse(inverseView.data(),nullptr,view);
    graphics::MatrixMultiply(projection.data(),inverseView.data(),vp);
    // Shader17's fixed PC technique consumes the same scene matrices as
    // PublishRecordQuad6BE750 / PublishFrameMatrices, with world-space quads.
    graphics::SetSceneMatrix(device,graphics::SceneMatrix::World,0,identity.data());
    graphics::SetSceneMatrix(device,graphics::SceneMatrix::View,0,view);
    graphics::SetSceneMatrix(device,graphics::SceneMatrix::Projection,0,projection.data());
    const auto saved=graphics::GetPipelineState(device);bool okay=true;
    for(const auto& q:quads){
        if(auto* p=graphics::FindMaterialParameter(material,"diffusemap"))graphics::MaterialSetTexture(material,p,s.textures->Image(q.textureKey));
        unsigned passes=0;if(graphics::BeginMaterial(material,&passes,0)<0){okay=false;break;}
        for(unsigned pass=0;pass<passes&&okay;++pass){
            if(graphics::BeginMaterialPass(material,pass)<0){okay=false;break;}
            auto pipeline=graphics::GetPipelineState(device);pipeline.depth.test=true;pipeline.depth.write=false;pipeline.depth.compare=gpu::Compare::LessEqual;
            pipeline.blend.enabled=true;pipeline.blend.source=gpu::BlendFactor::SourceAlpha;pipeline.blend.destination=gpu::BlendFactor::One;
            pipeline.blend.colourMask=pooled?15:7;pipeline.fragment.alphaTest=false;pipeline.raster.cull=gpu::CullMode::None;
            const auto& v=q.vertices;const NativeVehicleFlareQuad::Vertex vertices[]{v[0],v[1],v[2],v[0],v[2],v[3]};
            okay=graphics::SetPipelineState(device,pipeline)>=0&&graphics::SetVertexDeclaration(device,s.declaration)>=0&&
                graphics::SubmitVertices(device,gpu::Primitive::Triangles,6,vertices,sizeof(vertices[0]))>=0;
            okay=graphics::EndMaterialPass(material)>=0&&okay;
        }
        okay=graphics::EndMaterial(material)>=0&&okay;
    }
    okay=graphics::SetPipelineState(device,saved)>=0&&okay;
    if(!okay)error="cannot submit authored vehicle flare quads";
    return okay;
}
}
