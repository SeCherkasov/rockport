#pragma once

#include <filesystem>
#include <memory>
#include <string>

namespace nfs::platform::frontend { class Window; }
namespace nfs::camera {struct CameraFrame;}
namespace nfs::render {
class TextureArchive;
// Owns the native PC postprocess targets and material instances. The scene is
// resolved after its last 3D draw; UI packages are deliberately drawn afterward.
class NativePcVisualTreatment final {
public:
    NativePcVisualTreatment();
    ~NativePcVisualTreatment();
    // SceneRenderer6DBB20 precedes flares/effects. The late Render publishes
    // visual-treatment channels only after this consumes the preceding frame.
    bool RenderMotion(platform::frontend::Window&,const std::filesystem::path&,
        const camera::CameraFrame&,bool nisPermission,unsigned depthOfFieldDetail,std::string& error);
    bool Render(platform::frontend::Window&, const std::filesystem::path& root,
                TextureArchive&, bool garage, std::string& error, bool cinematic=false,bool primaryBlendActive=false);
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
