#pragma once
#include "game/car/render/native_vehicle_draw.h"
#include <memory>
#include <string>
namespace nfs::platform::frontend {class Window;}
namespace nfs::car {
// HeliRenderConn7511E0 owns a single aircraft pose, without car wheel frames.
class NativeHelicopterRenderer final {
public:
    NativeHelicopterRenderer();
    ~NativeHelicopterRenderer();
    bool Load(platform::frontend::Window&,const std::filesystem::path&,
              const NativeVehicleLighting&,std::string&);
    bool Render(platform::frontend::Window&,const NativeVehicleMatrix& pose,
                const float* view,const float* projection,const float* eye,std::string&,
                std::span<const float> modelPivot={},bool mirrored=false,void* environmentOverride=nullptr);
    bool RenderDepth(platform::frontend::Window&,const NativeVehicleMatrix& pose,
                     const NativeVehicleMatrix& projection,std::string&,
                     std::span<const float> modelPivot={});
    std::array<float,3> HalfExtents(std::span<const float> modelPivot={})const;
private:
    bool UpdatePose(const NativeVehicleMatrix&,std::span<const float>,std::string&);
    struct State;
    std::unique_ptr<State> state_;
};
}
