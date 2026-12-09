#pragma once

#include "game/car/render/native_vehicle_draw.h"
#include <memory>
#include <string>
#include <string_view>

namespace nfs::platform::frontend { class Window; }
namespace nfs::car {
struct DrivingState;
class NativeDrivingVehicle;
struct NativeVehicleEmitterFrame {
    unsigned anchor{},key{};
    NativeVehicleMatrix transform{};
};
// Each instance owns one ride's streamed geometry, textures and GPU materials.
// Its lifetime ends before the graphics window; no FE scene is loaded here.
class NativeRaceCarRenderer final {
public:
    NativeRaceCarRenderer();
    ~NativeRaceCarRenderer();
    unsigned GaugeStyle()const;
    bool Loaded()const;
    // Source-selected solid markers, transformed by the actual body/pivot pose.
    bool CollectNitrousEmitters(const DrivingState&,std::vector<NativeVehicleEmitterFrame>&,std::string&);
    bool CollectNitrousEmitters(const DrivingState&,std::vector<NativeVehicleEmitterFrame>&,std::string&,unsigned zoneDamage);
    bool Load(platform::frontend::Window&,const std::filesystem::path& resourceRoot,
              std::string_view model,std::span<const std::int16_t> parts,
              const NativeVehicleLighting&,std::string& error);
    // Driving frames use X-right/Y-up/Z-forward, including wheel centers,
    // steering and spin. Authored solid axis conversion, scale and pivots are
    // owned here. Slots: body, FL/FR/RR/RL tires, same four brakes.
    bool Render(platform::frontend::Window&,std::span<const NativeVehicleMatrix,9> frames,
                const float* view,const float* viewProjection,const float* eye,std::string& error,
                std::span<const std::array<float,3>> physicalWheelAnchors = {},
                std::span<const float> modelPivot = {},unsigned lightFlags=0,unsigned heldLightFlags=0);
    bool Render(platform::frontend::Window&,std::span<const NativeVehicleMatrix,9>,
                const float* view,const float* viewProjection,const float* eye,std::string& error,
                std::span<const std::array<float,3>> physicalWheelAnchors,
                std::span<const float> modelPivot,unsigned lightFlags,unsigned heldLightFlags,unsigned zoneDamage);
    // Draw after scene geometry. The actor owns its three-pose history even
    // when several traffic actors share this model/material renderer.
    bool RenderFlares(platform::frontend::Window&,const NativeDrivingVehicle&,
        const float* view,const float* viewProjection,const float* eye,std::string& error,
        float projectionScale=0,unsigned lightFlags=0,float blinkOffset=0,
        int viewIndex=1,bool quiet=false,int stage=0,unsigned width=0,unsigned height=0);
    // VehicleFlareRenderer744DB0(view,0,1), after scenery in cube views.
    bool RenderEnvironmentFlares(platform::frontend::Window&,const NativeDrivingVehicle&,
        const float* view,const float* viewProjection,const float* eye,int viewIndex,
        float projectionScale,unsigned lightFlags,float blinkOffset,std::string&);
    bool RenderDepth(platform::frontend::Window&,const DrivingState&,const NativeVehicleMatrix&,std::string&);
    bool RenderDepth(platform::frontend::Window&,const DrivingState&,const NativeVehicleMatrix&,std::string&,unsigned zoneDamage);
private:
    bool ApplyDamageVisibility(unsigned,std::string&);
    bool UpdatePose(std::span<const NativeVehicleMatrix,9>,std::span<const std::array<float,3>>,
                    std::span<const float>,std::string&,unsigned zoneDamage=0);
    struct State;
    std::unique_ptr<State> state_;
};
}
