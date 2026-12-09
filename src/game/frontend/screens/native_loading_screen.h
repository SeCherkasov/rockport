#pragma once

#include "game/frontend/engine/native_frontend_events.h"
#include "game/frontend/engine/native_frontend_frame.h"
#include "game/race/session/native_race_launch.h"
#include <chrono>
#include <functional>

namespace nfs::frontend::native {
class NativePackageRegistry;
class NativeLoadingScreen {
public:
    bool Open(NativePackageRegistry&,render::TextureArchive&,NativeTextResources&,platform::frontend::Window&,
              std::span<std::uint8_t> profile,const race::native::NativeRaceLaunch&,
              const NativePlayerCarCatalog&,std::string& error);
    bool Frame(platform::frontend::Window&,render::TextureArchive&,NativeTextResources&,std::string& error,
               const std::function<bool(float,const NativePackage*&)>& serviceReady = {});
    bool Finish(platform::frontend::Window&,render::TextureArchive&,NativeTextResources&,std::string& error,
                const std::function<bool(float,const NativePackage*&)>& serviceReady);
    bool QuitRequested() const {return quit_;}
private:
    bool ApplyRecordColour(std::string& error);
    unsigned recordColour_=0;
    unsigned imageShownTicks_=0;
    NativePackage package_;
    FrontendEvents events_;
    FrontendFrame frame_,overlayFrame_;
    std::chrono::steady_clock::time_point previous_{},presentationFinished_{};
    bool waitForAccept_=false,ready_=false,prompt_=false,accepted_=false,quit_=false,presented_=false;
};
}
