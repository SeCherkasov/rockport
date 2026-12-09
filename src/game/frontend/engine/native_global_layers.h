#pragma once

#include "game/frontend/engine/native_frontend_events.h"
#include <string_view>

namespace nfs::render { class TextureArchive; }
namespace nfs::frontend::native {
class NativePackageRegistry;
class NativeTextResources;

struct TraxNowPlaying {
    std::string_view title, artist, album;
};

// Owns uncontrolled frontend layers independently of the active screen.
// Menu buttons belong to MainMenu.fng itself; EA_Trax.fng is a separate layer.
class NativeGlobalLayers final {
public:
    bool Initialize(NativePackageRegistry&, NativeTextResources&,
                    render::TextureArchive&, std::string& error);
    static bool BindMainMenuButtons(NativePackage&, std::string& error);
    // Only an actual playback owner calls this after starting a real track.
    // A catalogue selection alone must not publish a now-playing notification.
    bool PublishTrack(TraxNowPlaying, bool movieActive, std::string& error, bool driving = false);
    void StopTrack();
    void SetMovieActive(bool active) { movieActive_ = active; }
    void Advance(std::int32_t elapsedMilliseconds);
    void AdvanceSeconds(float elapsedSeconds);
    NativePackage* TraxPackage() const {
        return trackActive_ && !trackPending_ && !movieActive_ ? trax_ : nullptr;
    }
    std::vector<MainMenuEvent> TakeNotifications();
    std::vector<FrontendPackageRequest> TakePackageRequests();

private:
    NativePackageRegistry* registry_ = nullptr;
    NativeTextResources* text_ = nullptr;
    render::TextureArchive* textures_ = nullptr;
    NativePackage* trax_ = nullptr;
    FrontendEvents traxEvents_;
    bool trackActive_ = false, movieActive_ = false;
    bool trackPending_ = false;
    std::uint32_t trackStamp_ = 0;
};
} // namespace nfs::frontend::native
