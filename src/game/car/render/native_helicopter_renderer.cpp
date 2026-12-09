#include "game/car/render/native_helicopter_renderer.h"
#include "game/car/parts/native_car_part_resolver.h"
#include "game/frontend/engine/native_garage_renderer.h"
#include "game/render/resources/texture_archive.h"
#include "platform/native_frontend_window.h"
#include "platform/native_video_settings.h"
#include "platform/render/math.h"
#include <unordered_set>
#include <algorithm>
#include <cmath>
namespace nfs::car {
namespace {
constexpr NativeVehicleMatrix modelToDriving{0,0,1,0,-1,0,0,0,0,1,0,0,0,0,0,1};
}
struct NativeHelicopterRenderer::State {
    render::SolidArchive geometry;
    render::TextureArchive textures;
    frontend::native::NativeGarageRenderer renderer;
    std::vector<NativeVehicleMatrix> worlds;
    std::array<float,3> minimum{},maximum{};
};
NativeHelicopterRenderer::NativeHelicopterRenderer()=default;
NativeHelicopterRenderer::~NativeHelicopterRenderer()=default;
bool NativeHelicopterRenderer::Load(platform::frontend::Window& window,
        const std::filesystem::path& root,const NativeVehicleLighting& lighting,std::string& error) {
    auto next=std::make_unique<State>();
    const auto car=root/"CARS/COPHELI",geometry=car/"GEOMETRY.BIN";
    if(!next->geometry.Load(geometry,error)||!next->textures.Load(root/"CARS/TEXTURES.BIN",error)||
       !next->textures.Load(car/"TEXTURES.BIN",error))return false;
    frontend::native::NativeCarPartResolver parts;
    if(!parts.Load(root,error))return false;
    std::vector<NativeVehicleDraw> draws;std::unordered_set<unsigned> selected;
    const unsigned lod=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::CarLod);
    // VehicleRenderConn75D8B0 loads render kind5. Resolve its stock parts
    // against COPHELI's own solids; car wheel/accessory bundles do not apply.
    for(unsigned slot=0;slot<76;++slot) {
        if(slot>=46&&slot<=51)continue;
        const int part=parts.Resolve("COPHELI",slot,0);
        unsigned key=parts.ModelKey(part,0,1-lod);
        const auto* solid=key?next->geometry.Find(key):nullptr;
        if(!solid){key=parts.ModelKey(part,0,0);solid=next->geometry.Find(key);}
        if(solid&&selected.insert(key).second)draws.push_back({solid,modelToDriving});
    }
    bool first=true;
    for(const auto&draw:draws)for(unsigned mask=0;mask<8;++mask){
        const float model[]{(mask&1)?draw.model->maximum[0]:draw.model->minimum[0],(mask&2)?draw.model->maximum[1]:draw.model->minimum[1],(mask&4)?draw.model->maximum[2]:draw.model->minimum[2]};
        const float point[]{-model[1],model[2],model[0]};
        for(unsigned i=0;i<3;++i){if(first)next->minimum[i]=next->maximum[i]=point[i];else{next->minimum[i]=std::min(next->minimum[i],point[i]);next->maximum[i]=std::max(next->maximum[i],point[i]);}}
        first=false;
    }
    if(draws.empty()){error="COPHELI has no selected aircraft geometry";return false;}
    if(!next->textures.Upload(window.Device(),error))return false;
    const std::array materialPaths{root/"GLOBAL/GlobalB.lzc",geometry};
    if(!next->renderer.InitializeVehicle(window,next->textures,draws,materialPaths,lighting,0,error))return false;
    next->worlds.resize(draws.size());state_=std::move(next);return true;
}
std::array<float,3> NativeHelicopterRenderer::HalfExtents(std::span<const float> pivot)const{
    std::array<float,3> extent{};if(!state_)return extent;
    for(unsigned i=0;i<3;++i){const float offset=pivot.size()==3?pivot[i]:0;extent[i]=std::max(std::abs(state_->minimum[i]-offset),std::abs(state_->maximum[i]-offset));}
    return extent;
}
bool NativeHelicopterRenderer::UpdatePose(const NativeVehicleMatrix& pose,
        std::span<const float> pivot,std::string& error) {
    if(!state_||(!pivot.empty()&&pivot.size()!=3)){error="invalid helicopter render pose";return false;}
    auto body=pose;
    // HeliRenderTransform739420 subtracts the rotated localOffset from the
    // body's pose. It does not derive wheel/suspension transforms or lag.
    if(!pivot.empty())for(unsigned axis=0;axis<3;++axis)
        for(unsigned component=0;component<3;++component)
            body[12+axis]-=pivot[component]*pose[component*4+axis];
    NativeVehicleMatrix world;platform::render::MatrixMultiply(world.data(),modelToDriving.data(),body.data());
    for(auto& output:state_->worlds)output=world;
    return true;
}
bool NativeHelicopterRenderer::Render(platform::frontend::Window& window,
        const NativeVehicleMatrix& pose,const float* view,const float* projection,
        const float* eye,std::string& error,std::span<const float> pivot,bool mirrored,void* environmentOverride) {
    if(!UpdatePose(pose,pivot,error))return false;
    // HeliRenderConn7512EC negates only the third basis row of its prepared
    // aircraft matrix. Position/pivot are already settled by 739420.
    if(mirrored)for(auto& world:state_->worlds)for(unsigned i=8;i<11;++i)world[i]=-world[i];
    return state_->renderer.RenderVehicle(window,state_->worlds,view,projection,eye,error,{},0,mirrored?0x401u:0u,environmentOverride);
}
bool NativeHelicopterRenderer::RenderDepth(platform::frontend::Window& window,
        const NativeVehicleMatrix& pose,const NativeVehicleMatrix& projection,
        std::string& error,std::span<const float> pivot) {
    return UpdatePose(pose,pivot,error)&&state_->renderer.RenderVehicleDepth(window,state_->worlds,projection,error);
}
}
