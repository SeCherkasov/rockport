#pragma once
#include <memory>
#include <span>
#include <string>
namespace nfs::render {class TextureArchive;class NativeRaceEnvironment;}
namespace nfs::platform::frontend {class Window;}
namespace nfs::camera {struct CameraFrame;}
namespace nfs::world {
// Native main-view ownership of the PC falling-rain producer and GPU batch.
class NativePcRain {
public:
    NativePcRain();
    ~NativePcRain();
    bool Prepare(platform::frontend::Window&,render::TextureArchive&,
                 const render::TextureArchive*,std::span<const unsigned char> zones,std::string&);
    bool Render(platform::frontend::Window&,const camera::CameraFrame&,const float body[16],
                const float viewProjection[16],const render::NativeRaceEnvironment&,
                float seconds,bool paused,std::string&);
    bool InTunnelStrict() const;
    bool RenderLens(platform::frontend::Window&,std::string&);
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
