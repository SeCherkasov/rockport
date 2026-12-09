#pragma once
#include <filesystem>
#include <memory>
#include <string>
namespace nfs::platform::frontend { class Window; }
namespace nfs::camera { struct CameraFrame; }
namespace nfs::render {
class TextureArchive;
class NativeRaceEnvironment;
struct SceneView;
// Owns track sun records, texture bindings and the four-frame GPU visibility probe.
class NativeSunFlare final {
public:
    NativeSunFlare();
    ~NativeSunFlare();
    bool Prepare(platform::frontend::Window&,const std::filesystem::path&,const TextureArchive&,std::string&);
    bool Render(platform::frontend::Window&,const camera::CameraFrame&,const float viewProjection[16],
                const NativeRaceEnvironment&,std::string&);
    void PlotEnvironmentMarks(const camera::CameraFrame&,const NativeRaceEnvironment&);
    bool RenderEnvironmentMarks(platform::frontend::Window&,SceneView&,std::string&);
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
