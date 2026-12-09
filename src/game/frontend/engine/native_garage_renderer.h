#pragma once

#include "game/car/render/native_vehicle_draw.h"
#include "game/render/lighting/native_sky_phase.h"
#include <memory>
#include <string>
#include <utility>

namespace nfs::platform::frontend { class Window; }
namespace nfs::render { class TextureArchive; }
namespace nfs::camera { struct CameraFrame; }
namespace nfs::frontend::native {
class NativeFrontendBackground;
struct NativePlayerCarRide;

// Owns the native mesh/material resources of the frontend's live garage.
class NativeGarageRenderer final {
public:
    NativeGarageRenderer();
    ~NativeGarageRenderer();
    void Release();
    render::NativeSkyPhase SkyPhase() const;
    void SetSkyPhase(render::NativeSkyPhase);
    bool Initialize(platform::frontend::Window&, const NativeFrontendBackground&,
                    render::TextureArchive&, std::string& error,
                    const NativePlayerCarRide* ride=nullptr);
    bool Render(platform::frontend::Window&, const NativeFrontendBackground&,
                float seconds, std::string& error, bool showVehicle=true,bool showcase=false);
    const camera::CameraFrame& TreatmentCameraFrame() const;
    // Closed-frame preparation of the requested console environment resources.
    bool PrepareProfileResources(platform::frontend::Window&, std::string& error);
    // Shared native solid/material path, without frontend geometry or cameras.
    bool InitializeVehicle(platform::frontend::Window&, render::TextureArchive&,
        std::span<const car::NativeVehicleDraw>, std::span<const std::filesystem::path> materials,
        const car::NativeVehicleLighting&, unsigned paintKey, std::string& error,
        const car::NativeVehicleSkin* skin=nullptr,unsigned windowTintKey=0,
        std::span<const std::pair<unsigned,unsigned>> textureAliases={},unsigned rimPaintKey=0);
    bool RenderVehicle(platform::frontend::Window&, std::span<const car::NativeVehicleMatrix> worlds,
        const float* view, const float* viewProjection, const float* eye, std::string& error);
    bool RenderVehicle(platform::frontend::Window&, std::span<const car::NativeVehicleMatrix> worlds,
        const float* view, const float* viewProjection, const float* eye, std::string& error,
        std::span<const car::NativeVehicleMatrix> skeletonPose,unsigned cameraOverlay=0);
    bool RenderVehicle(platform::frontend::Window&, std::span<const car::NativeVehicleMatrix> worlds,
        const float* view, const float* viewProjection, const float* eye, std::string& error,
        std::span<const car::NativeVehicleMatrix> skeletonPose,unsigned cameraOverlay,unsigned drawFlags,void* environmentOverride=nullptr);
    bool RenderVehicleDepth(platform::frontend::Window&,std::span<const car::NativeVehicleMatrix>,
        const car::NativeVehicleMatrix& lightProjection,std::string& error);
    // Empty restores all models; race owners publish per-instance visibility.
    bool SetVehicleModelVisibility(std::span<const std::uint8_t>,std::string& error);
    void SetVehicleTextureAliases(std::span<const std::pair<unsigned,unsigned>> aliases);
    void SetVehicleLightTextures(std::span<const std::pair<unsigned,unsigned>> aliases);
private:
    struct State;
    std::unique_ptr<State> state_;
    render::NativeSkyPhase skyPhase_{};
};
}
