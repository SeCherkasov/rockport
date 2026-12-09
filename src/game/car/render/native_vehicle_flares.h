#pragma once
#include "game/car/render/native_vehicle_draw.h"
#include <memory>
#include <string>
#include <vector>
namespace nfs::platform::frontend {class Window;}
namespace nfs::render {struct PooledFlareState;struct SceneView;struct VehicleFlareHistory;}
namespace nfs::car {
struct NativeVehicleFlareQuad {
    struct Vertex {float x,y,z;unsigned colour;float u,v;};
    std::array<Vertex,4> vertices;
    unsigned textureKey=0;
};
// Installed marker/attribute/texture owners around the unchanged505380
// numerical flare producer. Emit also supports a closed CPU frame.
class NativeVehicleFlares final {
public:
    NativeVehicleFlares();
    ~NativeVehicleFlares();
    bool Load(const std::filesystem::path& root,std::string& error,unsigned renderKind=0,
              const render::TextureArchive* raceTextures=nullptr);
    // Material catalog preparation is forbidden while a frame is recording.
    bool PrepareGpu(platform::frontend::Window&,std::string& error);
    void AddModel(const render::SolidModel&,unsigned partSlot,unsigned drawIndex,
                  const NativeVehicleMatrix* localToBody=nullptr);
    // Conditional solids retain duplicate markers until per-instance selection.
    void AddModel(const render::SolidModel&,unsigned partSlot,unsigned drawIndex,
                  const NativeVehicleMatrix* localToBody,bool conditional);
    void SetModelVisibility(std::span<const std::uint8_t>);
    bool Emit(std::span<const NativeVehicleMatrix> worlds,const float* view,
        const float* viewProjection,const float* eye,unsigned width,unsigned height,
        unsigned wanted,unsigned held,bool xbox,std::vector<NativeVehicleFlareQuad>&,std::string& error,float projectionScale=0,
        render::PooledFlareState* pool=nullptr,int viewIndex=1,const float* opacity=nullptr,bool hidden=false,float blinkOffset=0,int filter=0,
        const NativeVehicleMatrix* trailPose=nullptr) const;
    bool Render(platform::frontend::Window&,std::span<const NativeVehicleMatrix> worlds,
        const float* view,const float* viewProjection,const float* eye,unsigned wanted,unsigned held,std::string& error,float projectionScale=0,float blinkOffset=0,
        int viewIndex=1,int filter=0,unsigned width=0,unsigned height=0);
    bool EmitTrail(const render::VehicleFlareHistory&,const float* view,
        const float* viewProjection,const float* eye,unsigned width,unsigned height,
        unsigned wanted,unsigned held,bool xbox,std::vector<NativeVehicleFlareQuad>&,
        std::string& error,float projectionScale=0,float blinkOffset=0,int viewIndex=1,
        float refreshRate=60) const;
    bool RenderTrail(platform::frontend::Window&,const render::VehicleFlareHistory&,
        const float* view,const float* viewProjection,const float* eye,unsigned wanted,
        unsigned held,std::string& error,float projectionScale=0,float blinkOffset=0,
        int viewIndex=1,unsigned width=0,unsigned height=0);
    unsigned MarkerCount() const;
    bool RenderPooled(platform::frontend::Window&,render::PooledFlareState&,render::SceneView&,
        const float* opacity,bool hidden,std::string& error);
private:
    bool RenderQuads(platform::frontend::Window&,std::span<const NativeVehicleFlareQuad>,
        const float* view,const float* viewProjection,bool pooled,std::string& error);
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
